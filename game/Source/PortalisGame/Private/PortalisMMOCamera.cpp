#include "PortalisMMOCamera.h"
#include "PortalisLog.h"

#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"

bool APortalisMMOCamera::bSuspended = false;

namespace
{
	TAutoConsoleVariable<bool> CVarMMOCamera(TEXT("portalis.MMOKamera"), true, TEXT("MMO-Kamera an/aus"));
	constexpr float MinDistance = 120.f;
	constexpr float MaxDistance = 1600.f;
	constexpr float ZoomStep = 90.f;
	constexpr float PivotHeight = 70.f;   // über der Hüfte, etwa Schulterhöhe
	constexpr float MouseSpeed = 0.25f;   // Grad pro Pixel beim Ziehen mit links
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

	if (!bOrbitInitialized)
	{
		OrbitRotation = FRotator(-20.f, P->GetControlRotation().Yaw, 0.f);
		P->SetControlRotation(OrbitRotation);
		bOrbitInitialized = true;
	}

	if (bLeft && !bRight)
	{
		// Nur Kamera drehen: Blickrichtung der Figur festhalten
		if (!bWasLeftDown)
		{
			ControlRotationAtLeftDown = P->GetControlRotation();
		}
		float DX = 0.f, DY = 0.f;
		P->GetInputMouseDelta(DX, DY);
		OrbitRotation.Yaw += DX * MouseSpeed * 10.f;
		OrbitRotation.Pitch = FMath::Clamp(OrbitRotation.Pitch + DY * MouseSpeed * 10.f, -80.f, 50.f);
		P->SetControlRotation(ControlRotationAtLeftDown);
	}
	else
	{
		// Rechte Taste (oder keine): Kamera folgt der Blickrichtung des Spielers
		const FRotator CR = P->GetControlRotation();
		OrbitRotation = FRotator(FMath::Clamp(FRotator::NormalizeAxis(CR.Pitch), -80.f, 50.f), CR.Yaw, 0.f);
	}
	bWasLeftDown = bLeft && !bRight;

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

// ---------------------------------------------------------------------------------------------

bool UPortalisMMOCameraSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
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
