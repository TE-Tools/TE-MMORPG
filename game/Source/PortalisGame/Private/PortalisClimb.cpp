// Klettern an Ranken – siehe PortalisClimb.h
// Thomas, 01.12.: „das Hochklettern an Ranken geht nicht, mit Taste F machen bitte“ → F an der Ranke packen, W/S klettern,
// F oder Leertaste loslassen. Die Spielfigur (Game Animation Sample) bewegt sich mit dem Mover-Baustein, nicht mit
// CharacterMovement: darum Bewegung per Teleport-Effekt in den Flugmodus (kein Fallen), sonst per SetActorLocation.
#include "PortalisClimb.h"
#include "PortalisCharacters.h"
#include "PortalisLog.h"

#include "Components/CapsuleComponent.h"
#include "DefaultMovementSet/InstantMovementEffects/BasicInstantMovementEffects.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "MoverComponent.h"
#include "MoverSimulationTypes.h"

namespace
{
	const FName VineTag(TEXT("Kletterranke"));
	constexpr float GrabDistance = 180.f;   // so nah muss man an der Ranke stehen (waagerecht, cm)
	constexpr float HangOffset = 55.f;      // Abstand der Figur zur Ranke beim Klettern
	constexpr float ClimbSpeed = 240.f;     // cm/s

	float HalfHeight(const APawn* P)
	{
		if (const UCapsuleComponent* C = P ? P->FindComponentByClass<UCapsuleComponent>() : nullptr)
		{
			return C->GetScaledCapsuleHalfHeight();
		}
		return 90.f;
	}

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

	void SetMode(APawn* P, bool bClimb, bool bFall)
	{
		if (UMoverComponent* Mover = P->FindComponentByClass<UMoverComponent>())
		{
			Mover->QueueNextMode(bClimb ? DefaultModeNames::Flying : (bFall ? DefaultModeNames::Falling : DefaultModeNames::Walking));
		}
		else if (ACharacter* C = Cast<ACharacter>(P); C && C->GetCharacterMovement())
		{
			C->GetCharacterMovement()->StopMovementImmediately();
			C->GetCharacterMovement()->SetMovementMode(bClimb ? MOVE_Flying : (bFall ? MOVE_Falling : MOVE_Walking));
		}
	}
}

bool UPortalisClimbSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && !PortalisCharacters::IsMenuWorld(World) && Super::ShouldCreateSubsystem(Outer);
}

void UPortalisClimbSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	Collect();
}

void UPortalisClimbSubsystem::Collect()
{
	Vines.Reset();
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (!It->Tags.Contains(VineTag))
		{
			continue;
		}
		FVector Origin, Extent;
		It->GetActorBounds(false, Origin, Extent);
		FVine V;
		V.Axis = FVector(Origin.X, Origin.Y, 0.f);
		V.Bottom = Origin.Z - Extent.Z;
		V.Top = Origin.Z + Extent.Z;
		V.Inward = FRotator(0.f, It->GetActorRotation().Yaw, 0.f).Vector();
		Vines.Add(V);
	}
	if (Vines.Num() > 0)
	{
		UE_LOG(LogPortalis, Display, TEXT("[Klettern] %d Kletterranken"), Vines.Num());
	}
}

void UPortalisClimbSubsystem::Stop(ACharacter* /*Unused*/, bool bFall)
{
	Current = INDEX_NONE;
	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (APawn* P = PC ? PC->GetPawn() : nullptr)
	{
		SetMode(P, false, bFall);
	}
}

void UPortalisClimbSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	APawn* P = PC ? PC->GetPawn() : nullptr;
	if (!P || Vines.Num() == 0)
	{
		Current = INDEX_NONE;
		return;
	}
	const float Half = HalfHeight(P);
	const FVector Loc = P->GetActorLocation();
	const bool bGrab = PC->WasInputKeyJustPressed(EKeys::F);

	if (Current == INDEX_NONE)
	{
		if (!bGrab)
		{
			return;
		}
		// Nächste Ranke in Reichweite (F drücken, Blickrichtung egal)
		float Best = GrabDistance;
		for (int32 i = 0; i < Vines.Num(); ++i)
		{
			const FVine& V = Vines[i];
			const float Feet = Loc.Z - Half;
			const float D = FVector::Dist2D(Loc, V.Axis);
			if (D < Best && Feet > V.Bottom - 100.f && Feet < V.Top - 60.f)
			{
				Best = D;
				Current = i;
			}
		}
		if (Current != INDEX_NONE)
		{
			const FVine& V = Vines[Current];
			SetMode(P, true, false);
			UE_LOG(LogPortalis, Display, TEXT("[Klettern] an Ranke %d (%.0f–%.0f m)"), Current, V.Bottom / 100.f, V.Top / 100.f);
		}
		return;
	}

	const FVine& V = Vines[Current];
	if (bGrab || PC->WasInputKeyJustPressed(EKeys::SpaceBar))
	{
		Stop(nullptr, true);   // loslassen
		return;
	}
	const bool bUp = PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::Up);
	const bool bDown = PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::Down);
	const float Dir = bUp ? 1.f : (bDown ? -1.f : 0.f);
	const FRotator Face(0.f, V.Inward.Rotation().Yaw, 0.f);
	FVector Next = V.Axis - V.Inward * HangOffset;
	Next.Z = FMath::Max(Loc.Z, V.Bottom + Half) + Dir * ClimbSpeed * DeltaTime;
	if (Next.Z - Half >= V.Top + 5.f)
	{
		// oben angekommen: über die Kante auf den Steg zur Plattform
		MovePawn(P, V.Axis + V.Inward * 160.f + FVector(0.f, 0.f, V.Top + Half + 15.f), Face);
		Stop(nullptr, false);
		UE_LOG(LogPortalis, Display, TEXT("[Klettern] oben angekommen"));
		return;
	}
	if (Next.Z - Half <= V.Bottom + 2.f && Dir < 0.f)
	{
		Stop(nullptr, false);   // unten angekommen
		return;
	}
	MovePawn(P, Next, Face);
}
