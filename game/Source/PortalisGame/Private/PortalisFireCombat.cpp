// Glutrufer (Feuer-Fernkampf, Ezhari): Priester „Zorn des Lichts“ in Feuer-Fassung (docs/design/KLASSEN.md).
//   1 Lichtschlag        1,5 s Zauber, 30 m, 100 % Zaubermacht, +1 Funke
//   2 Glutwort           sofort, brennt 18 s (6 × 25 %), im Laufen wirkbar, je Tick 10 % auf +1 Funke
//   3 Lichtlanze         2,5 s Zauber, 8 s Abklingzeit, 250 %, +2 Funken
//   4 Strahl des Urteils sofort, kostet 3 Funken, 320 %
// Zauber werden durch Laufen unterbrochen (wie WoW). Mana füllt sich langsam auf.
#include "PortalisCombat.h"
#include "PortalisLog.h"
#include "PortalisUnit.h"

#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "GameFramework/Pawn.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

#define LOCTEXT_NAMESPACE "PortalisFireCombat"

namespace
{
	constexpr float CastRange = 3000.f;   // 30 m
	constexpr float BoltSpeed = 2600.f;   // cm/s
	const TCHAR* BoltFx = TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Projectile1.NS_Free_Magic_Projectile1");
	const TCHAR* HitFx = TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1.NS_Free_Magic_Hit1");
	const TCHAR* BigHitFx = TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit2.NS_Free_Magic_Hit2");
	const TCHAR* BeamFx = TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Attack_Line.NS_Free_Magic_Attack_Line");
	const TCHAR* CastFx = TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle2.NS_Free_Magic_Circle2");
	const TCHAR* PushMontage = TEXT("/Game/Characters/UEFN_Mannequin/Animations/Interactions/Shoves/AM_M_relaxed_ragdoll_shove_stand_F_A.AM_M_relaxed_ragdoll_shove_stand_F_A");

	double FireNow(const UObject* O) { return O->GetWorld()->GetTimeSeconds(); }

	FAutoConsoleCommandWithWorldAndArgs CmdSparks(TEXT("portalis.Funken"), TEXT("Test: Funken der Glutruferin setzen (0-5)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UPortalisCombatSubsystem* S = World ? World->GetSubsystem<UPortalisCombatSubsystem>() : nullptr)
			{
				S->SetSparksForTest(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 3);
			}
		}));

	float CastTimeOf(FName Id)
	{
		if (Id == TEXT("lichtschlag")) { return 1.5f; }
		if (Id == TEXT("lichtlanze")) { return 2.5f; }
		return 0.f;
	}
}

float UPortalisCombatSubsystem::SpellPower() const
{
	return 14.f + 4.f * PlayerLevel;   // Zaubermacht ohne Ausrüstung
}

void UPortalisCombatSubsystem::SetSparks(int32 Value)
{
	Sparks = FMath::Clamp(Value, 0, 5);
}

UNiagaraComponent* UPortalisCombatSubsystem::SpawnFireEffect(const TCHAR* Path, const FVector& Location, const FRotator& Rotation, float Scale)
{
	UNiagaraSystem* System = LoadObject<UNiagaraSystem>(nullptr, Path);
	if (!System)
	{
		return nullptr;
	}
	UNiagaraComponent* C = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), System, Location, Rotation, FVector(Scale), true, false);
	if (!C)
	{
		return nullptr;
	}
	// Feuerfarben: Flammen orange-gelb, Rauch dunkel, Blitze hell
	TArray<FNiagaraVariable> Params;
	System->GetExposedParameters().GetUserParameters(Params);
	for (const FNiagaraVariable& V : Params)
	{
		FString N = V.GetName().ToString();
		N.RemoveFromStart(TEXT("User."));
		if (!N.StartsWith(TEXT("Color")))
		{
			continue;
		}
		// Farbe des Elements des Charakters (Thomas, 01.12.: „Feuer bei Feuermenschen, bei Wasser Wassereffekte, bei Natur Natureffekte“)
		const FLinearColor Base = ElementColor();
		FLinearColor Col = Base;
		if (N.Contains(TEXT("Smoke"))) { Col = FLinearColor(Base.R * 0.05f, Base.G * 0.05f, Base.B * 0.05f, 0.7f); }
		else if (N.Contains(TEXT("Flash"))) { Col = Base * 1.5f + FLinearColor(0.6f, 0.6f, 0.6f, 0.f); }
		else if (N.Contains(TEXT("Mesh")) || N.Contains(TEXT("Circle")) || N.Contains(TEXT("Wave"))) { Col = Base * 0.6f; }
		if (V.GetType() == FNiagaraTypeDefinition::GetColorDef()) { C->SetVariableLinearColor(FName(*N), Col); }
		else if (V.GetType() == FNiagaraTypeDefinition::GetVec3Def()) { C->SetVariableVec3(FName(*N), FVector(Col.R, Col.G, Col.B)); }
		else if (V.GetType() == FNiagaraTypeDefinition::GetVec4Def()) { C->SetVariableVec4(FName(*N), FVector4(Col.R, Col.G, Col.B, Col.A)); }
	}
	C->Activate(true);
	return C;
}

bool UPortalisCombatSubsystem::UseFireAbility(const FPortalisAbility& A)
{
	const bool bMine = A.Id == TEXT("lichtschlag") || A.Id == TEXT("splitterwort") || A.Id == TEXT("lichtlanze") || A.Id == TEXT("strahl-des-urteils");
	if (!bMine)
	{
		return false;
	}
	UPortalisUnitComponent* P = PlayerUnit.Get();
	AActor* Me = P ? P->GetOwner() : nullptr;
	if (!Me)
	{
		return true;
	}
	if (!bCaster)
	{
		Error(LOCTEXT("NurGlutrufer", "Das kann nur eine Glutruferin"));
		return true;
	}
	if (!CheckTarget(0.f, CastRange))
	{
		return true;
	}
	if (A.Id == TEXT("strahl-des-urteils"))
	{
		if (Sparks < 3)
		{
			Error(LOCTEXT("ZuWenigFunken", "Nicht genug Funken (3 nötig)"));
			return true;
		}
	}
	else if (P->Resource < A.Cost)
	{
		Error(LOCTEXT("ZuWenigMana", "Nicht genug Mana"));
		return true;
	}
	FaceTarget();
	const double T = FireNow(this);
	GlobalReadyAt = T + 1.0;
	const float Cast = CastTimeOf(A.Id);
	if (Cast > 0.f && bFocusReady)
	{
		// Fokus (P2-42): dieser Zauber wirkt sofort und mit +30 %
		bFocusReady = false;
		FocusBoost = 1.3f;
		CastId = A.Id;
		CastTarget = Target;
		FinishCast();
		FocusBoost = 1.f;
		return true;
	}
	if (Cast > 0.f)
	{
		bCasting = true;
		CastId = A.Id;
		CastStart = T;
		CastEnd = T + Cast;
		CastStartPos = Me->GetActorLocation();
		CastTarget = Target;
		SpawnFireEffect(CastFx, GroundBelow(Me->GetActorLocation(), Me) + FVector(0, 0, 4), FRotator::ZeroRotator, 0.6f);
		return true;
	}

	UPortalisUnitComponent* Tgt = Target.Get();
	const FVector Hand = Me->GetActorLocation() + Me->GetActorForwardVector() * 50.f + FVector(0, 0, 40.f);
	if (A.Id == TEXT("splitterwort"))
	{
		// Glutwort: das Ziel brennt 18 s lang
		P->Resource -= A.Cost;
		Dots.RemoveAll([Tgt](const FDot& D) { return D.Target.Get() == Tgt; });
		FDot D;
		D.Target = Tgt;
		D.NextTick = T + 3.0;
		D.TicksLeft = 6;
		D.Damage = SpellPower() * 0.25f;
		Dots.Add(D);
		SpawnFireEffect(HitFx, Tgt->GetOwner()->GetActorLocation() + FVector(0, 0, 40), FRotator::ZeroRotator, 0.45f);
		Tgt->ApplyDamage(0.f);   // zählt als Angriff (Monster wird aufmerksam)
	}
	else if (A.Id == TEXT("strahl-des-urteils"))
	{
		// Entladung: Feuerstrahl, sofort, auch im Laufen
		SetSparks(Sparks - 3);
		PlayMontage(Me, PushMontage, 1.6f);
		const FVector To = Tgt->GetOwner()->GetActorLocation();
		SpawnFireEffect(BeamFx, Hand, (To - Hand).Rotation(), 0.9f);
		SpawnFireEffect(BigHitFx, To + FVector(0, 0, 30), FRotator::ZeroRotator, 0.8f);
		const bool bCrit = FMath::FRand() < 0.1f;
		Tgt->ApplyDamage(SpellPower() * 3.2f * OutgoingDamageMult() * (bCrit ? 2.f : 1.f), bCrit);
	}
	ReadyAt.Add(A.Id, T + A.Cooldown);
	UE_LOG(LogPortalis, Display, TEXT("Fähigkeit: %s"), *A.Name.ToString());
	return true;
}

void UPortalisCombatSubsystem::FinishCast()
{
	if (IsHealAbility(CastId))
	{
		FinishHealCast();   // PortalisHealing.cpp
		return;
	}
	bCasting = false;
	UPortalisUnitComponent* P = PlayerUnit.Get();
	UPortalisUnitComponent* Tgt = CastTarget.Get();
	const FPortalisAbility* A = Abilities.Find(CastId);
	if (!P || !A || !Tgt || !Tgt->IsAlive() || !Tgt->GetOwner())
	{
		return;
	}
	if (P->Resource < A->Cost)
	{
		Error(LOCTEXT("ZuWenigMana", "Nicht genug Mana"));
		return;
	}
	P->Resource -= A->Cost;
	ReadyAt.Add(A->Id, FireNow(this) + A->Cooldown);
	AActor* Me = P->GetOwner();
	PlayMontage(Me, PushMontage, 1.6f);
	const bool bLance = CastId == TEXT("lichtlanze");
	LaunchFireBolt(Tgt, SpellPower() * (bLance ? 2.5f : 1.f) * FocusBoost * OutgoingDamageMult(), bLance ? 0.9f : 0.5f);
	const int32 Gain = (bLance ? 2 : 1) * (FireNow(this) < SternenzornUntil ? 2 : 1);   // Sternenzorn: doppelte Funken
	SetSparks(Sparks + Gain);
	UE_LOG(LogPortalis, Display, TEXT("Fähigkeit: %s"), *A->Name.ToString());
}

void UPortalisCombatSubsystem::LaunchFireBolt(UPortalisUnitComponent* T, float Damage, float Scale)
{
	AActor* Me = PlayerUnit.IsValid() ? PlayerUnit->GetOwner() : nullptr;
	if (!Me || !T || !T->GetOwner())
	{
		return;
	}
	FBolt B;
	B.Target = T;
	B.Pos = Me->GetActorLocation() + Me->GetActorForwardVector() * 60.f + FVector(0, 0, 45.f);
	B.Damage = Damage;
	B.bCrit = FMath::FRand() < 0.1f;
	B.Scale = Scale;
	B.Fx = SpawnFireEffect(BoltFx, B.Pos, (T->GetOwner()->GetActorLocation() - B.Pos).Rotation(), Scale);
	Bolts.Add(B);
}

void UPortalisCombatSubsystem::UpdateFireCombat(float DeltaTime)
{
	const double T = FireNow(this);
	UPortalisUnitComponent* P = PlayerUnit.Get();

	// Zauber: Laufen oder totes Ziel unterbricht
	if (bCasting)
	{
		AActor* Me = P ? P->GetOwner() : nullptr;
		UPortalisUnitComponent* Tgt = CastTarget.Get();
		if (!Me || !Tgt || !Tgt->IsAlive() || bPlayerDead)
		{
			bCasting = false;
		}
		else if (FVector::Dist2D(Me->GetActorLocation(), CastStartPos) > 40.f)
		{
			bCasting = false;
			Error(LOCTEXT("Unterbrochen", "Unterbrochen – zum Zaubern stehen bleiben"));
		}
		else if (T >= CastEnd)
		{
			FinishCast();
		}
		else if (Tgt->bHostile && Tgt->GetOwner() != Me)
		{
			// beim Zaubern zum Gegner schauen, auch wenn er sich bewegt (Thomas 04.12.: „nicht schräg angreifen“)
			const float Want = (Tgt->GetOwner()->GetActorLocation() - Me->GetActorLocation()).Rotation().Yaw;
			if (FMath::Abs(FRotator::NormalizeAxis(Want - Me->GetActorRotation().Yaw)) > 15.f)
			{
				const TWeakObjectPtr<UPortalisUnitComponent> Keep = Target;
				Target = Tgt;
				FaceTarget();
				Target = Keep;
			}
		}
	}

	// Feuergeschosse fliegen zum Ziel
	for (int32 i = Bolts.Num() - 1; i >= 0; --i)
	{
		FBolt& B = Bolts[i];
		UPortalisUnitComponent* Tgt = B.Target.Get();
		if (!Tgt || !Tgt->GetOwner())
		{
			if (B.Fx.IsValid()) { B.Fx->DestroyComponent(); }
			Bolts.RemoveAt(i);
			continue;
		}
		const FVector Goal = Tgt->GetOwner()->GetActorLocation() + FVector(0, 0, 20);
		const FVector Dir = Goal - B.Pos;
		const float Step = BoltSpeed * DeltaTime;
		if (Dir.Size() <= Step + 30.f)
		{
			if (Tgt->IsAlive())
			{
				Tgt->ApplyDamage(B.Damage * (B.bCrit ? 2.f : 1.f), B.bCrit);
			}
			SpawnFireEffect(B.Scale > 0.7f ? BigHitFx : HitFx, Goal, FRotator::ZeroRotator, B.Scale);
			if (B.Fx.IsValid()) { B.Fx->DestroyComponent(); }
			Bolts.RemoveAt(i);
			continue;
		}
		B.Pos += Dir.GetSafeNormal() * Step;
		if (B.Fx.IsValid())
		{
			B.Fx->SetWorldLocationAndRotation(B.Pos, Dir.Rotation());
		}
	}

	// Glutwort brennt
	for (int32 i = Dots.Num() - 1; i >= 0; --i)
	{
		FDot& D = Dots[i];
		UPortalisUnitComponent* Tgt = D.Target.Get();
		if (!Tgt || !Tgt->IsAlive() || D.TicksLeft <= 0)
		{
			Dots.RemoveAt(i);
			continue;
		}
		if (T >= D.NextTick)
		{
			D.NextTick = T + 3.0;
			--D.TicksLeft;
			const bool bCrit = FMath::FRand() < 0.1f;
			Tgt->ApplyDamage(D.Damage * (bCrit ? 2.f : 1.f), bCrit);
			if (Tgt->GetOwner())
			{
				SpawnFireEffect(HitFx, Tgt->GetOwner()->GetActorLocation() + FVector(0, 0, 30), FRotator::ZeroRotator, 0.3f);
			}
			if (FMath::FRand() < 0.1f)
			{
				SetSparks(Sparks + (T < SternenzornUntil ? 2 : 1));
			}
		}
	}

	// Funken in der Ressourcen-Anzeige
	if (bCaster && P)
	{
		P->ResourceName = FText::Format(LOCTEXT("ManaFunken", "Mana  ·  Funken {0}/3"), FText::AsNumber(FMath::Min(Sparks, 3)));
	}
}

float UPortalisCombatSubsystem::GetCastProgress() const
{
	if (!bCasting)
	{
		return -1.f;
	}
	return FMath::Clamp(float((GetWorld()->GetTimeSeconds() - CastStart) / FMath::Max(0.01, CastEnd - CastStart)), 0.f, 1.f);
}

FText UPortalisCombatSubsystem::GetCastName() const
{
	const FPortalisAbility* A = Abilities.Find(CastId);
	return A ? A->Name : FText::GetEmpty();
}

#undef LOCTEXT_NAMESPACE
