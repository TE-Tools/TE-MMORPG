// Spielplatz: benutzbare Schaukeln – siehe PortalisPlayground.h
#include "PortalisPlayground.h"
#include "PortalisCharacters.h"
#include "PortalisLog.h"

#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DefaultMovementSet/InstantMovementEffects/BasicInstantMovementEffects.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInterface.h"
#include "MoverComponent.h"
#include "MoverSimulationTypes.h"

namespace
{
	constexpr float RopeLen = 210.f;      // cm von der Aufhängung bis zum Sitz
	constexpr float UseDistance = 170.f;  // so nah muss man am Sitz stehen
	constexpr float MaxAmp = 42.f;        // Grad, wenn man selbst schaukelt

	void MovePawn(APawn* P, const FVector& Loc, const FRotator& Rot)
	{
		if (UMoverComponent* Mover = P->FindComponentByClass<UMoverComponent>())
		{
			TSharedPtr<FTeleportEffect> T = MakeShared<FTeleportEffect>();
			T->TargetLocation = Loc;
			T->bUseActorRotation = false;
			T->TargetRotation = Rot;
			Mover->QueueInstantMovementEffect(T);
		}
		else
		{
			P->SetActorLocationAndRotation(Loc, Rot, false, nullptr, ETeleportType::TeleportPhysics);
		}
	}

	void SetFlying(APawn* P, bool bOn)
	{
		if (UMoverComponent* Mover = P->FindComponentByClass<UMoverComponent>())
		{
			Mover->QueueNextMode(bOn ? DefaultModeNames::Flying : DefaultModeNames::Falling);
		}
	}

	UStaticMeshComponent* Piece(AActor* Owner, USceneComponent* Parent, UStaticMesh* Mesh, UMaterialInterface* Mat, const FVector& Loc, const FVector& Scale, const TCHAR* Name)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner, Name);
		C->SetStaticMesh(Mesh);
		if (Mat) { C->SetMaterial(0, Mat); }
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetupAttachment(Parent);
		C->SetRelativeLocation(Loc);
		C->SetRelativeScale3D(Scale);
		C->RegisterComponent();
		return C;
	}
}

bool UPortalisPlaygroundSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && !PortalisCharacters::IsMenuWorld(World) && Super::ShouldCreateSubsystem(Outer);
}

void UPortalisPlaygroundSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	Swings.Reset();
	Current = INDEX_NONE;
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* Wood = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Portalis/Materialien/M_Portalis_Moosholz.M_Portalis_Moosholz"));
	UMaterialInterface* Rope = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Portalis/Materialien/M_Portalis_Weidenrinde.M_Portalis_Weidenrinde"));
	static const FName Tag(TEXT("Schaukel"));
	TArray<AActor*> Points;
	for (TActorIterator<AActor> It(&InWorld); It; ++It)
	{
		if (It->ActorHasTag(Tag))
		{
			Points.Add(*It);
		}
	}
	for (AActor* Pt : Points)
	{
		FActorSpawnParameters SP;
		SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AActor* A = InWorld.SpawnActor<AActor>(AActor::StaticClass(), FTransform(Pt->GetActorRotation(), Pt->GetActorLocation()), SP);
		if (!A) { continue; }
		USceneComponent* Root = NewObject<USceneComponent>(A, TEXT("Aufhaengung"));
		Root->SetMobility(EComponentMobility::Movable);
		A->SetRootComponent(Root);
		Root->RegisterComponent();
		A->SetActorLocationAndRotation(Pt->GetActorLocation(), FRotator(0.f, Pt->GetActorRotation().Yaw, 0.f));
		// Seile links/rechts (quer zur Schwungrichtung = lokales Y), Sitzbrett unten
		for (const float Side : { -38.f, 38.f })
		{
			Piece(A, Root, Cyl, Rope, FVector(0.f, Side, -RopeLen * 0.5f), FVector(0.035f, 0.035f, RopeLen / 100.f), Side < 0.f ? TEXT("SeilL") : TEXT("SeilR"));
		}
		Piece(A, Root, Cube, Wood, FVector(0.f, 0.f, -RopeLen - 3.f), FVector(0.35f, 0.9f, 0.05f), TEXT("Sitz"));
		FSwing S;
		S.Actor = A;
		S.Pivot = Pt->GetActorLocation();
		S.Yaw = Pt->GetActorRotation().Yaw;
		S.Phase = FMath::FRandRange(0.f, 6.28f);
		Swings.Add(S);
	}
	if (Swings.Num() > 0)
	{
		UE_LOG(LogPortalis, Display, TEXT("[Spielplatz] %d Schaukeln"), Swings.Num());
	}
}

void UPortalisPlaygroundSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Time += DeltaTime;
	const float Omega = FMath::Sqrt(980.f / RopeLen);   // Pendel: ≈ 2,2 rad/s
	for (int32 i = 0; i < Swings.Num(); ++i)
	{
		FSwing& S = Swings[i];
		AActor* A = S.Actor.Get();
		if (!A) { continue; }
		const float Target = (i == Current) ? MaxAmp : 4.f;
		S.Amp = FMath::FInterpTo(S.Amp, Target, DeltaTime, i == Current ? 0.35f : 0.6f);
		const float Angle = S.Amp * FMath::Sin(Omega * Time + S.Phase);
		A->SetActorRotation(FRotator(Angle, S.Yaw, 0.f));
		S.Seat = S.Pivot + FRotator(Angle, S.Yaw, 0.f).RotateVector(FVector(0.f, 0.f, -RopeLen));
	}

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	APawn* P = PC ? PC->GetPawn() : nullptr;
	if (!P)
	{
		Current = INDEX_NONE;
		return;
	}
	const UCapsuleComponent* Cap = P->FindComponentByClass<UCapsuleComponent>();
	const float Half = Cap ? Cap->GetScaledCapsuleHalfHeight() : 90.f;
	bool bF = PC->WasInputKeyJustPressed(EKeys::F);
	// Test (-PortalisSchaukelTest): nach 8 s auf die erste Schaukel, nach 18 s Bild von der Seite, nach 20 s beenden
	if (FParse::Param(FCommandLine::Get(), TEXT("PortalisSchaukelTest")) && Swings.Num() > 0)
	{
		static int32 Step = 0;
		if (Step == 0 && Time > 8.0)
		{
			MovePawn(P, Swings[0].Seat + FVector(0, 0, 100.f), FRotator::ZeroRotator);
			++Step;
		}
		else if (Step == 1 && Time > 9.5)
		{
			bF = true;   // wie F drücken
			++Step;
		}
		else if (Step == 2 && Time > 20.0)
		{
			PC->SetControlRotation(FRotator(-12.f, Swings[0].Yaw + 90.f, 0.f));
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Rundgang/Screenshots/schaukeltest.png"), false, false);
			UE_LOG(LogPortalis, Display, TEXT("[Spielplatz] Test: Ausschlag %.0f Grad"), Swings[0].Amp);
			++Step;
		}
		else if (Step == 3 && Time > 22.5)
		{
			GEngine->Exec(GetWorld(), TEXT("quit"));
			++Step;
		}
	}
	if (Current == INDEX_NONE)
	{
		if (!bF) { return; }
		float Best = UseDistance;
		for (int32 i = 0; i < Swings.Num(); ++i)
		{
			const float D = FVector::Dist2D(P->GetActorLocation(), Swings[i].Seat);
			if (D < Best && FMath::Abs(P->GetActorLocation().Z - Half - Swings[i].Seat.Z) < 150.f)
			{
				Best = D;
				Current = i;
			}
		}
		if (Current != INDEX_NONE)
		{
			SetFlying(P, true);
			UE_LOG(LogPortalis, Display, TEXT("[Spielplatz] schaukelt auf Schaukel %d"), Current);
		}
		return;
	}
	if (bF || PC->WasInputKeyJustPressed(EKeys::SpaceBar))
	{
		// absteigen: vor die Schaukel stellen
		const FSwing& S = Swings[Current];
		MovePawn(P, FVector(S.Pivot.X, S.Pivot.Y, S.Seat.Z) + FRotator(0.f, S.Yaw, 0.f).Vector() * 120.f + FVector(0, 0, Half + 10.f), FRotator(0.f, S.Yaw, 0.f));
		SetFlying(P, false);
		UE_LOG(LogPortalis, Display, TEXT("[Spielplatz] absteigen"));
		Current = INDEX_NONE;
		return;
	}
	const FSwing& S = Swings[Current];
	MovePawn(P, S.Seat + FVector(0.f, 0.f, Half - 15.f), FRotator(0.f, S.Yaw, 0.f));
}
