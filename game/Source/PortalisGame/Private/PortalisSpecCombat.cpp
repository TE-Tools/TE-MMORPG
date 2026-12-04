// Skillungen (P2-42, Thomas 01.12.: „dass alle Skills für Chars fertig sind“): alle Fähigkeiten aus
// docs/planung/SKILLUNGEN-FAEHIGKEITEN.md Teil 2 und 4, die es vorher nur als Symbol gab.
//   Tank:      Schildschlag, Donnerstampfer, Rache, Schildblock, Letztes Bollwerk, Steinhaut, Schlachtruf
//   Nahkampf:  Tödlicher Stoß, Wirbelwind, Hinrichten, Klingenwall, Zweiter Atem, Schlachtrausch, Kampfeswut
//   Fernkampf: Kristallbarriere, Steinschwere, Sternenzorn, Fokus, Lichtschritt
//   Volk:      Standhaft (Erde), Glut der Ahnen (Feuer), Windsprung (Luft), Rankengriff (Natur), Gezeitenwelle (Wasser)
// Dazu dauerhaft: Tank blockt 15 %, Tank und Nahkampf parieren 5 % der Nahkampftreffer (PortalisUnit: ApplyMeleeDamage).
// Die Angriffe von Felsenhieb/Ansturm/Erdstoß (PortalisCombat.cpp), der Glutruferin (PortalisFireCombat.cpp) und die
// Heilungen (PortalisHealing.cpp, PC 1) bleiben dort.
#include "PortalisCombat.h"
#include "PortalisCharacters.h"
#include "PortalisHUD.h"
#include "PortalisLog.h"
#include "PortalisMonster.h"
#include "PortalisQuestUi.h"
#include "PortalisWindows.h"
#include "PortalisUnit.h"

#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "GameFramework/Pawn.h"
#include "MoverComponent.h"
#include "DefaultMovementSet/InstantMovementEffects/BasicInstantMovementEffects.h"
#include "UObject/UObjectIterator.h"

#define LOCTEXT_NAMESPACE "PortalisSpecCombat"

namespace
{
	const TCHAR* SlashFx = TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Slash.NS_Free_Magic_Slash");
	const TCHAR* Slash2Fx = TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Slash2.NS_Free_Magic_Slash2");
	const TCHAR* HitFx = TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1.NS_Free_Magic_Hit1");
	const TCHAR* BigHitFx = TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit2.NS_Free_Magic_Hit2");
	const TCHAR* AreaFx = TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Area1.NS_Free_Magic_Area1");
	const TCHAR* Area2Fx = TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Area2.NS_Free_Magic_Area2");
	const TCHAR* BuffFx = TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Buff.NS_Free_Magic_Buff");
	const TCHAR* AuraFx = TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Aura.NS_Free_Magic_Aura");
	const TCHAR* CircleFx = TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle1.NS_Free_Magic_Circle1");
	const TCHAR* LineFx = TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Attack_Line.NS_Free_Magic_Attack_Line");
	const TCHAR* ShoutMontage = TEXT("/Game/Characters/UEFN_Mannequin/Animations/Interactions/Shoves/AM_M_relaxed_ragdoll_shove_stand_F_A.AM_M_relaxed_ragdoll_shove_stand_F_A");
	const TCHAR* FallbackHit = TEXT("/Game/Characters/UEFN_Mannequin/Animations/Interactions/Takedowns/AM_M_relaxed_takedown_stand_F_A.AM_M_relaxed_takedown_stand_F_A");

	FString Sword(const TCHAR* Name)
	{
		return FString::Printf(TEXT("/Game/Portalis/Animationen/Schwert/AM_%s.AM_%s"), Name, Name);
	}

	const TSet<FName>& SpecIds()
	{
		static const TSet<FName> Ids = {
			TEXT("schildschlag"), TEXT("donnerstampfer"), TEXT("rache"), TEXT("schildblock"), TEXT("letztes-bollwerk"), TEXT("steinhaut"), TEXT("schlachtruf"),
			TEXT("toedlicher-stoss"), TEXT("wirbelwind"), TEXT("hinrichten"), TEXT("klingenwall"), TEXT("zweiter-atem"), TEXT("schlachtrausch"), TEXT("kampfeswut"),
			TEXT("kristallbarriere"), TEXT("steinschwere"), TEXT("sternenzorn"), TEXT("fokus"), TEXT("lichtschritt"),
			TEXT("standhaft"), TEXT("glut-der-ahnen"), TEXT("windsprung"), TEXT("rankengriff"), TEXT("gezeitenwelle"),
		};
		return Ids;
	}
}

float UPortalisCombatSubsystem::OutgoingDamageMult() const
{
	const double T = GetWorld()->GetTimeSeconds();
	float M = 1.f;
	if (T < SchlachtrauschUntil) { M += 0.2f; }
	if (T < SchlachtrufUntil) { M += 0.1f; }
	return M;
}

bool UPortalisCombatSubsystem::ConsumeSureCrit()
{
	if (SureCrits > 0)
	{
		--SureCrits;
		return true;
	}
	return false;
}

void UPortalisCombatSubsystem::SpecFloat(const FText& Text, const FLinearColor& Color)
{
	if (UPortalisHUDSubsystem* Hud = GetWorld()->GetSubsystem<UPortalisHUDSubsystem>())
	{
		Hud->AddFloatingText(PlayerUnit.Get(), Text.ToString(), Color);
	}
}

void UPortalisCombatSubsystem::MeleeStrike(UPortalisUnitComponent* T, float Pct, const TCHAR* Hieb, float Rate, float Rage)
{
	AActor* Me = PlayerUnit.IsValid() ? PlayerUnit->GetOwner() : nullptr;
	if (!Me || !T || !T->GetOwner())
	{
		return;
	}
	if (PlayMontage(Me, *Sword(Hieb), Rate) <= 0.f)
	{
		PlayMontage(Me, FallbackHit, 1.3f);
	}
	const bool bCrit = ConsumeSureCrit() || FMath::FRand() < 0.1f;
	T->ApplyDamage(WeaponDamage() * Pct * OutgoingDamageMult() * (bCrit ? 2.f : 1.f), bCrit);
	if (Rage > 0.f)
	{
		PlayerUnit->AddResource(Rage);
	}
	const FVector From = Me->GetActorLocation();
	const FVector To = T->GetOwner()->GetActorLocation();
	const FRotator Facing = (To - From).GetSafeNormal2D().Rotation();
	SpawnFireEffect(SlashFx, FMath::Lerp(From, To, 0.55f) + FVector(0, 0, 30), Facing, 0.4f);
	SpawnFireEffect(Pct >= 1.5f ? BigHitFx : HitFx, To + FVector(0, 0, 40), Facing, Pct >= 1.5f ? 0.7f : 0.5f);
}

TArray<UPortalisUnitComponent*> UPortalisCombatSubsystem::EnemiesAround(const FVector& Center, float Radius) const
{
	TArray<UPortalisUnitComponent*> Out;
	for (TObjectIterator<UPortalisUnitComponent> It; It; ++It)
	{
		UPortalisUnitComponent* U = *It;
		if (U->GetWorld() != GetWorld() || !U->bHostile || !U->IsAlive() || !U->GetOwner())
		{
			continue;
		}
		const FVector L = U->GetOwner()->GetActorLocation();
		if (FVector::Dist2D(L, Center) <= Radius && FMath::Abs(L.Z - Center.Z) < 500.f)
		{
			Out.Add(U);
		}
	}
	return Out;
}

void UPortalisCombatSubsystem::Knockback(UPortalisUnitComponent* U, const FVector& From, float Dist)
{
	AActor* A = U ? U->GetOwner() : nullptr;
	if (!A)
	{
		return;
	}
	const FVector L = A->GetActorLocation();
	const FVector Dir = (L - From).GetSafeNormal2D();
	if (Dir.IsNearlyZero())
	{
		return;
	}
	// Abstand Mitte–Boden beibehalten, am neuen Ort neu auf den Boden stellen
	const float Above = L.Z - GroundBelow(L, A).Z;
	FVector Next = L + Dir * Dist;
	Next.Z = GroundBelow(FVector(Next.X, Next.Y, L.Z + 200.f), A).Z + Above;
	A->SetActorLocation(Next, true);
	U->StunnedUntil = FMath::Max(U->StunnedUntil, GetWorld()->GetTimeSeconds() + 0.6);   // kurz aus dem Tritt
}

void UPortalisCombatSubsystem::MovePlayer(const FVector& To, bool bJump)
{
	AActor* Me = PlayerUnit.IsValid() ? PlayerUnit->GetOwner() : nullptr;
	UMoverComponent* Mover = Me ? Me->FindComponentByClass<UMoverComponent>() : nullptr;
	if (!Me)
	{
		return;
	}
	FallGraceUntil = GetWorld()->GetTimeSeconds() + (bJump ? 4.0 : 1.5);   // kein Fallschaden durch den Sprung
	if (bJump)
	{
		// Windsprung: kräftiger Satz nach vorn und oben (≈ 12 m)
		const FVector Fwd = (To - Me->GetActorLocation()).GetSafeNormal2D();
		if (Mover)
		{
			TSharedPtr<FApplyVelocityEffect> V = MakeShared<FApplyVelocityEffect>();
			V->VelocityToApply = Fwd * 860.f + FVector(0, 0, 720.f);
			V->ForceMovementMode = FName(TEXT("Falling"));
			Mover->QueueInstantMovementEffect(V);
		}
		return;
	}
	if (Mover)
	{
		TSharedPtr<FTeleportEffect> Tp = MakeShared<FTeleportEffect>();
		Tp->TargetLocation = To;
		Mover->QueueInstantMovementEffect(Tp);
		TSharedPtr<FApplyVelocityEffect> Fall = MakeShared<FApplyVelocityEffect>();
		Fall->VelocityToApply = FVector(0, 0, -10.f);
		Fall->ForceMovementMode = FName(TEXT("Falling"));
		Mover->QueueInstantMovementEffect(Fall);
	}
	else
	{
		Me->SetActorLocation(To, false, nullptr, ETeleportType::TeleportPhysics);
	}
}

bool UPortalisCombatSubsystem::UseSpecAbility(const FPortalisAbility& A)
{
	if (!SpecIds().Contains(A.Id))
	{
		return false;
	}
	UPortalisUnitComponent* P = PlayerUnit.Get();
	AActor* Me = P ? P->GetOwner() : nullptr;
	if (!Me)
	{
		return true;
	}
	const double T = GetWorld()->GetTimeSeconds();
	const FVector Feet = GroundBelow(Me->GetActorLocation(), Me);
	const FLinearColor Gold(1.f, 0.88f, 0.5f);
	float Cost = A.Cost;
	float Cooldown = A.Cooldown;
	bool bDone = false;
	const FName Id = A.Id;

	if (Id == TEXT("schildschlag"))
	{
		if (CheckTarget(0.f, 400.f))
		{
			FaceTarget();
			MeleeStrike(Target.Get(), 0.8f * (T < SteinhautUntil ? 1.3f : 1.f), TEXT("Hieb_Mitte"), 1.3f, 12.f);
			bDone = true;
		}
	}
	else if (Id == TEXT("donnerstampfer"))
	{
		PlayMontage(Me, *Sword(TEXT("Hieb_Senkrecht")), 1.2f);
		for (UPortalisUnitComponent* U : EnemiesAround(Me->GetActorLocation(), 800.f))
		{
			const bool bCrit = ConsumeSureCrit() || FMath::FRand() < 0.1f;
			U->ApplyDamage(WeaponDamage() * 0.6f * OutgoingDamageMult() * (bCrit ? 2.f : 1.f), bCrit);
			U->AttackSlowUntil = T + 10.0;
		}
		SpawnFireEffect(AreaFx, Feet + FVector(0, 0, 5), FRotator::ZeroRotator, 1.4f);
		SpawnDebris(Feet, 10, 300.f, 450.f);
		ElementBurst(Feet, 1.4f);
		bDone = true;
	}
	else if (Id == TEXT("rache"))
	{
		if (T - P->LastAvoidTime > 5.0)
		{
			Error(LOCTEXT("RacheNur", "Rache geht nur kurz nach einem Block oder Parieren"));
		}
		else if (CheckTarget(0.f, 400.f))
		{
			FaceTarget();
			MeleeStrike(Target.Get(), 1.2f * (T < SteinhautUntil ? 1.3f : 1.f), TEXT("Hieb_Aufwaerts"), 1.3f, 0.f);
			P->LastAvoidTime = -100.0;
			bDone = true;
		}
	}
	else if (Id == TEXT("schildblock"))
	{
		P->BlockAllUntil = T + 6.0;
		SpawnFireEffect(BuffFx, Feet, FRotator::ZeroRotator, 1.f);
		SpecFloat(LOCTEXT("SchildHoch", "Schild hoch!"), Gold);
		bDone = true;
	}
	else if (Id == TEXT("letztes-bollwerk"))
	{
		if (BollwerkBonus <= 0.f)
		{
			BollwerkBonus = P->MaxHealth * 0.3f;
			P->MaxHealth += BollwerkBonus;
			P->Health += BollwerkBonus;
		}
		BollwerkUntil = T + 15.0;
		SpawnFireEffect(AuraFx, Feet, FRotator::ZeroRotator, 1.2f);
		SpecFloat(LOCTEXT("Bollwerk", "+30 % Leben"), FLinearColor(0.5f, 1.f, 0.5f));
		bDone = true;
	}
	else if (Id == TEXT("steinhaut"))
	{
		SteinhautUntil = T + 10.0;
		SpawnFireEffect(BuffFx, Feet, FRotator::ZeroRotator, 1.f);
		ElementBurst(Feet, 0.8f);
		SpecFloat(LOCTEXT("Steinhaut", "Steinhaut"), Gold);
		bDone = true;
	}
	else if (Id == TEXT("schlachtruf"))
	{
		SchlachtrufUntil = T + 10.0;
		Cooldown = FMath::Max(Cooldown, 120.f);   // Plan: 2 min
		PlayMontage(Me, ShoutMontage, 1.4f);
		SpawnFireEffect(CircleFx, Feet + FVector(0, 0, 5), FRotator::ZeroRotator, 1.6f);
		SpecFloat(LOCTEXT("Schlachtruf", "Schlachtruf: +10 % Schaden und Rüstung"), Gold);
		bDone = true;
	}
	else if (Id == TEXT("toedlicher-stoss"))
	{
		if (CheckTarget(0.f, 400.f))
		{
			FaceTarget();
			MeleeStrike(Target.Get(), 1.8f, TEXT("Hieb_Schlag"), 1.15f, 0.f);
			bDone = true;
		}
	}
	else if (Id == TEXT("wirbelwind"))
	{
		PlayMontage(Me, *Sword(TEXT("Hieb_Seite")), 1.0f);
		int32 Hit = 0;
		for (UPortalisUnitComponent* U : EnemiesAround(Me->GetActorLocation(), 800.f))
		{
			const bool bCrit = ConsumeSureCrit() || FMath::FRand() < 0.1f;
			U->ApplyDamage(WeaponDamage() * OutgoingDamageMult() * (bCrit ? 2.f : 1.f), bCrit);
			++Hit;
		}
		for (int32 k = 0; k < 4; ++k)
		{
			SpawnFireEffect(Slash2Fx, Me->GetActorLocation() + FVector(0, 0, 20), FRotator(0.f, Me->GetActorRotation().Yaw + 90.f * k, 0.f), 0.6f);
		}
		SpawnFireEffect(Area2Fx, Feet + FVector(0, 0, 5), FRotator::ZeroRotator, 1.2f);
		UE_LOG(LogPortalis, Display, TEXT("[Skillung] Wirbelwind trifft %d"), Hit);
		bDone = true;
	}
	else if (Id == TEXT("hinrichten"))
	{
		UPortalisUnitComponent* Tgt = Target.Get();
		if (Tgt && Tgt->MaxHealth > 0.f && Tgt->Health / Tgt->MaxHealth > 0.2f)
		{
			Error(LOCTEXT("HinrichtenNur", "Hinrichten geht nur bei Zielen unter 20 % Leben"));
		}
		else if (CheckTarget(0.f, 400.f))
		{
			FaceTarget();
			const float Rage = FMath::Min(50.f, P->Resource);
			Cost = Rage;
			MeleeStrike(Tgt, 1.5f + 0.05f * (Rage - 20.f), TEXT("Hieb_Senkrecht"), 1.1f, 0.f);
			bDone = true;
		}
	}
	else if (Id == TEXT("klingenwall"))
	{
		P->ParryBoostUntil = T + 6.0;
		KlingenwallUntil = T + 6.0;
		Cost = FMath::Max(Cost, 10.f);
		SpawnFireEffect(Slash2Fx, Me->GetActorLocation(), Me->GetActorRotation(), 0.5f);
		SpecFloat(LOCTEXT("Klingenwall", "Klingenwall"), Gold);
		bDone = true;
	}
	else if (Id == TEXT("zweiter-atem"))
	{
		AtemTicks = 10;
		AtemPerTick = P->MaxHealth * 0.03f;
		AtemNextTick = T + 1.0;
		SpawnFireEffect(BuffFx, Feet, FRotator::ZeroRotator, 0.9f);
		bDone = true;
	}
	else if (Id == TEXT("schlachtrausch"))
	{
		SchlachtrauschUntil = T + 12.0;
		NextRageTick = T + 1.0;
		PlayMontage(Me, ShoutMontage, 1.4f);
		SpawnFireEffect(AuraFx, Feet, FRotator::ZeroRotator, 1.2f);
		SpecFloat(LOCTEXT("Rausch", "Schlachtrausch: +20 % Schaden"), FLinearColor(1.f, 0.4f, 0.25f));
		bDone = true;
	}
	else if (Id == TEXT("kampfeswut"))
	{
		Cost = FMath::Max(Cost, 20.f);
		if (P->Resource < Cost)
		{
			Error(LOCTEXT("ZuWenigWut", "Nicht genug Wut"));
		}
		else
		{
			SureCrits = 3;
			SpawnFireEffect(AuraFx, Feet, FRotator::ZeroRotator, 0.8f);
			SpecFloat(LOCTEXT("Kampfeswut", "3 sichere Volltreffer"), FLinearColor(1.f, 0.4f, 0.25f));
			bDone = true;
		}
	}
	else if (Id == TEXT("kristallbarriere"))
	{
		Cost = FMath::Max(Cost, 6.f);
		if (P->Resource < Cost)
		{
			Error(LOCTEXT("ZuWenigMana", "Nicht genug Mana"));
		}
		else
		{
			P->Absorb = SpellPower() * 3.f;
			P->AbsorbUntil = T + 15.0;
			SpawnFireEffect(AuraFx, Feet, FRotator::ZeroRotator, 1.f);
			SpecFloat(LOCTEXT("Barriere", "Barriere"), FLinearColor(0.6f, 0.85f, 1.f));
			bDone = true;
		}
	}
	else if (Id == TEXT("steinschwere"))
	{
		int32 Hit = 0;
		for (UPortalisUnitComponent* U : EnemiesAround(Me->GetActorLocation(), 800.f))
		{
			U->SlowedUntil = T + 6.0;
			U->ApplyDamage(0.f);   // zählt als Angriff
			++Hit;
		}
		PlayMontage(Me, ShoutMontage, 1.6f);
		SpawnFireEffect(AreaFx, Feet + FVector(0, 0, 5), FRotator::ZeroRotator, 1.4f);
		ElementBurst(Feet, 1.2f);
		UE_LOG(LogPortalis, Display, TEXT("[Skillung] Steinschwere verlangsamt %d"), Hit);
		bDone = true;
	}
	else if (Id == TEXT("sternenzorn"))
	{
		SternenzornUntil = T + 15.0;
		SpawnFireEffect(AuraFx, Feet, FRotator::ZeroRotator, 1.f);
		SpecFloat(LOCTEXT("Sternenzorn", "Doppelte Funken"), FLinearColor(1.f, 0.85f, 0.4f));
		bDone = true;
	}
	else if (Id == TEXT("fokus"))
	{
		bFocusReady = true;
		SpawnFireEffect(BuffFx, Feet, FRotator::ZeroRotator, 0.8f);
		SpecFloat(LOCTEXT("Fokus", "Nächster Zauber sofort"), FLinearColor(0.7f, 0.85f, 1.f));
		bDone = true;
	}
	else if (Id == TEXT("lichtschritt") || Id == TEXT("windsprung"))
	{
		const bool bJump = Id == TEXT("windsprung");
		const FVector Fwd = Me->GetActorForwardVector().GetSafeNormal2D();
		const float Dist = bJump ? 1200.f : 1000.f;
		FVector To = Me->GetActorLocation() + Fwd * Dist;
		if (!bJump)
		{
			// nicht durch Wände: vor dem ersten Hindernis anhalten, dann auf den Boden stellen
			FHitResult Hit;
			FCollisionQueryParams Q(SCENE_QUERY_STAT(PortalisBlink), false, Me);
			if (GetWorld()->SweepSingleByChannel(Hit, Me->GetActorLocation(), To, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(34.f, 80.f), Q))
			{
				To = Hit.Location - Fwd * 40.f;
			}
			To.Z = GroundBelow(To + FVector(0, 0, 150.f), Me).Z + 95.f;
			SpawnFireEffect(LineFx, Me->GetActorLocation(), Fwd.Rotation(), 0.6f);
		}
		SpawnFireEffect(BuffFx, Feet, FRotator::ZeroRotator, 0.9f);
		ElementBurst(Feet, 0.8f);
		MovePlayer(To, bJump);
		bDone = true;
	}
	else if (Id == TEXT("standhaft"))
	{
		StandhaftUntil = T + 4.0;
		P->StunnedUntil = 0.0;
		P->SlowedUntil = 0.0;
		SpawnFireEffect(CircleFx, Feet + FVector(0, 0, 5), FRotator::ZeroRotator, 1.2f);
		SpawnDebris(Feet, 8, 150.f, 300.f);
		SpecFloat(LOCTEXT("Standhaft", "Standhaft"), Gold);
		bDone = true;
	}
	else if (Id == TEXT("glut-der-ahnen"))
	{
		P->ThornsUntil = T + 8.0;
		P->ThornsDamage = 5.f + 2.f * PlayerLevel;
		SpawnFireEffect(AuraFx, Feet, FRotator::ZeroRotator, 1.2f);
		ElementBurst(Feet, 1.f);
		SpecFloat(LOCTEXT("Glut", "Glühende Haut"), FLinearColor(1.f, 0.5f, 0.1f));
		bDone = true;
	}
	else if (Id == TEXT("rankengriff"))
	{
		int32 Hit = 0;
		for (UPortalisUnitComponent* U : EnemiesAround(Me->GetActorLocation(), 600.f))
		{
			U->RootedUntil = T + 2.0;
			U->ApplyDamage(0.f);
			ElementBurst(GroundBelow(U->GetOwner()->GetActorLocation(), U->GetOwner()), 0.7f);
			++Hit;
		}
		ElementBurst(Feet, 1.3f);
		UE_LOG(LogPortalis, Display, TEXT("[Skillung] Rankengriff hält %d fest"), Hit);
		bDone = true;
	}
	else if (Id == TEXT("gezeitenwelle"))
	{
		int32 Hit = 0;
		for (UPortalisUnitComponent* U : EnemiesAround(Me->GetActorLocation(), 800.f))
		{
			Knockback(U, Me->GetActorLocation(), 500.f);
			U->ApplyDamage(0.f);
			++Hit;
		}
		PlayMontage(Me, ShoutMontage, 1.4f);
		SpawnFireEffect(Area2Fx, Feet + FVector(0, 0, 5), FRotator::ZeroRotator, 1.6f);
		ElementBurst(Feet, 1.4f);
		UE_LOG(LogPortalis, Display, TEXT("[Skillung] Gezeitenwelle stößt %d zurück"), Hit);
		bDone = true;
	}

	if (bDone)
	{
		P->Resource = FMath::Max(0.f, P->Resource - Cost);
		GlobalReadyAt = T + 1.0;   // globale Abklingzeit wie in PortalisCombat.cpp
		ReadyAt.Add(Id, T + Cooldown);
		UE_LOG(LogPortalis, Display, TEXT("Fähigkeit: %s"), *A.Name.ToString());
	}
	return true;
}

void UPortalisCombatSubsystem::UpdateSpecCombat(float DeltaTime)
{
	UPortalisUnitComponent* P = PlayerUnit.Get();
	if (!P)
	{
		return;
	}
	const double T = GetWorld()->GetTimeSeconds();
	const FName Spec = PortalisCharacters::Active().ClassId;

	// Dauerhaft je Skillung: Tank blockt, Tank und Nahkampf parieren
	P->BlockChance = Spec == TEXT("tank") ? 0.15f : 0.f;
	P->ParryChance = (Spec == TEXT("tank") || Spec == TEXT("nahkampf")) ? 0.05f : 0.f;

	// Erlittener Schaden: Steinhaut −15 %, Klingenwall −20 %, Schlachtruf (Rüstung) −10 %
	float Taken = 1.f;
	if (T < SteinhautUntil) { Taken -= 0.15f; }
	if (T < KlingenwallUntil) { Taken -= 0.2f; }
	if (T < SchlachtrufUntil) { Taken -= 0.1f; }
	P->DamageTakenMult = FMath::Max(0.5f, Taken);

	// Schlachtrausch: +5 Wut je Sekunde
	if (T < SchlachtrauschUntil && T >= NextRageTick)
	{
		NextRageTick = T + 1.0;
		P->AddResource(5.f);
	}
	// Zweiter Atem: 10 × 3 % Leben
	if (AtemTicks > 0 && T >= AtemNextTick)
	{
		AtemNextTick = T + 1.0;
		--AtemTicks;
		Heal(P, AtemPerTick);
	}
	// Letztes Bollwerk vorbei: Lebenszuwachs wieder weg
	if (BollwerkBonus > 0.f && T >= BollwerkUntil)
	{
		P->MaxHealth = FMath::Max(1.f, P->MaxHealth - BollwerkBonus);
		P->Health = FMath::Min(P->Health, P->MaxHealth);
		BollwerkBonus = 0.f;
	}
	// Standhaft: 4 s nicht zu betäuben oder zu verlangsamen
	if (T < StandhaftUntil)
	{
		P->StunnedUntil = 0.0;
		P->SlowedUntil = 0.0;
	}
	// Geblockt / pariert anzeigen
	if (P->LastAvoidTime > LastAvoidShown)
	{
		LastAvoidShown = P->LastAvoidTime;
		SpecFloat(LOCTEXT("Abgewehrt", "Abgewehrt"), FLinearColor(0.8f, 0.85f, 0.95f));
	}

	// Test (-PortalisSkillTest): nach 8 s alle 10 Plätze der Leiste nacheinander gegen das nächste Ziel benutzen,
	// Ergebnis ins Protokoll, Bild nach Platz 3 und 6, dann beenden. Ziel: Übungspuppen (-dpcvars=portalis.Uebungspuppen=1).
	static double TestStart = -1.0, TestNext = 0.0;
	static int32 TestSlot = 0;
	if (FParse::Param(FCommandLine::Get(), TEXT("PortalisSkillTest")))
	{
		if (TestStart < 0.0)
		{
			TestStart = T;
			TestNext = T + 8.0;
		}
		if (T >= TestNext && TestSlot <= NumSlots)
		{
			if (TestSlot > 0)
			{
				const FPortalisAbility* Prev = GetSlotAbility(TestSlot - 1);
				UE_LOG(LogPortalis, Display, TEXT("[SkillTest] %s Platz %d %s: %s | Leben %.0f/%.0f, Ressource %.0f, Ziel %s %.0f"),
					*Spec.ToString(), TestSlot, Prev ? *Prev->Name.ToString() : TEXT("-"),
					!ErrorText.IsEmpty() ? *ErrorText.ToString() : TEXT("ok"),
					P->Health, P->MaxHealth, P->Resource, Target.IsValid() ? *Target->DisplayName.ToString() : TEXT("-"), Target.IsValid() ? Target->Health : 0.f);
				if (TestSlot == 3 || TestSlot == 6)
				{
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Rundgang/Screenshots") / FString::Printf(TEXT("skilltest_%s_%d.png"), *Spec.ToString(), TestSlot), false, false);
				}
			}
			if (TestSlot == NumSlots)
			{
				++TestSlot;
				GEngine->Exec(GetWorld(), TEXT("quit"));
				return;
			}
			if (!Target.IsValid() || !Target->IsAlive())
			{
				TargetNearestEnemy();
			}
			P->Resource = P->MaxResource;
			GlobalReadyAt = 0.0;
			ReadyAt.Reset();
			ErrorText = FText::GetEmpty();
			UseSlot(TestSlot);
			++TestSlot;
			TestNext = T + 2.8;
		}
	}

	// Test (-PortalisWegpunktTest=<quest>, P2-49): Quest annehmen, Bilder vom Questziel – nach vorn, nach hinten, Karte
	{
		FString WpQuest;
		static double WpNext = 8.0;
		static int32 WpStep = 0;
		if (FParse::Value(FCommandLine::Get(), TEXT("PortalisWegpunktTest="), WpQuest) && T >= WpNext && WpStep >= 0)
		{
			APawn* Pawn = Cast<APawn>(P->GetOwner());
			AController* Ctl = Pawn ? Pawn->GetController() : nullptr;
			auto Shot = [&](const TCHAR* Name)
			{
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Rundgang/Screenshots") / FString::Printf(TEXT("wegpunkt_%s.png"), Name), true, false);
			};
			switch (WpStep)
			{
			case 0: GEngine->Exec(GetWorld(), *FString::Printf(TEXT("portalis.Quest annehmen %s"), *WpQuest)); break;
			case 1:
				if (const UPortalisQuestUiSubsystem* Ui = GetWorld()->GetSubsystem<UPortalisQuestUiSubsystem>())
				{
					FVector G;
					const bool bHas = Ui->GetFocusTarget(G);
					UE_LOG(LogPortalis, Display, TEXT("[WegpunktTest] Ziel %s, %.0f m"), bHas ? TEXT("ja") : TEXT("nein"), bHas && Pawn ? FVector::Dist2D(G, Pawn->GetActorLocation()) / 100.f : 0.f);
					if (bHas && Ctl && Pawn) { Ctl->SetControlRotation(FRotator(-15.f, (G - Pawn->GetActorLocation()).Rotation().Yaw, 0.f)); }
				}
				break;
			case 2: Shot(TEXT("vorn")); break;
			case 3: if (Ctl) { FRotator R = Ctl->GetControlRotation(); R.Yaw += 150.f; Ctl->SetControlRotation(R); } break;
			case 4: Shot(TEXT("hinten")); break;
			case 5: UPortalisHUDSubsystem::SetMapOpen(true); break;
			case 6: Shot(TEXT("karte")); break;
			default: GEngine->Exec(GetWorld(), TEXT("quit")); WpStep = -2; break;
			}
			++WpStep;
			WpNext = T + 1.5;
		}
	}

	// Test (-PortalisAggroTest=<gegnerart>, P2-45/P2-46): 25 m vor den nächsten Gegner dieser Art stellen, mit Platz 1
	// angreifen und jede Sekunde protokollieren, ob er herankommt, zuschlägt und beim Tod Beute gibt. Dann beenden.
	FString AggroType;
	static double AggroNext = 8.0;
	static int32 AggroStep = 0;
	static TWeakObjectPtr<APortalisMonster> AggroMonster;
	if (FParse::Value(FCommandLine::Get(), TEXT("PortalisAggroTest="), AggroType) && T >= AggroNext && AggroStep >= 0)
	{
		APawn* Pawn = Cast<APawn>(P->GetOwner());
		if (AggroStep == 0)
		{
			float Best = 1e12f;
			for (TActorIterator<APortalisMonster> It(GetWorld()); It; ++It)
			{
				const float D = FVector::DistSquared(It->GetActorLocation(), Pawn->GetActorLocation());
				if (It->GetType() && It->GetType()->Id == FName(*AggroType) && D < Best)
				{
					Best = D;
					AggroMonster = *It;
				}
			}
			if (!AggroMonster.IsValid())
			{
				UE_LOG(LogPortalis, Warning, TEXT("[AggroTest] keine Gegnerart %s auf der Karte"), *AggroType);
				GEngine->Exec(GetWorld(), TEXT("quit"));
				AggroStep = -1;
				return;
			}
			const FVector L = AggroMonster->GetActorLocation();
			TeleportToMeters(L.X / 100.f - 18.f, L.Y / 100.f - 18.f);   // schräg davor: Drehen zum Ziel mitprüfen
			P->MaxHealth = P->Health = 100000.f;
			AggroNext = T + 3.0;
			++AggroStep;
			return;
		}
		APortalisMonster* M = AggroMonster.Get();
		const float Dist = M ? FVector::Dist2D(M->GetActorLocation(), Pawn->GetActorLocation()) / 100.f : -1.f;
		const bool bDead = !M || !M->Unit->IsAlive();
		const float Off = M ? FMath::Abs(FRotator::NormalizeAxis((M->GetActorLocation() - Pawn->GetActorLocation()).Rotation().Yaw - Pawn->GetActorRotation().Yaw)) : 0.f;
		UE_LOG(LogPortalis, Display, TEXT("[AggroTest] %ds: Abstand %.1f m, Blick %.0f° neben dem Ziel, Gegner-Leben %.0f/%.0f, Spieler-Leben %.0f, Fehler: %s"),
			AggroStep, Dist, Off, M ? M->Unit->Health : 0.f, M ? M->Unit->MaxHealth : 0.f, P->Health, *ErrorText.ToString());
		if (AggroStep == 1 || (AggroStep % 3 == 0 && !bDead))
		{
			Target = M ? M->Unit : nullptr;
			P->Resource = P->MaxResource;
			GlobalReadyAt = 0.0;
			ReadyAt.Reset();
			ErrorText = FText::GetEmpty();
			UseSlot(0);
		}
		if (AggroStep == 12)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Rundgang/Screenshots") / FString::Printf(TEXT("aggrotest_%s.png"), *AggroType), false, false);
		}
		if (AggroStep == 14 && M && M->Unit->IsAlive())
		{
			M->Unit->ApplyDamage(M->Unit->Health + 1.f);   // Beute prüfen
		}
		if (AggroStep == 15 && M)
		{
			TeleportToMeters(M->GetActorLocation().X / 100.f - 2.f, M->GetActorLocation().Y / 100.f - 2.f);   // zur Leiche gehen
		}
		if (AggroStep == 16 && M)
		{
			// Beute liegt am Gegner (nicht automatisch): Fenster öffnen und alles nehmen, wie Taste F
			UE_LOG(LogPortalis, Display, TEXT("[AggroTest] Beute am Gegner: %s (%d Gegenstände, %lld Kupfer)"), M->HasLoot() ? TEXT("ja") : TEXT("nein"), M->Loot.Num(), M->LootCopper);
			if (UPortalisWindowsSubsystem* Win = GetWorld()->GetSubsystem<UPortalisWindowsSubsystem>(); Win && M->HasLoot())
			{
				Win->OpenLoot(M);
			}
		}
		if (AggroStep == 17)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Rundgang/Screenshots") / FString::Printf(TEXT("beute_%s.png"), *AggroType), true, false);
		}
		if (AggroStep == 18 && M)
		{
			if (UPortalisWindowsSubsystem* Win = GetWorld()->GetSubsystem<UPortalisWindowsSubsystem>()) { Win->TakeAllLoot(); }
			UE_LOG(LogPortalis, Display, TEXT("[AggroTest] nach dem Aufheben: Beute übrig %s"), M->HasLoot() ? TEXT("ja") : TEXT("nein"));
		}
		if (AggroStep >= 19)
		{
			AggroStep = -1;
			GEngine->Exec(GetWorld(), TEXT("quit"));
			return;
		}
		++AggroStep;
		AggroNext = T + 1.0;
	}
}

#undef LOCTEXT_NAMESPACE
