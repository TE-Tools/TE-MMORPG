// Klettern an Ranken – siehe PortalisClimb.h
#include "PortalisClimb.h"
#include "PortalisLog.h"

#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

namespace
{
	const FName VineTag(TEXT("Kletterranke"));
	constexpr float GrabDistance = 140.f;   // so nah muss man an der Ranke stehen (waagerecht, cm)
	constexpr float HangOffset = 55.f;      // Abstand der Figur zur Ranke beim Klettern
	constexpr float ClimbSpeed = 240.f;     // cm/s
}

bool UPortalisClimbSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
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

void UPortalisClimbSubsystem::Stop(ACharacter* C, bool bFall)
{
	Current = INDEX_NONE;
	if (C && C->GetCharacterMovement())
	{
		C->GetCharacterMovement()->SetMovementMode(bFall ? MOVE_Falling : MOVE_Walking);
	}
}

void UPortalisClimbSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	ACharacter* C = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
	if (!C || !C->GetCharacterMovement() || Vines.Num() == 0)
	{
		Current = INDEX_NONE;
		return;
	}
	const float Half = C->GetCapsuleComponent() ? C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.f;
	const FVector Loc = C->GetActorLocation();
	const bool bUp = PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::Up);
	const bool bDown = PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::Down);

	if (Current == INDEX_NONE)
	{
		if (!bUp)
		{
			return;
		}
		// Ranke in Reichweite, Figur schaut ungefähr zur Ranke/Plattform
		const FVector Facing = FRotator(0.f, C->GetActorRotation().Yaw, 0.f).Vector();
		for (int32 i = 0; i < Vines.Num(); ++i)
		{
			const FVine& V = Vines[i];
			const float Feet = Loc.Z - Half;
			if (FVector::Dist2D(Loc, V.Axis) < GrabDistance && Feet > V.Bottom - 80.f && Feet < V.Top - 60.f && FVector::DotProduct(Facing, V.Inward) > 0.2f)
			{
				Current = i;
				C->GetCharacterMovement()->StopMovementImmediately();
				C->GetCharacterMovement()->SetMovementMode(MOVE_None);   // wir bewegen selbst
				C->SetActorRotation(FRotator(0.f, V.Inward.Rotation().Yaw, 0.f));
				UE_LOG(LogPortalis, Display, TEXT("[Klettern] an Ranke %d (%.0f–%.0f m)"), i, V.Bottom / 100.f, V.Top / 100.f);
				break;
			}
		}
		return;
	}

	const FVine& V = Vines[Current];
	if (PC->WasInputKeyJustPressed(EKeys::SpaceBar))
	{
		Stop(C, true);   // loslassen
		return;
	}
	const float Dir = bUp ? 1.f : (bDown ? -1.f : 0.f);
	FVector Next = V.Axis - V.Inward * HangOffset;
	Next.Z = Loc.Z + Dir * ClimbSpeed * DeltaTime;
	const float Feet = Next.Z - Half;
	if (Feet >= V.Top + 5.f)
	{
		// oben angekommen: über die Kante auf die Plattform
		const FVector OnTop = V.Axis + V.Inward * 160.f + FVector(0.f, 0.f, V.Top + Half + 10.f);
		C->SetActorLocation(OnTop, false, nullptr, ETeleportType::TeleportPhysics);
		Stop(C, false);
		UE_LOG(LogPortalis, Display, TEXT("[Klettern] oben angekommen"));
		return;
	}
	if (Feet <= V.Bottom && Dir < 0.f)
	{
		Stop(C, true);   // unten: auf den Boden fallen lassen (wenige Zentimeter)
		return;
	}
	C->SetActorLocation(Next, false, nullptr, ETeleportType::TeleportPhysics);
}
