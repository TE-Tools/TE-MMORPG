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

#define LOCTEXT_NAMESPACE "PortalisHazards"

namespace
{
	constexpr float LavaSurfaceCm = 0.f;      // wie LavaLevel in PortalisGlutkessel.cpp
	constexpr float LavaTickSeconds = 0.5f;
	constexpr float LavaDamageShare = 0.06f;  // Anteil des Höchstlebens je Takt
}

void UPortalisCombatSubsystem::UpdateHazards(APawn* Pawn, float DeltaTime)
{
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
