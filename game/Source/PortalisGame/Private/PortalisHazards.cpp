// Gefahren der Welt (Thomas, 01.12.: „Grund weiter bauen“).
// Glutkessel: Die Lava ist eine Fläche auf 0 m (PortalisGlutkessel.cpp; sie behält beim Speichern ihre Kollision, man läuft also darauf)
// – wer darauf steht, verbrennt: alle 0,5 s 6 % des Lebens (in gut 8 s tot).
// Ezhari (Glutruferin) halten Glut besser aus: halber Schaden.
#include "PortalisCharacters.h"
#include "PortalisCombat.h"
#include "PortalisHUD.h"
#include "PortalisLog.h"
#include "PortalisUnit.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "MoverComponent.h"
#include "DefaultMovementSet/InstantMovementEffects/BasicInstantMovementEffects.h"

#define LOCTEXT_NAMESPACE "PortalisHazards"

namespace
{
	constexpr float LavaSurfaceCm = 0.f;      // wie LavaLevel in PortalisGlutkessel.cpp
	constexpr float LavaTickSeconds = 0.5f;
	constexpr float LavaDamageShare = 0.06f;  // Anteil des Höchstlebens je Takt
}

namespace
{
	TAutoConsoleVariable<bool> CVarFallDamage(TEXT("portalis.Fallschaden"), true, TEXT("Leichter Fallschaden an (1) oder aus (0)"));
	constexpr float FallSafeSpeed = 990.f;     // ≈ 5 m Fall: kein Schaden
	constexpr float FallDeadlySpeed = 2425.f;  // ≈ 30 m Fall: tödlich

	FAutoConsoleCommandWithWorldAndArgs CmdFall(TEXT("portalis.Sturz"), TEXT("Test: Figur <Meter> hoch setzen und fallen lassen (Fallschaden prüfen)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UPortalisCombatSubsystem* C = World ? World->GetSubsystem<UPortalisCombatSubsystem>() : nullptr)
			{
				C->TestFall(Args.Num() > 0 ? FCString::Atof(*Args[0]) : 12.f);
			}
		}));
}

void UPortalisCombatSubsystem::TestFall(float Meters)
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!Pawn)
	{
		return;
	}
	const FVector Up = Pawn->GetActorLocation() + FVector(0, 0, Meters * 100.f);
	// Die Spielfigur bewegt sich mit Mover: dessen Teleport benutzen (einfaches Versetzen hält Mover nicht fest – die Figur schwebt)
	if (UMoverComponent* Mover = Pawn->FindComponentByClass<UMoverComponent>())
	{
		TSharedPtr<FTeleportEffect> Tp = MakeShared<FTeleportEffect>();
		Tp->TargetLocation = Up;
		Mover->QueueInstantMovementEffect(Tp);
		// Nach dem Teleport bliebe Mover im Gehen-Modus (ohne Eingabe keine Bodenprüfung) – ausdrücklich ins Fallen schalten
		TSharedPtr<FApplyVelocityEffect> Fall = MakeShared<FApplyVelocityEffect>();
		Fall->VelocityToApply = FVector(0, 0, -10.f);
		Fall->ForceMovementMode = FName(TEXT("Falling"));
		Mover->QueueInstantMovementEffect(Fall);
	}
	else
	{
		Pawn->SetActorLocation(Up, false, nullptr, ETeleportType::TeleportPhysics);
	}
	FallIgnoreJumpUntil = GetWorld()->GetTimeSeconds() + 1.0;   // diesen Sprung nicht als Teleport werten
	FallGraceUntil = 0.0;
	FallDebugUntil = GetWorld()->GetTimeSeconds() + 5.0;
	FallMinVz = 0.f;
	UE_LOG(LogPortalis, Display, TEXT("[Gefahr] Test: Sturz aus %.0f m"), Meters);
}

// Leichter Fallschaden (P2-31, Thomas 01.12.: „Fallschaden fehlt, leicht“): unabhängig vom Bewegungssystem über die
// Geschwindigkeit der Figur – beim Aufkommen zählt die tiefste Fallgeschwindigkeit. Bis 5 m nichts, darüber linear bis tödlich (30 m).
void UPortalisCombatSubsystem::UpdateFall(APawn* Pawn, float DeltaTime)
{
	UWorld* World = GetWorld();
	UPortalisUnitComponent* P = PlayerUnit.Get();
	if (!World || !Pawn || !P || DeltaTime <= 0.f)
	{
		return;
	}
	const double T = World->GetTimeSeconds();
	const FVector Pos = Pawn->GetActorLocation();
	static bool bSturzTestDone = false;
	if (!bSturzTestDone && T > 8.0 && FParse::Param(FCommandLine::Get(), TEXT("PortalisSturzTest")))
	{
		bSturzTestDone = true;
		TestFall(14.f);   // Test ohne Tour: nach 8 s aus 14 m fallen
	}
	if (!bFallInit)
	{
		bFallInit = true;
		FallGraceUntil = T + 3.0;   // Kartenstart / Weiterspielen am letzten Ort
	}
	// Teleport (Tor, Tour, Weiterspielen): großer Sprung in einem Bild → Fall vergessen, kurze Schonfrist
	if (FVector::Dist(Pos, FallLastPos) > 1500.f * FMath::Max(DeltaTime, 0.016f) * 10.f && T >= FallIgnoreJumpUntil)
	{
		FallGraceUntil = FMath::Max(FallGraceUntil, T + 1.5);
		FallMinVz = 0.f;
	}
	// Geschwindigkeit aus der Positionsänderung – unabhängig davon, ob die Figur Mover oder CharacterMovement nutzt
	const float Vz = FMath::Min(Pawn->GetVelocity().Z, float(Pos.Z - FallLastPos.Z) / DeltaTime);
	FallLastPos = Pos;
	if (T < FallDebugUntil && T >= FallDebugNext)
	{
		FallDebugNext = T + 0.25;
		UE_LOG(LogPortalis, Display, TEXT("[Gefahr] Test-Sturz: Höhe %.0f cm, Fallgeschwindigkeit %.0f cm/s (Velocity %.0f)"), Pos.Z, Vz, Pawn->GetVelocity().Z);
	}
	if (Vz < -50.f)
	{
		FallMinVz = FMath::Min(FallMinVz, Vz);   // fällt noch
		return;
	}
	const float Speed = -FallMinVz;
	FallMinVz = 0.f;
	// Federleicht (Luftvolk, passive Volksfähigkeit, P2-42): kein Fallschaden bis 15 m (≈ 1715 cm/s)
	const float Safe = PortalisCharacters::Active().PeopleId == TEXT("rhimen") ? 1715.f : FallSafeSpeed;
	if (Speed <= Safe || T < FallGraceUntil || bPlayerDead || !P->IsAlive() || !CVarFallDamage.GetValueOnGameThread())
	{
		return;
	}
	const float Share = FMath::Clamp((Speed - Safe) / (FallDeadlySpeed - Safe), 0.f, 1.f);
	const float Damage = FMath::Max(1.f, FMath::RoundToFloat(P->MaxHealth * Share));
	P->ApplyDamage(Damage);
	if (UPortalisHUDSubsystem* Hud = World->GetSubsystem<UPortalisHUDSubsystem>())
	{
		Hud->AddFloatingText(P, FString::Printf(TEXT("Sturz -%.0f"), Damage), FLinearColor(1.f, 0.25f, 0.2f));
	}
	UE_LOG(LogPortalis, Display, TEXT("[Gefahr] Sturz mit %.0f cm/s: %.0f Schaden (%.0f %%)"), Speed, Damage, Share * 100.f);
}

void UPortalisCombatSubsystem::UpdateHazards(APawn* Pawn, float DeltaTime)
{
	UpdateFall(Pawn, DeltaTime);
	UWorld* World = GetWorld();
	UPortalisUnitComponent* P = PlayerUnit.Get();
	if (!World || !Pawn || !P || bPlayerDead || !P->IsAlive() || !World->GetMapName().EndsWith(TEXT("Glutkessel")))
	{
		return;
	}
	// Boden unter den Füßen suchen: Die Lavafläche (0 m) ist begehbar, alles andere Gelände liegt mindestens 0,6 m höher.
	const FVector L = Pawn->GetActorLocation();
	FHitResult Hit;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(PortalisLava), false, Pawn);
	const bool bGround = World->LineTraceSingleByChannel(Hit, L, L - FVector(0, 0, Pawn->GetSimpleCollisionHalfHeight() + 60.f), ECC_WorldStatic, Q);
	const float FeetZ = bGround ? Hit.Location.Z : L.Z - Pawn->GetSimpleCollisionHalfHeight();
	if (FeetZ > LavaSurfaceCm + 25.f)
	{
		return;
	}
	const double T = World->GetTimeSeconds();
	if (T < HazardNextTick)
	{
		return;
	}
	HazardNextTick = T + LavaTickSeconds;
	const bool bEzhari = PortalisCharacters::Active().PeopleId == FName(TEXT("ezhari"));
	const float Damage = FMath::Max(1.f, P->MaxHealth * LavaDamageShare * (bEzhari ? 0.5f : 1.f));
	P->ApplyDamage(Damage);
	if (T - HazardWarnedAt > 4.0)
	{
		HazardWarnedAt = T;
		Banner(bEzhari ? LOCTEXT("LavaEzhari", "Die Lava brennt – selbst für eine Ezhari ist das zu heiß!") : LOCTEXT("Lava", "Lava! Raus hier, du verbrennst!"));
		UE_LOG(LogPortalis, Display, TEXT("[Gefahr] Lava: %.0f Schaden je %.1f s (Füße bei %.0f cm)"), Damage, LavaTickSeconds, FeetZ);
	}
}

#undef LOCTEXT_NAMESPACE
