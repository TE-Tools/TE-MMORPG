#include "PortalisMMOCamera.h"
#include "PortalisCharacters.h"
#include "PortalisCombat.h"
#include "PortalisLog.h"
#include "PortalisSettingsMenu.h"

#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Engine/LocalPlayer.h"
#include "UObject/UnrealType.h"

bool APortalisMMOCamera::bSuspended = false;

namespace
{
	TAutoConsoleVariable<bool> CVarMMOCamera(TEXT("portalis.MMOKamera"), true, TEXT("MMO-Kamera an/aus"));
	constexpr float MinDistance = 120.f;
	constexpr float MaxDistance = 1600.f;
	constexpr float ZoomStep = 90.f;
	constexpr float PivotHeight = 70.f;   // über der Hüfte, etwa Schulterhöhe
	constexpr float MouseSpeed = 0.25f;   // Grad pro Pixel beim Ziehen mit links
	constexpr float TurnRate = 180.f;     // Grad pro Sekunde beim Drehen mit A/D (wie WoW)
	constexpr float BackwardScale = 0.6f; // rückwärts langsamer
	TAutoConsoleVariable<bool> CVarAutoRun(TEXT("portalis.Dauerlauf"), false, TEXT("Dauerlauf an/aus (zum Testen; im Spiel Num oder R)"));
}

APortalisMMOCamera::APortalisMMOCamera()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics; // nach Figur und Controller
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Kamera"));
	Camera->SetFieldOfView(80.f);
	RootComponent = Camera;
	SetReplicates(false);
}

void APortalisMMOCamera::Attach(APlayerController* InPC)
{
	PC = InPC;
	AddTickPrerequisiteActor(InPC);

	// Mauszeiger frei; Drehen nur bei gedrückter Taste (Viewport fängt die Maus nur beim Drücken)
	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(true);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InPC->SetInputMode(Mode);
	InPC->bShowMouseCursor = true;
	UE_LOG(LogPortalis, Display, TEXT("MMO-Kamera aktiv"));
}

void APortalisMMOCamera::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	APlayerController* P = PC.Get();
	APawn* Pawn = P ? P->GetPawn() : nullptr;
	if (!P || !Pawn || bSuspended || !CVarMMOCamera.GetValueOnGameThread())
	{
		return;
	}

	// Zoom mit dem Mausrad
	if (P->WasInputKeyJustPressed(EKeys::MouseScrollUp))
	{
		TargetDistance = FMath::Max(MinDistance, TargetDistance - ZoomStep);
	}
	if (P->WasInputKeyJustPressed(EKeys::MouseScrollDown))
	{
		TargetDistance = FMath::Min(MaxDistance, TargetDistance + ZoomStep);
	}

	const bool bRight = P->IsInputKeyDown(EKeys::RightMouseButton);
	const bool bLeft = P->IsInputKeyDown(EKeys::LeftMouseButton);
	SetupInput(P);

	if (!bOrbitInitialized)
	{
		OrbitRotation = FRotator(-20.f, P->GetControlRotation().Yaw, 0.f);
		P->SetControlRotation(OrbitRotation);
		bOrbitInitialized = true;
	}

	// Drehen übernimmt die MMO-Kamera selbst (mit Mausempfindlichkeit aus dem Menü);
	// eigene Eingaben des Game Animation Sample werden dabei überschrieben.
	float DX = 0.f, DY = 0.f;
	P->GetInputMouseDelta(DX, DY);
	const float Step = MouseSpeed * 10.f * FPortalisUserPrefs::MouseSensitivity();
	if (!bWasLeftDown && !bWasRightDown)
	{
		HeldControlRotation = P->GetControlRotation();
	}
	if (bLeft || bRight)
	{
		OrbitRotation.Yaw += DX * Step;
		OrbitRotation.Pitch = FMath::Clamp(OrbitRotation.Pitch + DY * Step, -80.f, 50.f);
	}
	if (bRight)
	{
		// Rechte Taste: Kamera UND Laufrichtung der Figur drehen (wie in WoW)
		HeldControlRotation = FRotator(OrbitRotation.Pitch, OrbitRotation.Yaw, 0.f);
	}
	// Linke Taste oder keine: Blickrichtung der Figur bleibt, wie sie ist
	UpdateMovement(P, Pawn, bLeft, bRight, DeltaSeconds);
	P->SetControlRotation(HeldControlRotation);
	bWasRightDown = bRight;
	bWasLeftDown = bLeft;

	Distance = FMath::FInterpTo(Distance, TargetDistance, DeltaSeconds, 8.f);
	const FVector Pivot = Pawn->GetActorLocation() + FVector(0, 0, PivotHeight);
	FVector Desired = Pivot - OrbitRotation.Vector() * Distance;

	// Wände zwischen Figur und Kamera: Kamera heranziehen
	FHitResult Hit;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(PortalisMMOCamera), false, Pawn);
	if (GetWorld()->SweepSingleByChannel(Hit, Pivot, Desired, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(12.f), Q))
	{
		Desired = Hit.Location;
	}
	SetActorLocationAndRotation(Desired, OrbitRotation);

	if (P->GetViewTarget() != this)
	{
		P->SetViewTarget(this);
	}
}

void APortalisMMOCamera::SetupInput(APlayerController* P)
{
	UEnhancedInputLocalPlayerSubsystem* Sub = P->GetLocalPlayer() ? P->GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	if (!Sub)
	{
		return;
	}
	if (!bInputReady)
	{
		SandboxContext = LoadObject<UInputMappingContext>(nullptr, TEXT("/Game/Input/IMC_Sandbox.IMC_Sandbox"));
		MoveAction = LoadObject<UInputAction>(nullptr, TEXT("/Game/Input/IA_Move.IA_Move"));
		UInputAction* Jump = LoadObject<UInputAction>(nullptr, TEXT("/Game/Input/IA_Jump.IA_Jump"));
		UInputAction* Traverse = LoadObject<UInputAction>(nullptr, TEXT("/Game/Input/IA_Traverse.IA_Traverse"));
		UInputAction* Sprint = LoadObject<UInputAction>(nullptr, TEXT("/Game/Input/IA_Sprint.IA_Sprint"));
		UInputAction* Crouch = LoadObject<UInputAction>(nullptr, TEXT("/Game/Input/IA_Crouch.IA_Crouch"));
		PortalisContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Portalis"));
		// Bewegung muss einer Taste zugeordnet sein, damit eingespeiste Werte ankommen (Gamepad-Stick bleibt nutzbar)
		if (MoveAction) { PortalisContext->MapKey(MoveAction, EKeys::Gamepad_Left2D); }
		if (Jump) { PortalisContext->MapKey(Jump, EKeys::SpaceBar); }
		if (Traverse) { PortalisContext->MapKey(Traverse, EKeys::SpaceBar); }
		if (Sprint) { PortalisContext->MapKey(Sprint, EKeys::LeftShift); }
		if (Crouch) { PortalisContext->MapKey(Crouch, EKeys::X); }
		bInputReady = true;

		// Einmalig ins Protokoll: Schalter der Vorlagen-Figur (für Seitwärtsgang/Zielen) – nur im Editor (ClassGeneratedBy fehlt im gepackten Spiel)
#if WITH_EDITORONLY_DATA
		if (APawn* Pawn = P->GetPawn())
		{
			for (TFieldIterator<FProperty> It(Pawn->GetClass()); It; ++It)
			{
				if (It->GetOwnerClass() && It->GetOwnerClass()->ClassGeneratedBy)
				{
					UE_LOG(LogPortalis, Display, TEXT("Figur-Variable: %s (%s)"), *It->GetName(), *It->GetCPPType());
				}
			}
		}
#endif
		UE_LOG(LogPortalis, Display, TEXT("WoW-Steuerung aktiv (Bewegung: %s)"), MoveAction ? TEXT("ok") : TEXT("IA_Move fehlt"));
	}
	// Die Vorlage legt ihre Belegung beim Besitzen der Figur neu an – jedes Mal wieder ersetzen
	if (SandboxContext && Sub->HasMappingContext(SandboxContext))
	{
		Sub->RemoveMappingContext(SandboxContext);
	}
	if (PortalisContext && !Sub->HasMappingContext(PortalisContext))
	{
		Sub->AddMappingContext(PortalisContext, 10);
	}
}

void APortalisMMOCamera::UpdateMovement(APlayerController* P, APawn* Pawn, bool bLeft, bool bRight, float DeltaSeconds)
{
	if (UPortalisSettingsMenuSubsystem* Menu = GetWorld()->GetSubsystem<UPortalisSettingsMenuSubsystem>())
	{
		if (Menu->IsOpen())
		{
			return;
		}
	}
	auto Down = [P](const FKey& K) { return P->IsInputKeyDown(K); };
	auto Pressed = [P](const FKey& K) { return P->WasInputKeyJustPressed(K); };

	float Fwd = 0.f, Side = 0.f, Turn = 0.f;
	if (Down(EKeys::W) || Down(EKeys::Up)) { Fwd += 1.f; }
	if (Down(EKeys::S) || Down(EKeys::Down)) { Fwd -= 1.f; }
	if (Down(EKeys::Q)) { Side -= 1.f; }
	if (Down(EKeys::E)) { Side += 1.f; }
	const bool bTurnLeft = Down(EKeys::A) || Down(EKeys::Left);
	const bool bTurnRight = Down(EKeys::D) || Down(EKeys::Right);
	if (bRight)
	{
		// Mit rechter Maustaste werden A/D zu Seitwärtsschritten
		Side += (bTurnRight ? 1.f : 0.f) - (bTurnLeft ? 1.f : 0.f);
	}
	else
	{
		Turn = (bTurnRight ? 1.f : 0.f) - (bTurnLeft ? 1.f : 0.f);
	}
	const bool bBoth = bLeft && bRight;
	if (bBoth)
	{
		Fwd = 1.f;
	}

	// Dauerlauf: Num oder R schaltet um; vorwärts, rückwärts oder beide Maustasten beenden ihn
	if (Pressed(EKeys::NumLock) || Pressed(EKeys::R))
	{
		bAutoRun = !bAutoRun;
	}
	else if (bAutoRun && (Pressed(EKeys::W) || Pressed(EKeys::S) || Pressed(EKeys::Up) || Pressed(EKeys::Down) || (bBoth && !(bWasLeftDown && bWasRightDown))))
	{
		bAutoRun = false;
	}
	if ((bAutoRun || CVarAutoRun.GetValueOnGameThread()) && Fwd == 0.f)
	{
		Fwd = 1.f;
	}

	if (Turn != 0.f)
	{
		const float Delta = Turn * TurnRate * DeltaSeconds;
		HeldControlRotation.Yaw += Delta;
		if (!bLeft)
		{
			OrbitRotation.Yaw += Delta; // Kamera bleibt hinter der Figur
		}
	}

	FVector2D Move(Side, Fwd < 0.f ? Fwd * BackwardScale : Fwd);
	if (Move.SizeSquared() > 1.f)
	{
		Move.Normalize();
	}
	// Thomas 04.12.: „die Kamera soll sich mitdrehen, wenn der Char sich bewegt“ – beim Laufen ohne Maustaste
	// schwenkt die Kamera sanft hinter die Figur (wie in WoW)
	if (!Move.IsNearlyZero() && !bLeft && !bRight)
	{
		const FRotator Behind(OrbitRotation.Pitch, HeldControlRotation.Yaw, 0.f);
		OrbitRotation = FMath::RInterpTo(OrbitRotation, Behind, DeltaSeconds, 3.f);
	}
	// Angriff auf einen Gegner (Thomas 04.12.: „nicht schräg angreifen“): Die Figur-Vorlage dreht im Stand nur
	// über eine Bewegungseingabe. Ein winziger Schubs in Blickrichtung dreht sie zum Ziel, ohne dass sie sichtbar läuft.
	if (Move.IsNearlyZero())
	{
		const UPortalisCombatSubsystem* Combat = GetWorld()->GetSubsystem<UPortalisCombatSubsystem>();
		if (Combat && Combat->FaceLock.IsValid()
			&& FMath::Abs(FRotator::NormalizeAxis(HeldControlRotation.Yaw - Pawn->GetActorRotation().Yaw)) > 6.f)
		{
			Move = FVector2D(0.f, 0.02f);
		}
	}
	if (!Move.IsNearlyZero(0.001f) && MoveAction)
	{
		if (UEnhancedInputLocalPlayerSubsystem* Sub = P->GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			Sub->InjectInputForAction(MoveAction, FInputActionValue(Move), {}, {});
			static bool bLogged = false;
			if (!bLogged)
			{
				bLogged = true;
				UE_LOG(LogPortalis, Display, TEXT("WoW-Steuerung: Bewegung eingespeist %s"), *Move.ToString());
			}
		}
	}
}

// ---------------------------------------------------------------------------------------------

bool UPortalisMMOCameraSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && !PortalisCharacters::IsMenuWorld(World) && Super::ShouldCreateSubsystem(Outer);
}

TStatId UPortalisMMOCameraSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UPortalisMMOCameraSubsystem, STATGROUP_Tickables);
}

void UPortalisMMOCameraSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (Rig.IsValid())
	{
		return;
	}
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer || !World->HasBegunPlay())
	{
		return;
	}
	APlayerController* PC = World->GetFirstPlayerController();
	if (PC && PC->IsLocalController() && PC->GetPawn())
	{
		FActorSpawnParameters Params;
		Params.ObjectFlags |= RF_Transient;
		APortalisMMOCamera* Cam = World->SpawnActor<APortalisMMOCamera>(PC->GetPawn()->GetActorLocation(), FRotator::ZeroRotator, Params);
		Cam->Attach(PC);
		Rig = Cam;
	}
}
