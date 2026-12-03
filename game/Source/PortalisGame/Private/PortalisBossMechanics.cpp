// Bossmechaniken der Zollfeste – siehe PortalisBossMechanics.h
#include "PortalisBossMechanics.h"
#include "PortalisCharacters.h"
#include "PortalisCombat.h"
#include "PortalisHUD.h"
#include "PortalisLog.h"
#include "PortalisMonster.h"
#include "PortalisUnit.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

#define LOCTEXT_NAMESPACE "PortalisBossMechanics"

namespace
{
	const FName Marga(TEXT("marga-russfinger"));
	const FName Mother(TEXT("rissbrutmutter"));
	const FName Warden(TEXT("der-zollwaechter"));

	UNiagaraSystem* Boom()
	{
		static TWeakObjectPtr<UNiagaraSystem> S;
		if (!S.IsValid())
		{
			S = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit2.NS_Free_Magic_Hit2"));
		}
		return S.Get();
	}
}

bool UPortalisBossMechanicsSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && !PortalisCharacters::IsMenuWorld(World) && Super::ShouldCreateSubsystem(Outer);
}

void UPortalisBossMechanicsSubsystem::Say(APortalisMonster* Boss, const FText& Text)
{
	if (UPortalisHUDSubsystem* Hud = GetWorld()->GetSubsystem<UPortalisHUDSubsystem>())
	{
		Hud->AddFloatingText(Boss->Unit, Text.ToString(), FLinearColor(1.f, 0.45f, 0.25f));
	}
	UE_LOG(LogPortalis, Display, TEXT("[Boss] %s: %s"), *Boss->Unit->DisplayName.ToString(), *Text.ToString());
}

void UPortalisBossMechanicsSubsystem::Circle(const FVector& Center, float RadiusCm, float Delay, float Share, const FText& Name, FName Adds, int32 AddsCount)
{
	FWarn W;
	W.Center = Center;
	W.Size = FVector(RadiusCm, RadiusCm, 0.f);
	W.FireAt = GetWorld()->GetTimeSeconds() + Delay;
	W.DamageShare = Share;
	W.Name = Name;
	W.AddsType = Adds;
	W.AddsCount = AddsCount;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AStaticMeshActor* A = GetWorld()->SpawnActor<AStaticMeshActor>(Center + FVector(0, 0, 4.f), FRotator::ZeroRotator, P))
	{
		UStaticMeshComponent* C = A->GetStaticMeshComponent();
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
		C->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Portalis/Materialien/MI_Portalis_Warnkreis.MI_Portalis_Warnkreis")));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		A->SetActorScale3D(FVector(RadiusCm / 50.f, RadiusCm / 50.f, 0.03f));
		W.Visual = A;
	}
	Warns.Add(W);
}

void UPortalisBossMechanicsSubsystem::Rect(const FVector& Start, float Yaw, float LengthCm, float WidthCm, float Delay, float Share, const FText& Name)
{
	FWarn W;
	W.bRect = true;
	W.Center = Start + FRotator(0.f, Yaw, 0.f).Vector() * LengthCm * 0.5f;
	W.Size = FVector(LengthCm, WidthCm, 0.f);
	W.Yaw = Yaw;
	W.FireAt = GetWorld()->GetTimeSeconds() + Delay;
	W.DamageShare = Share;
	W.Name = Name;
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AStaticMeshActor* A = GetWorld()->SpawnActor<AStaticMeshActor>(W.Center + FVector(0, 0, 4.f), FRotator(0.f, Yaw, 0.f), P))
	{
		UStaticMeshComponent* C = A->GetStaticMeshComponent();
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		C->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Portalis/Materialien/MI_Portalis_Warnkreis.MI_Portalis_Warnkreis")));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		A->SetActorScale3D(FVector(LengthCm / 100.f, WidthCm / 100.f, 0.03f));
		W.Visual = A;
	}
	Warns.Add(W);
}

void UPortalisBossMechanicsSubsystem::SpawnAdds(FName Type, const FVector& Where, int32 Count)
{
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector L = Where + FVector(FMath::FRandRange(-250.f, 250.f), FMath::FRandRange(-250.f, 250.f), 60.f);
		const FTransform Xf(FRotator(0.f, FMath::FRand() * 360.f, 0.f), L);
		FActorSpawnParameters P;
		P.bDeferConstruction = true;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		if (APortalisMonster* M = GetWorld()->SpawnActor<APortalisMonster>(APortalisMonster::StaticClass(), Xf, P))
		{
			M->Setup(Type, L, 1500.f);
			M->FinishSpawning(Xf);
		}
	}
}

void UPortalisBossMechanicsSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* W = GetWorld();
	const double T = W->GetTimeSeconds();
	UPortalisCombatSubsystem* Combat = W->GetSubsystem<UPortalisCombatSubsystem>();
	UPortalisUnitComponent* Player = Combat ? Combat->GetPlayerUnit() : nullptr;
	AActor* PA = Player ? Player->GetOwner() : nullptr;

	// Test (-PortalisBossTest=<boss-id>): nach 8 s zum Boss, angreifen (zählt als Kampf), nach 26 s Bild, dann beenden
	{
		FString TestBoss;
		static int32 Step = 0;
		static double StepAt = 8.0;
		if (FParse::Value(FCommandLine::Get(), TEXT("PortalisBossTest="), TestBoss) && Combat && PA && T >= StepAt)
		{
			for (const FBoss& B : Bosses)
			{
				APortalisMonster* M = B.Monster.Get();
				if (!M || M->GetType()->Id != FName(*TestBoss))
				{
					continue;
				}
				if (Step == 0)
				{
					const FVector L = M->GetActorLocation();
					Combat->TeleportToMeters(L.X / 100.f - 6.f, L.Y / 100.f);
					StepAt = T + 2.0;
					++Step;
				}
				else if (Step == 1)
				{
					M->Unit->ApplyDamage(1.f);   // Boss wird aufmerksam, Kampf beginnt
					Player->MaxHealth = Player->Health = 100000.f;   // im Test nicht sterben
					StepAt = T + 24.0;
					++Step;
				}
				else if (Step == 2)
				{
					M->Unit->ApplyDamage(M->Unit->MaxHealth * 0.65f);   // auf 35 %: Schwellen-Mechaniken auslösen
					StepAt = T + 4.0;
					++Step;
				}
				else if (Step == 3)
				{
					FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Rundgang/Screenshots") / FString::Printf(TEXT("bosstest_%s.png"), *TestBoss), false, false);
					StepAt = T + 2.0;
					++Step;
				}
				else if (Step == 4)
				{
					GEngine->Exec(W, TEXT("quit"));
					++Step;
				}
				break;
			}
		}
	}
	// Bosse der Karte finden (selten nötig: sie erscheinen einmal beim Start)
	if (T >= NextScan)
	{
		NextScan = T + 2.0;
		for (TActorIterator<APortalisMonster> It(W); It; ++It)
		{
			const FPortalisMonsterType* Ty = It->GetType();
			if (Ty && (Ty->Id == Marga || Ty->Id == Mother || Ty->Id == Warden)
				&& !Bosses.ContainsByPredicate([&](const FBoss& B) { return B.Monster.Get() == *It; }))
			{
				FBoss B;
				B.Monster = *It;
				Bosses.Add(B);
				UE_LOG(LogPortalis, Display, TEXT("[Boss] %s gefunden"), *Ty->Id.ToString());
			}
		}
	}

	// Warnflächen: einschlagen lassen
	for (int32 i = Warns.Num() - 1; i >= 0; --i)
	{
		FWarn& Wn = Warns[i];
		if (T < Wn.FireAt)
		{
			continue;
		}
		if (Player && PA && Player->IsAlive())
		{
			const FVector D = PA->GetActorLocation() - Wn.Center;
			bool bHit = false;
			if (Wn.bRect)
			{
				const FVector L = FRotator(0.f, -Wn.Yaw, 0.f).RotateVector(FVector(D.X, D.Y, 0.f));
				bHit = FMath::Abs(L.X) <= Wn.Size.X * 0.5f && FMath::Abs(L.Y) <= Wn.Size.Y * 0.5f;
			}
			else
			{
				bHit = FVector::Dist2D(PA->GetActorLocation(), Wn.Center) <= Wn.Size.X;
			}
			bHit &= FMath::Abs(D.Z) < 400.f;
			if (bHit)
			{
				Player->ApplyDamage(Player->MaxHealth * Wn.DamageShare, false);
				UE_LOG(LogPortalis, Display, TEXT("[Boss] %s trifft den Spieler"), *Wn.Name.ToString());
			}
		}
		if (UNiagaraSystem* S = Boom())
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(W, S, Wn.Center + FVector(0, 0, 30.f), FRotator::ZeroRotator, FVector(Wn.bRect ? 1.2f : Wn.Size.X / 250.f), true, true);
		}
		if (!Wn.AddsType.IsNone())
		{
			SpawnAdds(Wn.AddsType, Wn.Center, Wn.AddsCount);
		}
		if (Wn.Visual.IsValid())
		{
			Wn.Visual->Destroy();
		}
		Warns.RemoveAt(i);
	}

	// Bosse: Mechaniken, solange sie kämpfen
	for (FBoss& B : Bosses)
	{
		APortalisMonster* M = B.Monster.Get();
		if (!M || !M->Unit || !PA)
		{
			continue;
		}
		const bool bFight = M->Unit->IsAlive() && M->Unit->IsInCombat() && FVector::Dist(M->GetActorLocation(), PA->GetActorLocation()) < 4000.f;
		if (!bFight)
		{
			if (!M->Unit->IsAlive() || M->Unit->Health >= M->Unit->MaxHealth)
			{
				B.bAdds70 = B.bAdds40 = false;   // zurückgesetzt (Spieler gestorben / Boss neu)
			}
			B.bWasFighting = false;
			continue;
		}
		if (!B.bWasFighting)
		{
			B.bWasFighting = true;
			B.NextA = T + 4.0;
			B.NextB = T + 7.0;
		}
		const FName Id = M->GetType()->Id;
		const float Hp = M->Unit->Health / FMath::Max(1.f, M->Unit->MaxHealth);
		const FVector Pp = PA->GetActorLocation() - FVector(0, 0, 90.f);
		const FVector Bp = M->GetActorLocation();
		const FVector Ground(Bp.X, Bp.Y, Pp.Z);
		if (Id == Marga)
		{
			if (T >= B.NextA)
			{
				B.NextA = T + 9.0;
				Say(M, LOCTEXT("Staubfaesser", "Staubfässer!"));
				Circle(Pp, 300.f, 2.2f, 0.2f, LOCTEXT("Staubfass", "Staubfass"));
				for (int32 k = 0; k < 2; ++k)
				{
					Circle(Pp + FVector(FMath::FRandRange(-600.f, 600.f), FMath::FRandRange(-600.f, 600.f), 0.f), 300.f, 2.4f, 0.2f, LOCTEXT("Staubfass", "Staubfass"));
				}
			}
			if ((Hp <= 0.7f && !B.bAdds70) || (Hp <= 0.4f && !B.bAdds40))
			{
				(Hp <= 0.4f ? B.bAdds40 : B.bAdds70) = true;
				if (Hp <= 0.4f) { B.bAdds70 = true; }
				Say(M, LOCTEXT("Pfiff", "Pfiff nach Verstärkung!"));
				SpawnAdds(TEXT("schmuggler"), Ground - FRotator(0.f, M->GetActorRotation().Yaw, 0.f).Vector() * 800.f, 2);
			}
		}
		else if (Id == Mother)
		{
			if (T >= B.NextA)
			{
				B.NextA = T + 8.0;
				Say(M, LOCTEXT("Brutsack", "Ein Brutsack platzt!"));
				const float A = FMath::FRandRange(0.f, 2.f * PI);
				const FVector Sack = Ground + FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * FMath::FRandRange(700.f, 1100.f);
				Circle(Sack, 350.f, 2.5f, 0.15f, LOCTEXT("Brutsack2", "Brutsack"), TEXT("rissbrut"), 2);
			}
			if (T >= B.NextB)
			{
				B.NextB = T + 11.0;
				Say(M, LOCTEXT("Saeure", "Säurestrahl!"));
				const float Yaw = (Pp - Bp).GetSafeNormal2D().Rotation().Yaw;
				Rect(Ground, Yaw, 1100.f, 400.f, 1.8f, 0.3f, LOCTEXT("Saeurestrahl", "Säurestrahl"));
			}
		}
		else if (Id == Warden)
		{
			if (T >= B.NextA)
			{
				B.NextA = T + 7.0;
				Say(M, LOCTEXT("Zollplatten", "Die Zollplatten leuchten auf!"));
				// Platten im 4-m-Raster der Halle (Mitte 0, 150 m): die unter dem Spieler und vier daneben
				const float Cx = FMath::RoundToFloat(Pp.X / 400.f) * 400.f;
				const float Cy = 15000.f + FMath::RoundToFloat((Pp.Y - 15000.f) / 400.f) * 400.f;
				const FIntPoint Cells[] = { {0, 0}, {1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, -1} };
				for (int32 k = 0; k < 5; ++k)
				{
					const FIntPoint C = Cells[k == 0 ? 0 : FMath::RandRange(1, 6)];
					Rect(FVector(Cx + C.X * 400.f - 185.f, Cy + C.Y * 400.f, Pp.Z), 0.f, 370.f, 370.f, 1.8f, 0.22f, LOCTEXT("Zollplatte", "Zollplatte"));
				}
			}
			if (T >= B.NextB && FVector::Dist2D(Bp, Pp) < 500.f)
			{
				B.NextB = T + 12.0;
				Say(M, LOCTEXT("Steinfaust", "Steinfaust! (Abwehr benutzen)"));
				Player->ApplyMeleeDamage(Player->MaxHealth * 0.35f, M->Unit);
			}
		}
	}
	// Warnflächen von toten Bossen weiterlaufen lassen ist in Ordnung; aufgeräumt wird beim Einschlag
}

#undef LOCTEXT_NAMESPACE
