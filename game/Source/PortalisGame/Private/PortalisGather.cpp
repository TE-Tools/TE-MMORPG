#include "PortalisGather.h"
#include "PortalisCombat.h"
#include "PortalisHUD.h"
#include "PortalisInventory.h"
#include "PortalisLog.h"
#include "PortalisQuests.h"
#include "PortalisUnit.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInterface.h"

#define LOCTEXT_NAMESPACE "PortalisGather"

namespace
{
	struct FGatherSpot
	{
		const TCHAR* Map;
		const TCHAR* Item;
		FVector2D CenterM;
		float RadiusM;
		int32 Count;
		int32 Look;   // 0 Holzstapel, 1 Pilz
	};

	// Bauplan-Meter wie in PortalisZoneSpawns.cpp (Mitte = Hauptort)
	const FGatherSpot Spots[] = {
		{ TEXT("Frostkamm"), TEXT("kiefernholz"), FVector2D(-430.f, -430.f), 55.f, 12, 0 },     // Frostwald: „Holz für die Esse“, „Warm ist relativ“
		{ TEXT("Frostkamm"), TEXT("kiefernholz"), FVector2D(-250.f, -300.f), 35.f, 6, 0 },      // Waldrand vor der Stadt
		{ TEXT("Gruenschleier"), TEXT("moospilz"), FVector2D(140.f, -190.f), 50.f, 12, 1 },     // Kronenwald: „Pilze für Kerron“
		{ TEXT("Gruenschleier"), TEXT("moospilz"), FVector2D(-160.f, 210.f), 40.f, 8, 1 },
	};
}

void UPortalisGatherSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	Nodes.Reset();
	if (!InWorld.IsGameWorld())
	{
		return;
	}
	const FString Map = InWorld.GetMapName();
	UStaticMesh* Wood = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ElderboomVillage/Meshes/SM_Chopped_Wood_Pile_rlCaz_lod3_Var1.SM_Chopped_Wood_Pile_rlCaz_lod3_Var1"));
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* Cap = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Portalis/Materialien/M_Portalis_Pilzhut.M_Portalis_Pilzhut"));
	UMaterialInterface* Stem = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Portalis/Materialien/M_Portalis_Pilzstiel.M_Portalis_Pilzstiel"));
	FRandomStream Rng(77);

	auto Ground = [&InWorld](const FVector2D& Cm, FVector& Out)
	{
		FHitResult Hit;
		static UClass* Land = FindObject<UClass>(nullptr, TEXT("/Script/Landscape.LandscapeProxy"));
		FCollisionQueryParams Q;
		FVector From(Cm.X, Cm.Y, 60000.f);
		for (int32 i = 0; i < 8; ++i)
		{
			if (!InWorld.LineTraceSingleByChannel(Hit, From, FVector(Cm.X, Cm.Y, -60000.f), ECC_WorldStatic, Q))
			{
				return false;
			}
			if (!Land || (Hit.GetActor() && Hit.GetActor()->IsA(Land)))
			{
				Out = Hit.Location;
				return Hit.ImpactNormal.Z > 0.7f;
			}
			Q.AddIgnoredActor(Hit.GetActor());
		}
		return false;
	};
	auto Piece = [&InWorld](UStaticMesh* Mesh, UMaterialInterface* Mat, const FVector& L, const FRotator& R, const FVector& S, AActor* Parent) -> AActor*
	{
		if (!Mesh) { return nullptr; }
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AStaticMeshActor* A = InWorld.SpawnActor<AStaticMeshActor>(L, R, P);
		if (!A) { return nullptr; }
		UStaticMeshComponent* C = A->GetStaticMeshComponent();
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Mesh);
		if (Mat) { C->SetMaterial(0, Mat); }
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetWorldScale3D(S);
		if (Parent) { A->AttachToActor(Parent, FAttachmentTransformRules::KeepWorldTransform); }
		return A;
	};

	for (const FGatherSpot& S : Spots)
	{
		if (!Map.EndsWith(S.Map))
		{
			continue;
		}
		int32 Made = 0;
		for (int32 Try = 0; Try < S.Count * 4 && Made < S.Count; ++Try)
		{
			const float Ang = Rng.FRandRange(0.f, 2.f * PI);
			const float D = S.RadiusM * FMath::Sqrt(Rng.FRand());
			FVector G;
			if (!Ground(FVector2D((S.CenterM.X + FMath::Cos(Ang) * D) * 100.f, (S.CenterM.Y + FMath::Sin(Ang) * D) * 100.f), G))
			{
				continue;
			}
			AActor* Root = nullptr;
			if (S.Look == 0)
			{
				Root = Piece(Wood, nullptr, G, FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), FVector(0.8f), nullptr);
			}
			else
			{
				// Moospilz: zwei, drei leuchtende Hüte
				Root = Piece(Cyl, Stem, G + FVector(0, 0, 12), FRotator::ZeroRotator, FVector(0.07f, 0.07f, 0.24f), nullptr);
				Piece(Sphere, Cap, G + FVector(0, 0, 26), FRotator::ZeroRotator, FVector(0.32f, 0.32f, 0.14f), Root);
				Piece(Cyl, Stem, G + FVector(18, 8, 8), FRotator::ZeroRotator, FVector(0.05f, 0.05f, 0.16f), Root);
				Piece(Sphere, Cap, G + FVector(18, 8, 17), FRotator::ZeroRotator, FVector(0.22f, 0.22f, 0.1f), Root);
			}
			if (Root)
			{
				FNode N;
				N.Actor = Root;
				N.Item = S.Item;
				N.Location = G;
				Nodes.Add(N);
				++Made;
			}
		}
		UE_LOG(LogPortalis, Display, TEXT("[Sammeln] %d × %s bei (%.0f, %.0f) m"), Made, S.Item, S.CenterM.X, S.CenterM.Y);
	}
}

void UPortalisGatherSubsystem::Tick(float DeltaSeconds)
{
	UWorld* W = GetWorld();
	const double T = W->GetTimeSeconds();
	// nachgewachsene Stellen wieder zeigen
	for (FNode& N : Nodes)
	{
		if (N.RespawnAt > 0.0 && T >= N.RespawnAt && N.Actor.IsValid())
		{
			N.RespawnAt = 0.0;
			N.Actor->SetActorHiddenInGame(false);
			TArray<AActor*> Kids;
			N.Actor->GetAttachedActors(Kids);
			for (AActor* K : Kids) { K->SetActorHiddenInGame(false); }
		}
	}
	if (T < NextCheck)
	{
		return;
	}
	NextCheck = T + 0.25;
	const APlayerController* PC = W->GetFirstPlayerController();
	const APawn* P = PC ? PC->GetPawn() : nullptr;
	UGameInstance* GI = W->GetGameInstance();
	UPortalisQuestSubsystem* Q = GI ? GI->GetSubsystem<UPortalisQuestSubsystem>() : nullptr;
	UPortalisInventorySubsystem* Inv = GI ? GI->GetSubsystem<UPortalisInventorySubsystem>() : nullptr;
	if (!P || !Q || !Inv)
	{
		return;
	}
	// Test: -PortalisSammelTest=<quest> – Quest annehmen, Figur nacheinander auf 5 Sammelstellen stellen, Fortschritt ins Protokoll
	FString TestQuest;
	static int32 TestStep = -1;
	static double TestNext = 0.0;
	if (FParse::Value(FCommandLine::Get(), TEXT("PortalisSammelTest="), TestQuest))
	{
		if (TestStep < 0) { TestStep = 0; TestNext = T + 8.0; }
		if (T >= TestNext && TestStep <= 6)
		{
			TestNext = T + 2.5;
			if (TestStep == 0)
			{
				Q->Accept(FName(*TestQuest));
			}
			else if (TestStep <= 5 && Nodes.IsValidIndex(TestStep - 1))
			{
				const FVector L = Nodes[TestStep - 1].Location;
				if (UPortalisCombatSubsystem* C = W->GetSubsystem<UPortalisCombatSubsystem>()) { C->TeleportToMeters(L.X / 100.f, L.Y / 100.f); }
			}
			else if (TestStep == 6)
			{
				UE_LOG(LogPortalis, Display, TEXT("[SammelTest] %s: Fortschritt %d, fertig %d"), *TestQuest, Q->ProgressOf(FName(*TestQuest), 0), Q->IsComplete(FName(*TestQuest)) ? 1 : 0);
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Rundgang/Screenshots/sammeltest.png"), false, false);
				FTimerHandle H;
				TWeakObjectPtr<UWorld> WW = W;
				W->GetTimerManager().SetTimer(H, [WW]() { if (WW.IsValid() && GEngine) { GEngine->Exec(WW.Get(), TEXT("quit")); } }, 2.f, false);
			}
			++TestStep;
		}
	}
	const FVector Feet = P->GetActorLocation() - FVector(0, 0, 90.f);
	for (FNode& N : Nodes)
	{
		if (N.RespawnAt > 0.0 || !N.Actor.IsValid() || FVector::Dist2D(Feet, N.Location) > 200.f || FMath::Abs(Feet.Z - N.Location.Z) > 350.f)
		{
			continue;
		}
		// Braucht eine aktive Quest diesen Gegenstand noch?
		bool bNeeded = false;
		for (const TPair<FName, FPortalisQuestState>& A : Q->GetActive())
		{
			const FPortalisQuestDef* D = Q->Find(A.Key);
			for (int32 i = 0; D && i < D->Objectives.Num(); ++i)
			{
				if (D->Objectives[i].Type == TEXT("sammeln") && D->Objectives[i].Target == N.Item && !Q->IsObjectiveDone(A.Key, i))
				{
					bNeeded = true;
				}
			}
		}
		UPortalisCombatSubsystem* Combat = W->GetSubsystem<UPortalisCombatSubsystem>();
		UPortalisHUDSubsystem* Hud = W->GetSubsystem<UPortalisHUDSubsystem>();
		const FText ItemName = Inv->GetItem(N.Item).Name;   // Kopie des Namens (GetItem-Verweise nicht aufheben)
		if (!bNeeded)
		{
			if (T >= NextHint && Hud && Combat && Combat->GetPlayerUnit())
			{
				NextHint = T + 6.0;
				Hud->AddFloatingText(Combat->GetPlayerUnit(), FText::Format(LOCTEXT("NichtGebraucht", "{0} – brauchst du gerade nicht"), ItemName).ToString(), FLinearColor(0.8f, 0.8f, 0.75f));
			}
			continue;
		}
		if (Inv->Add(N.Item, 1) <= 0)
		{
			continue;   // Taschen voll
		}
		N.RespawnAt = T + 45.0;
		N.Actor->SetActorHiddenInGame(true);
		TArray<AActor*> Kids;
		N.Actor->GetAttachedActors(Kids);
		for (AActor* K : Kids) { K->SetActorHiddenInGame(true); }
		if (Hud && Combat && Combat->GetPlayerUnit())
		{
			Hud->AddFloatingText(Combat->GetPlayerUnit(), FText::Format(LOCTEXT("Gesammelt", "+1 {0}"), ItemName).ToString(), FLinearColor(0.6f, 1.f, 0.5f));
		}
		UE_LOG(LogPortalis, Display, TEXT("[Sammeln] %s aufgehoben"), *N.Item.ToString());
		break;
	}
}

#undef LOCTEXT_NAMESPACE
