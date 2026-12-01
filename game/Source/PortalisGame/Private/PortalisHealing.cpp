// Heiler (SKILLUNGEN-FAEHIGKEITEN.md „Heiler“; Thomas, 01.12.: „bitte Heilzauber einbauen, dann den Heilring und dass man
// Klickzauber pflegen kann, dass die Heilungen über das Interface gestartet werden können“).
//   1 Linderndes Licht   2,5 s Zauber, 4 % Mana, heilt 220 % Zaubermacht
//   2 Rasches Licht      1,5 s Zauber, 9 % Mana, heilt 200 %
//   3 Erneuerung         sofort, 5 % Mana, 180 % über 12 s (4 × alle 3 s), im Laufen
//   4 Heilkreis          1,5 s Zauber, 12 % Mana, 10 s Abkl.: leuchtender Ring 8 m am Boden, 8 s lang heilt er jeden darin (insg. 150 %)
//   5 Lichtschild        sofort, 6 % Mana, 6 s Abkl.: fängt 250 % Zaubermacht Schaden ab, 15 s
//   6 Läuterung          sofort, 4 % Mana, 8 s Abkl.: löst Betäubung und Verlangsamung
//   7 Lichtflut          sofort, 2 min Abkl.: 15 s Heilungen +25 %, Kosten −25 %
//   8 Segen des Steins   sofort, 8 % Mana: Gruppe 1 h +8 % Leben
// Ziel einer Heilung: Klickzauber-Ziel → Gruppenmitglied unter der Maus → freundliches Ziel → man selbst.
// Klickzauber: Mausknopf + Umschalt/Strg auf einem Gruppenmitglied wirkt den zugewiesenen Zauber (Fenster „Klickzauber“).
#include "PortalisCharacters.h"
#include "PortalisCombat.h"
#include "PortalisHUD.h"
#include "PortalisLog.h"
#include "PortalisUnit.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/ConfigCacheIni.h"

#define LOCTEXT_NAMESPACE "PortalisHealing"

namespace
{
	constexpr float HealRange = 4000.f;   // 40 m

	struct FHealSpell { const TCHAR* Id; float Cast; float ManaPct; float Cooldown; };
	const FHealSpell HealSpells[] = {
		{ TEXT("linderndes-licht"), 2.5f, 0.04f, 0.f },
		{ TEXT("rasches-licht"), 1.5f, 0.09f, 0.f },
		{ TEXT("erneuerung"), 0.f, 0.05f, 0.f },
		{ TEXT("heilkreis"), 1.5f, 0.12f, 10.f },
		{ TEXT("lichtschild"), 0.f, 0.06f, 6.f },
		{ TEXT("laeuterung"), 0.f, 0.04f, 8.f },
		{ TEXT("lichtflut"), 0.f, 0.f, 120.f },
		{ TEXT("segen-des-steins"), 0.f, 0.08f, 0.f },
	};

	const FHealSpell* FindHeal(FName Id)
	{
		for (const FHealSpell& H : HealSpells)
		{
			if (Id == H.Id) { return &H; }
		}
		return nullptr;
	}

	double HealNow(const UObject* O) { return O->GetWorld()->GetTimeSeconds(); }

	const TCHAR* HealFx = TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Buff.NS_Free_Magic_Buff");
	const TCHAR* ShieldFx = TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle1.NS_Free_Magic_Circle1");
	const TCHAR* BurstFx = TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Area2.NS_Free_Magic_Area2");
}

bool UPortalisCombatSubsystem::IsHealAbility(FName Id)
{
	return FindHeal(Id) != nullptr;
}

TArray<FName> UPortalisCombatSubsystem::GetHealAbilities() const
{
	TArray<FName> Out;
	for (const FHealSpell& H : HealSpells)
	{
		if (Abilities.Contains(H.Id)) { Out.Add(H.Id); }
	}
	return Out;
}

UPortalisUnitComponent* UPortalisCombatSubsystem::HealTarget(UPortalisUnitComponent* Explicit) const
{
	auto Friendly = [](UPortalisUnitComponent* U) { return U && !U->bHostile && U->GetOwner() && !U->bTrainingDummy; };
	if (Friendly(Explicit)) { return Explicit; }
	if (UPortalisUnitComponent* Over = UPortalisHUDSubsystem::GetMouseOverUnit(); Friendly(Over)) { return Over; }
	if (UPortalisUnitComponent* T = Target.Get(); Friendly(T)) { return T; }
	return PlayerUnit.Get();
}

void UPortalisCombatSubsystem::Heal(UPortalisUnitComponent* U, float Amount)
{
	if (!U || !U->IsAlive() || Amount <= 0.f)
	{
		return;
	}
	const bool bCrit = FMath::FRand() < 0.1f;
	float A = Amount * (bCrit ? 1.5f : 1.f);
	if (HealNow(this) < FloodUntil) { A *= 1.25f; }
	U->ApplyDamage(-A, bCrit);   // negativer Schaden = Heilung (grüne Zahl)
}

bool UPortalisCombatSubsystem::CastOn(FName AbilityId, UPortalisUnitComponent* On)
{
	const FPortalisAbility* A = Abilities.Find(AbilityId);
	if (!A)
	{
		return false;
	}
	if (HealNow(this) < GlobalReadyAt)
	{
		return false;
	}
	return UseHealAbility(*A, On);
}

bool UPortalisCombatSubsystem::UseHealAbility(const FPortalisAbility& A, UPortalisUnitComponent* Explicit)
{
	const FHealSpell* Spell = FindHeal(A.Id);
	if (!Spell)
	{
		return false;
	}
	UPortalisUnitComponent* P = PlayerUnit.Get();
	AActor* Me = P ? P->GetOwner() : nullptr;
	if (!Me || bPlayerDead)
	{
		return true;
	}
	if (bCasting)
	{
		Error(LOCTEXT("WirktSchon", "Du wirkst bereits einen Zauber"));
		return true;
	}
	const double T = HealNow(this);
	if (T < ReadyAt.FindRef(A.Id))
	{
		Error(LOCTEXT("NichtBereit", "Die Fähigkeit ist noch nicht bereit"));
		return true;
	}
	const float Cost = Spell->ManaPct * FMath::Max(P->MaxResource, 1.f) * (T < FloodUntil ? 0.75f : 1.f);
	if (P->Resource < Cost)
	{
		Error(LOCTEXT("ZuWenigMana", "Nicht genug Mana"));
		return true;
	}
	UPortalisUnitComponent* Tgt = HealTarget(Explicit);
	if (!Tgt || !Tgt->GetOwner())
	{
		return true;
	}
	if (!Tgt->IsAlive())
	{
		Error(LOCTEXT("ZielTot", "Das Ziel ist tot"));
		return true;
	}
	if (FVector::Dist(Tgt->GetOwner()->GetActorLocation(), Me->GetActorLocation()) > HealRange)
	{
		Error(LOCTEXT("ZuWeit", "Zu weit entfernt"));
		return true;
	}
	GlobalReadyAt = T + 1.0;
	if (Spell->Cast > 0.f)
	{
		// Zauber mit Zauberzeit: Laufen unterbricht (PortalisFireCombat.cpp prüft), am Ende FinishHealCast
		bCasting = true;
		CastId = A.Id;
		CastStart = T;
		CastEnd = T + Spell->Cast;
		CastStartPos = Me->GetActorLocation();
		CastTarget = Tgt;
		return true;
	}
	// Sofortzauber
	P->Resource -= Cost;
	if (Spell->Cooldown > 0.f) { ReadyAt.Add(A.Id, T + Spell->Cooldown); }
	const FVector At = Tgt->GetOwner()->GetActorLocation();
	const float SP = SpellPower();
	if (A.Id == TEXT("erneuerung"))
	{
		Hots.RemoveAll([Tgt](const FHot& H) { return H.Target.Get() == Tgt; });   // erneuert sich, stapelt nicht
		FHot H;
		H.Target = Tgt;
		H.NextTick = T + 3.0;
		H.TicksLeft = 4;
		H.Amount = SP * 1.8f / 4.f;
		Hots.Add(H);
		SpawnFireEffect(HealFx, At, FRotator::ZeroRotator, 0.6f);
		ElementBurst(GroundBelow(At, Tgt->GetOwner()), 0.6f);
	}
	else if (A.Id == TEXT("lichtschild"))
	{
		Tgt->Absorb = SP * 2.5f;
		Tgt->AbsorbUntil = T + 15.0;
		SpawnFireEffect(ShieldFx, At, FRotator::ZeroRotator, 0.8f);
		ElementBurst(GroundBelow(At, Tgt->GetOwner()), 0.8f);
		if (UPortalisHUDSubsystem* Hud = GetWorld()->GetSubsystem<UPortalisHUDSubsystem>())
		{
			Hud->AddFloatingText(Tgt, LOCTEXT("Schild", "Lichtschild").ToString(), FLinearColor(1.f, 0.95f, 0.6f));
		}
	}
	else if (A.Id == TEXT("laeuterung"))
	{
		const bool bAny = Tgt->IsStunned() || Tgt->IsSlowed();
		Tgt->StunnedUntil = 0.0;
		Tgt->SlowedUntil = 0.0;
		SpawnFireEffect(HealFx, At, FRotator::ZeroRotator, 0.5f);
		if (UPortalisHUDSubsystem* Hud = GetWorld()->GetSubsystem<UPortalisHUDSubsystem>())
		{
			Hud->AddFloatingText(Tgt, (bAny ? LOCTEXT("Gelaeutert", "Geläutert") : LOCTEXT("NichtsZuLaeutern", "Nichts zu läutern")).ToString(), FLinearColor(0.7f, 0.95f, 1.f));
		}
	}
	else if (A.Id == TEXT("lichtflut"))
	{
		FloodUntil = T + 15.0;
		SpawnFireEffect(BurstFx, Me->GetActorLocation(), FRotator::ZeroRotator, 0.8f);
		if (UPortalisHUDSubsystem* Hud = GetWorld()->GetSubsystem<UPortalisHUDSubsystem>())
		{
			Hud->AddFloatingText(P, LOCTEXT("Flut", "Lichtflut").ToString(), FLinearColor(1.f, 0.9f, 0.4f));
		}
	}
	else if (A.Id == TEXT("segen-des-steins"))
	{
		// Gruppe (oder man selbst): +8 % Leben für 1 h, stapelt nicht
		TArray<UPortalisUnitComponent*> Who;
		for (const TWeakObjectPtr<UPortalisUnitComponent>& M : UPortalisHUDSubsystem::GetGroup())
		{
			if (M.IsValid()) { Who.AddUnique(M.Get()); }
		}
		Who.AddUnique(P);
		for (UPortalisUnitComponent* U : Who)
		{
			FBlessing* Old = Blessings.FindByPredicate([U](const FBlessing& B) { return B.Unit.Get() == U; });
			if (Old)
			{
				Old->Until = T + 3600.0;
				continue;
			}
			U->MaxHealth *= 1.08f;
			U->Health *= 1.08f;
			Blessings.Add({ U, T + 3600.0 });
			if (U->GetOwner()) { SpawnFireEffect(HealFx, U->GetOwner()->GetActorLocation(), FRotator::ZeroRotator, 0.5f); }
		}
	}
	UE_LOG(LogPortalis, Display, TEXT("Fähigkeit: %s → %s"), *A.Name.ToString(), *Tgt->DisplayName.ToString());
	return true;
}

void UPortalisCombatSubsystem::FinishHealCast()
{
	bCasting = false;
	UPortalisUnitComponent* P = PlayerUnit.Get();
	UPortalisUnitComponent* Tgt = CastTarget.Get();
	const FHealSpell* Spell = FindHeal(CastId);
	const FPortalisAbility* A = Abilities.Find(CastId);
	if (!P || !Spell || !A || !Tgt || !Tgt->IsAlive() || !Tgt->GetOwner())
	{
		return;
	}
	const double T = HealNow(this);
	const float Cost = Spell->ManaPct * FMath::Max(P->MaxResource, 1.f) * (T < FloodUntil ? 0.75f : 1.f);
	if (P->Resource < Cost)
	{
		Error(LOCTEXT("ZuWenigMana", "Nicht genug Mana"));
		return;
	}
	P->Resource -= Cost;
	if (Spell->Cooldown > 0.f) { ReadyAt.Add(A->Id, T + Spell->Cooldown); }
	const float SP = SpellPower();
	const FVector At = Tgt->GetOwner()->GetActorLocation();
	if (CastId != TEXT("heilkreis"))
	{
		ElementBurst(GroundBelow(At, Tgt->GetOwner()), CastId == TEXT("linderndes-licht") ? 1.f : 0.7f);
	}
	if (CastId == TEXT("linderndes-licht"))
	{
		Heal(Tgt, SP * 2.2f);
		SpawnFireEffect(HealFx, At, FRotator::ZeroRotator, 0.7f);
	}
	else if (CastId == TEXT("rasches-licht"))
	{
		Heal(Tgt, SP * 2.0f);
		SpawnFireEffect(HealFx, At, FRotator::ZeroRotator, 0.6f);
	}
	else if (CastId == TEXT("heilkreis"))
	{
		// Heilring: leuchtender grüner Ring am Boden unter dem Ziel, 8 s
		FHealZone Z;
		Z.Center = GroundBelow(At, Tgt->GetOwner());
		Z.Until = T + 8.0;
		Z.NextTick = T + 1.0;
		Z.Amount = SP * 1.5f / 8.f;
		UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
		UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Portalis/Materialien/M_Portalis_Auswahlring.M_Portalis_Auswahlring"));
		if (Plane && Mat)
		{
			FActorSpawnParameters Params;
			Params.ObjectFlags |= RF_Transient;
			AStaticMeshActor* HealRing = GetWorld()->SpawnActor<AStaticMeshActor>(Z.Center + FVector(0, 0, 5.f), FRotator::ZeroRotator, Params);
			UStaticMeshComponent* M = HealRing->GetStaticMeshComponent();
			M->SetMobility(EComponentMobility::Movable);
			M->SetStaticMesh(Plane);
			M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			M->SetCastShadow(false);
			UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Mat, HealRing);
			MID->SetVectorParameterValue(TEXT("Farbe"), FLinearColor(0.35f, 1.f, 0.45f));
			M->SetMaterial(0, MID);
			HealRing->SetActorScale3D(FVector(800.f / 44.f, 800.f / 44.f, 1.f));   // 8 m Radius (Ring bei 44 % der Fläche)
			Z.Visual = HealRing;
		}
		SpawnFireEffect(BurstFx, Z.Center + FVector(0, 0, 20), FRotator::ZeroRotator, 1.2f);
		ElementBurst(Z.Center, 2.f);
		HealZones.Add(Z);
	}
	UE_LOG(LogPortalis, Display, TEXT("Fähigkeit: %s → %s"), *A->Name.ToString(), *Tgt->DisplayName.ToString());
}

void UPortalisCombatSubsystem::UpdateHealing(float DeltaTime)
{
	const double T = HealNow(this);
	for (int32 i = Hots.Num() - 1; i >= 0; --i)
	{
		FHot& H = Hots[i];
		UPortalisUnitComponent* U = H.Target.Get();
		if (!U || !U->IsAlive() || H.TicksLeft <= 0)
		{
			Hots.RemoveAt(i);
			continue;
		}
		if (T >= H.NextTick)
		{
			H.NextTick = T + 3.0;
			--H.TicksLeft;
			Heal(U, H.Amount);
		}
	}
	for (int32 i = HealZones.Num() - 1; i >= 0; --i)
	{
		FHealZone& Z = HealZones[i];
		if (T >= Z.Until)
		{
			if (Z.Visual.IsValid()) { Z.Visual->Destroy(); }
			HealZones.RemoveAt(i);
			continue;
		}
		if (AActor* V = Z.Visual.Get())
		{
			V->SetActorRotation(FRotator(0.f, T * 30.0, 0.f));
		}
		if (T >= Z.NextTick)
		{
			Z.NextTick = T + 1.0;
			TArray<UPortalisUnitComponent*> Who;
			for (const TWeakObjectPtr<UPortalisUnitComponent>& M : UPortalisHUDSubsystem::GetGroup())
			{
				if (M.IsValid()) { Who.AddUnique(M.Get()); }
			}
			if (PlayerUnit.IsValid()) { Who.AddUnique(PlayerUnit.Get()); }
			for (UPortalisUnitComponent* U : Who)
			{
				if (U->GetOwner() && FVector::Dist2D(U->GetOwner()->GetActorLocation(), Z.Center) < 800.f)
				{
					Heal(U, Z.Amount);
				}
			}
		}
	}
	for (int32 i = Blessings.Num() - 1; i >= 0; --i)
	{
		FBlessing& B = Blessings[i];
		UPortalisUnitComponent* U = B.Unit.Get();
		if (!U)
		{
			Blessings.RemoveAt(i);
		}
		else if (T >= B.Until)
		{
			U->MaxHealth /= 1.08f;
			U->Health = FMath::Min(U->Health, U->MaxHealth);
			Blessings.RemoveAt(i);
		}
	}
}

// ---------------------------------------------------------------------------------------------
// Klickzauber
// ---------------------------------------------------------------------------------------------

const TArray<FString>& UPortalisCombatSubsystem::ClickCombos()
{
	static const TArray<FString> Combos = {
		TEXT("Links"), TEXT("Rechts"), TEXT("Mitte"), TEXT("Umschalt+Links"), TEXT("Umschalt+Rechts"), TEXT("Strg+Links"), TEXT("Strg+Rechts") };
	return Combos;
}

FText UPortalisCombatSubsystem::ClickComboName(const FString& Combo)
{
	if (Combo == TEXT("Links")) { return LOCTEXT("KLinks", "Linksklick"); }
	if (Combo == TEXT("Rechts")) { return LOCTEXT("KRechts", "Rechtsklick"); }
	if (Combo == TEXT("Mitte")) { return LOCTEXT("KMitte", "Mittlere Maustaste"); }
	if (Combo == TEXT("Umschalt+Links")) { return LOCTEXT("KUL", "Umschalt + Linksklick"); }
	if (Combo == TEXT("Umschalt+Rechts")) { return LOCTEXT("KUR", "Umschalt + Rechtsklick"); }
	if (Combo == TEXT("Strg+Links")) { return LOCTEXT("KSL", "Strg + Linksklick"); }
	if (Combo == TEXT("Strg+Rechts")) { return LOCTEXT("KSR", "Strg + Rechtsklick"); }
	return FText::FromString(Combo);
}

FString UPortalisCombatSubsystem::ComboOf(const FKey& Button, bool bShift, bool bCtrl)
{
	const FString B = Button == EKeys::RightMouseButton ? TEXT("Rechts") : (Button == EKeys::MiddleMouseButton ? TEXT("Mitte") : TEXT("Links"));
	if (B == TEXT("Mitte")) { return B; }
	return bCtrl ? TEXT("Strg+") + B : (bShift ? TEXT("Umschalt+") + B : B);
}

void UPortalisCombatSubsystem::LoadClickBindings()
{
	bClickBindingsLoaded = true;
	ClickBindings.Reset();
	FString Saved;
	const FString Key = TEXT("Klickzauber_") + PortalisCharacters::Active().ClassId.ToString();
	if (GConfig->GetString(*PortalisCharacters::Section(), *Key, Saved, GGameUserSettingsIni))
	{
		TArray<FString> Parts;
		Saved.ParseIntoArray(Parts, TEXT(";"));
		for (const FString& Part : Parts)
		{
			FString Combo, Id;
			if (Part.Split(TEXT("="), &Combo, &Id)) { ClickBindings.Add(Combo, Id.IsEmpty() ? NAME_None : FName(*Id)); }
		}
		return;
	}
	// Vorgabe für Heiler (wie in anderen Spielen üblich): Linksklick wählt aus, die Heilungen liegen auf den anderen Tasten
	ClickBindings.Add(TEXT("Links"), TEXT("ziel"));
	if (PortalisCharacters::Active().ClassId == TEXT("heiler"))
	{
		ClickBindings.Add(TEXT("Rechts"), TEXT("linderndes-licht"));
		ClickBindings.Add(TEXT("Umschalt+Links"), TEXT("rasches-licht"));
		ClickBindings.Add(TEXT("Strg+Links"), TEXT("erneuerung"));
		ClickBindings.Add(TEXT("Mitte"), TEXT("lichtschild"));
		ClickBindings.Add(TEXT("Umschalt+Rechts"), TEXT("laeuterung"));
		ClickBindings.Add(TEXT("Strg+Rechts"), TEXT("heilkreis"));
	}
}

void UPortalisCombatSubsystem::SaveClickBindings()
{
	TArray<FString> Parts;
	for (const FString& Combo : ClickCombos())
	{
		const FName* Id = ClickBindings.Find(Combo);
		Parts.Add(Combo + TEXT("=") + (Id && !Id->IsNone() ? Id->ToString() : FString()));
	}
	const FString Key = TEXT("Klickzauber_") + PortalisCharacters::Active().ClassId.ToString();
	GConfig->SetString(*PortalisCharacters::Section(), *Key, *FString::Join(Parts, TEXT(";")), GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

FName UPortalisCombatSubsystem::GetClickBinding(const FString& Combo) const
{
	if (!bClickBindingsLoaded)
	{
		const_cast<UPortalisCombatSubsystem*>(this)->LoadClickBindings();
	}
	const FName* Id = ClickBindings.Find(Combo);
	return Id ? *Id : NAME_None;
}

void UPortalisCombatSubsystem::SetClickBinding(const FString& Combo, FName Ability)
{
	if (!bClickBindingsLoaded)
	{
		LoadClickBindings();
	}
	ClickBindings.Add(Combo, Ability);
	SaveClickBindings();
}

void UPortalisCombatSubsystem::HandleUnitClick(UPortalisUnitComponent* Unit, const FKey& Button, bool bShift, bool bCtrl)
{
	if (!Unit)
	{
		return;
	}
	const FName Bound = GetClickBinding(ComboOf(Button, bShift, bCtrl));
	if (Bound.IsNone() || Bound == TEXT("ziel") || !Abilities.Contains(Bound))
	{
		if (Button == EKeys::LeftMouseButton || Bound == TEXT("ziel")) { SetTarget(Unit); }
		return;
	}
	if (!CastOn(Bound, Unit) && HealNow(this) < GlobalReadyAt)
	{
		Error(LOCTEXT("NochNichtBereit", "Noch nicht bereit"));
	}
}

#undef LOCTEXT_NAMESPACE
