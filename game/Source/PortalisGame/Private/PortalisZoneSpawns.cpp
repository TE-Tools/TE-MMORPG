#include "PortalisZoneSpawns.h"
#include "PortalisCharacters.h"
#include "PortalisLog.h"
#include "PortalisMonster.h"
#include "PortalisNpc.h"
#include "PortalisPortal.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/Engine.h"
#include "Misc/CommandLine.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"

#define LOCTEXT_NAMESPACE "PortalisZoneSpawns"

bool UPortalisZoneSpawnSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && !PortalisCharacters::IsMenuWorld(World) && Super::ShouldCreateSubsystem(Outer);
}

TStatId UPortalisZoneSpawnSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UPortalisZoneSpawnSubsystem, STATGROUP_Tickables);
}

void UPortalisZoneSpawnSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* World = GetWorld();
	if (bDone || !World || !World->HasBegunPlay() || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	APlayerController* PC = World->GetFirstPlayerController();
	if (!PC || !PC->GetPawn())
	{
		return;
	}
	bDone = true;
	Spawn(PC->GetPawn()->GetActorLocation());   // erster Stand der Figur = Startpunkt der Karte

	// Test des Portalwächter-Netzes (P2-41): -PortalisTorTest=Karte|Wächter
	// In der Startkarte: nach 4 s Tor öffnen und hindurchgehen. In der Zielkarte: nach 8 s Bild machen und beenden.
	FString Dest;
	if (FParse::Value(FCommandLine::Get(), TEXT("PortalisTorTest="), Dest))
	{
		FString DestMap = Dest, DestSpot;
		Dest.Split(TEXT("|"), &DestMap, &DestSpot);
		TWeakObjectPtr<UWorld> Weak = World;
		FTimerHandle H;
		if (World->GetMapName().EndsWith(DestMap))
		{
			World->GetTimerManager().SetTimer(H, [Weak, DestMap]()
			{
				if (!Weak.IsValid()) { return; }
				const FString File = FPaths::ProjectSavedDir() / TEXT("Rundgang/Screenshots") / FString::Printf(TEXT("tortest_%s.png"), *DestMap);
				FScreenshotRequest::RequestScreenshot(File, false, false);
				UE_LOG(LogPortalis, Display, TEXT("[Portal] Test: angekommen in %s, Bild %s"), *DestMap, *File);
				FTimerHandle H2;
				Weak->GetTimerManager().SetTimer(H2, [Weak]() { if (Weak.IsValid() && GEngine) { GEngine->Exec(Weak.Get(), TEXT("quit")); } }, 3.f, false);
			}, 8.f, false);
		}
		else
		{
			World->GetTimerManager().SetTimer(H, [Weak, Dest]()
			{
				if (Weak.IsValid() && GEngine) { GEngine->Exec(Weak.Get(), *(TEXT("portalis.TorTest ") + Dest)); }
			}, 4.f, false);
		}
	}
}

FVector UPortalisZoneSpawnSubsystem::Ground(const FVector& Where, bool bLandscapeOnly) const
{
	FHitResult Hit;
	// von 600 m Höhe aus (PC 2): Lager auf dem Gletscher im Frostkamm liegen über 100 m hoch; Decken der Instanzen haben keine Kollision
	FVector From = Where + FVector(0, 0, 60000);
	const FVector To = Where - FVector(0, 0, 60000);
	static UClass* LandClass = FindObject<UClass>(nullptr, TEXT("/Script/Landscape.LandscapeProxy"));
	FCollisionQueryParams Q;
	for (int32 i = 0; i < 12; ++i)
	{
		if (!GetWorld()->LineTraceSingleByChannel(Hit, From, To, ECC_WorldStatic, Q))
		{
			break;
		}
		if (!bLandscapeOnly || !LandClass || (Hit.GetActor() && Hit.GetActor()->IsA(LandClass)))
		{
			return Hit.Location;
		}
		Q.AddIgnoredActor(Hit.GetActor());   // Dach, Plattform, Baum: weiter nach unten
	}
	return Where;
}

void UPortalisZoneSpawnSubsystem::Camp(FName Type, const FVector2D& CenterMeters, int32 Count, float SpreadCm, bool bLandscapeOnly)
{
	const FPortalisMonsterType* T = FPortalisMonsterType::Find(Type);
	if (!T)
	{
		UE_LOG(LogPortalis, Warning, TEXT("[Gebiet] unbekannte Art %s"), *Type.ToString());
		return;
	}
	const FVector Home = Ground(FVector(CenterMeters.X * 100.f, CenterMeters.Y * 100.f, 0.f), bLandscapeOnly) + FVector(0, 0, 95.f * T->Scale);
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector L = Ground(Home + FVector(FMath::FRandRange(-SpreadCm, SpreadCm), FMath::FRandRange(-SpreadCm, SpreadCm), 0.f), bLandscapeOnly) + FVector(0, 0, 95.f * T->Scale);
		const FTransform Xf(FRotator(0.f, FMath::FRand() * 360.f, 0.f), L);
		FActorSpawnParameters P;
		P.bDeferConstruction = true;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		if (APortalisMonster* M = GetWorld()->SpawnActor<APortalisMonster>(APortalisMonster::StaticClass(), Xf, P))
		{
			M->Setup(Type, Home, T->Roam);
			M->FinishSpawning(Xf);
		}
	}
	UE_LOG(LogPortalis, Display, TEXT("[Gebiet] Lager %s × %d bei (%.0f, %.0f) m"), *Type.ToString(), Count, CenterMeters.X, CenterMeters.Y);
}

APortalisPortalNpc* UPortalisZoneSpawnSubsystem::PortalNpc(const FVector& Where, float Yaw, const FText& Name, const FText& Title, const TCHAR* LookClass, bool bFireSkin,
	const FString& DestMap, const FText& DestName, const FString& Image, const FLinearColor& Rim)
{
	const FTransform Xf(FRotator(0.f, Yaw, 0.f), Ground(Where) + FVector(0, 0, 92.f));
	FActorSpawnParameters P;
	P.bDeferConstruction = true;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	if (APortalisPortalNpc* N = GetWorld()->SpawnActor<APortalisPortalNpc>(APortalisPortalNpc::StaticClass(), Xf, P))
	{
		FPortalisPortalTarget T;
		T.Map = DestMap;
		T.Name = DestName;
		T.Image = Image;
		T.Rim = Rim;
		N->Setup(Name, Title, LookClass, bFireSkin, T);
		N->FinishSpawning(Xf);
		UE_LOG(LogPortalis, Display, TEXT("[Gebiet] Portalmagierin %s bei %s"), *Name.ToString(), *Xf.GetLocation().ToCompactString());
		return N;
	}
	return nullptr;
}

namespace
{
	// Portalwächter-Netz (P2-41, Thomas 01.12.: „in jedem Gebiet Portalwächter, die die Portale überall hin aufmachen können“):
	// je Welt ein Wächter in der Stadt (Spot leer) und einer draußen. Jeder Wächter öffnet Tore zu allen anderen.
	struct FGate
	{
		const TCHAR* Map;
		const TCHAR* Spot;     // nullptr = Hauptwächter in der Stadt
		FText Name;
		const TCHAR* Image;
		FLinearColor Rim;
	};

	const TArray<FGate>& Gates()
	{
		static const TArray<FGate> G = {
			{TEXT("Falkenrast"), nullptr, LOCTEXT("GateFalkenrast", "Falkenrast"), TEXT("falkenrast"), FLinearColor(0.95f, 0.78f, 0.35f)},
			{TEXT("Glutkessel"), nullptr, LOCTEXT("GateAsharra", "Asharra (Glutkessel)"), TEXT("glutkessel"), FLinearColor(1.f, 0.42f, 0.08f)},
			{TEXT("Frostkamm"), nullptr, LOCTEXT("GateVelmhir", "Velmhir (Windkamm)"), TEXT("frostkamm"), FLinearColor(0.55f, 0.82f, 1.f)},
			{TEXT("Gruenschleier"), nullptr, LOCTEXT("GateLethwyn", "Lethwyn (Grünschleier)"), TEXT("gruenschleier"), FLinearColor(0.5f, 0.95f, 0.45f)},
			{TEXT("Falkenrast"), TEXT("Aussenposten"), LOCTEXT("GateFalkenrastAussen", "Falkenrast – Außenposten am Wald"), TEXT("falkenrast"), FLinearColor(0.8f, 0.66f, 0.3f)},
			{TEXT("Glutkessel"), TEXT("Dampfquellen"), LOCTEXT("GateDampfquellen", "Glutkessel – Dampfquellen"), TEXT("glutkessel"), FLinearColor(0.9f, 0.3f, 0.1f)},
			{TEXT("Frostkamm"), TEXT("HeisseQuellen"), LOCTEXT("GateHeisseQuellen", "Windkamm – Heiße Quellen"), TEXT("frostkamm"), FLinearColor(0.45f, 0.7f, 0.95f)},
			{TEXT("Gruenschleier"), TEXT("Haendlerlichtung"), LOCTEXT("GateHaendler", "Grünschleier – Händlerlichtung"), TEXT("gruenschleier"), FLinearColor(0.4f, 0.85f, 0.35f)},
			{TEXT("HoheMark"), nullptr, LOCTEXT("GateHoheMark", "Brückenmarkt (Hohe Mark)"), TEXT("hohemark"), FLinearColor(0.45f, 0.6f, 0.95f)},
			{TEXT("Gezeitenbucht"), nullptr, LOCTEXT("GateMaelis", "Maelis (Gezeitenbucht)"), TEXT("gezeitenbucht"), FLinearColor(0.2f, 0.75f, 0.95f)},
		};
		return G;
	}

	/** Gibt dem Wächter alle Ziele außer sich selbst: zuerst die anderen Welten, dann der zweite Wächter der eigenen Welt. */
	void Network(APortalisPortalNpc* N, const FString& MapName, const TCHAR* OwnSpot)
	{
		if (!N)
		{
			return;
		}
		N->SpotId = OwnSpot ? FName(OwnSpot) : NAME_None;
		TArray<FPortalisPortalTarget> Other, Same;
		for (const FGate& G : Gates())
		{
			const bool bOwnMap = MapName.EndsWith(G.Map);
			const bool bSelf = bOwnMap && FCString::Strcmp(G.Spot ? G.Spot : TEXT(""), OwnSpot ? OwnSpot : TEXT("")) == 0;
			if (bSelf)
			{
				continue;
			}
			FPortalisPortalTarget T;
			T.Map = G.Map;
			T.Spot = G.Spot ? FName(G.Spot) : NAME_None;
			T.Name = G.Name;
			T.Image = G.Image;
			T.Rim = G.Rim;
			(bOwnMap ? Same : Other).Add(T);
		}
		Other.Append(Same);
		N->SetTargets(Other);
	}
}

void UPortalisZoneSpawnSubsystem::Spawn(const FVector& Start)
{
	const FString Map = GetWorld()->GetMapName();
	const bool bMonsters = IConsoleManager::Get().FindConsoleVariable(TEXT("portalis.Monster")) == nullptr
		|| IConsoleManager::Get().FindConsoleVariable(TEXT("portalis.Monster"))->GetBool();

	if (Map.EndsWith(TEXT("Falkenrast")))
	{
		// Magistra Elwine Sternhold (Orden der Sternwacht) öffnet Tore in alle drei anderen Welten – beim Ansprechen fragt sie, wohin
		if (APortalisPortalNpc* Elwine = PortalNpc(Start + FVector(-150.f, -520.f, 0.f), 90.f,
			LOCTEXT("Elwine", "Magistra Elwine Sternhold"), LOCTEXT("ElwineTitel", "Portalwächterin der Sternwacht"),
			TEXT("/Game/Blueprints/RetargetedCharacters/BP_Echo.BP_Echo_C"), false,
			TEXT("Glutkessel"), LOCTEXT("Asharra", "Asharra"), TEXT("glutkessel"), FLinearColor(1.f, 0.42f, 0.08f)))
		{
			Network(Elwine, Map, nullptr);
			Elwine->QuestNpcId = TEXT("elwine-sternhold");   // vergibt Quests (Prolog Aldren)
		}
		// Zweiter Wächter am Außenposten am Wald (P2-41)
		Network(PortalNpc(FVector(-312.f, 318.f, 0.f) * 100.f, 140.f,
			LOCTEXT("Bertolt", "Bertolt Steinmark"), LOCTEXT("BertoltTitel", "Portalwächter der Sternwacht"),
			TEXT("/Game/Blueprints/RetargetedCharacters/BP_Twinblast.BP_Twinblast_C"), false,
			TEXT("Falkenrast"), LOCTEXT("FalkenrastB", "Falkenrast"), TEXT("falkenrast"), FLinearColor(0.95f, 0.78f, 0.35f)), Map, TEXT("Aussenposten"));
		// Dorfbewohner und Leute vom Waldrand aus content-data/npcs, die Quests vergeben (Thomas 01.12.: „mehr verschiedene NPC“; PC 2)
		{
			const TCHAR* Quinn = TEXT("/Game/Blueprints/RetargetedCharacters/BP_Echo.BP_Echo_C");
			const TCHAR* Echo = TEXT("/Game/Blueprints/RetargetedCharacters/BP_Echo.BP_Echo_C");
			const TCHAR* Twinblast = TEXT("/Game/Blueprints/RetargetedCharacters/BP_Twinblast.BP_Twinblast_C");
			const TCHAR* Kellan = TEXT("/Game/MetaHumans/Kellan/BP_Kellan.BP_Kellan_C");
			UWorld* W = GetWorld();
			const FVector2D S(Start.X / 100.f, Start.Y / 100.f);   // Dorfmitte am Startpunkt
			APortalisNpc::SpawnAt(W, TEXT("rudger-falk"), S + FVector2D(3.f, -7.f), 120.f, Twinblast, EPortalisNpcSkin::Normal);     // Wache am Platz
			APortalisNpc::SpawnAt(W, TEXT("hanne-grauhut"), S + FVector2D(-4.5f, -5.3f), 70.f, Echo, EPortalisNpcSkin::Normal);      // vor dem Gasthaus (Thomas 05.12.: stand halb in der Hauswand, Quest nicht annehmbar)
			APortalisNpc::SpawnAt(W, TEXT("fenna-lautwind"), S + FVector2D(-7.5f, -5.f), 30.f, Quinn, EPortalisNpcSkin::Normal);     // Spielfrau am Gasthaus
			APortalisNpc::SpawnAt(W, TEXT("mira-holler"), S + FVector2D(5.5f, -10.f), 150.f, Quinn, EPortalisNpcSkin::Normal);          // Kräuterstand am Markt
			APortalisNpc::SpawnAt(W, TEXT("merten-kolb"), FVector2D(300.f, -90.f), 120.f, Kellan, EPortalisNpcSkin::Normal);          // Kolbhof am Waldrand (Keiler)
			APortalisNpc::SpawnAt(W, TEXT("ottmar-rehbein"), FVector2D(200.f, 60.f), 260.f, Twinblast, EPortalisNpcSkin::Normal);     // Fuhrhändler an der Straße
			APortalisNpc::SpawnAt(W, TEXT("jorik-baumann"), FVector2D(-320.f, 330.f), 90.f, Echo, EPortalisNpcSkin::Normal);          // Außenposten am Wald
		}
		// Weitere Arten rund um Falkenrast (Thomas 01.12.: „mehr Monster“; PC 2) – Stufen steigen mit der Entfernung vom Dorf.
		// Die Lager aus content-data/spawns (Zone graufichtenwald) liegen in einem größeren Plan als die gebaute Karte,
		// deshalb hier auf die Karte verteilt (Meter, Dorfmitte ≈ (23, 28)).
		if (bMonsters)
		{
			Camp(TEXT("reh"), FVector2D(180.f, 120.f), 5, 3000.f);                 // Wiesen östlich, St. 1 (scheu)
			Camp(TEXT("keiler"), FVector2D(330.f, -120.f), 5, 2500.f);             // Felder am Waldrand, St. 3
			Camp(TEXT("graufichtenwolf"), FVector2D(-260.f, 380.f), 4, 2200.f);    // Wald im Nordwesten, St. 3
			Camp(TEXT("schimmerwolf"), FVector2D(450.f, 130.f), 4, 2200.f);        // jenseits des Flusses, St. 5 (05.12.: näher, vorher 520/150)
			Camp(TEXT("wegelagerer"), FVector2D(-430.f, -60.f), 4, 1800.f);        // Hohlweg im Westen, St. 5
			Camp(TEXT("risskriecher"), FVector2D(620.f, -480.f), 4, 2000.f);       // Risse am Ruinenrand, St. 7
			Camp(TEXT("rissranke"), FVector2D(180.f, 320.f), 5, 1500.f);           // Welke Lichtung, St. 4 („Was die Rehe meiden“, P2-43)
			// Mehr Gegner (Thomas 01.12.: „dass es viele Gegner gibt“, P2-43): weitere Rudel und Banden
			Camp(TEXT("graufichtenwolf"), FVector2D(-420.f, 180.f), 5, 2500.f);    // Westwald, St. 3
			Camp(TEXT("keiler"), FVector2D(420.f, -260.f), 4, 2500.f);             // Feldrand Süd, St. 3
			Camp(TEXT("graufichtenwolf"), FVector2D(-220.f, -150.f), 4, 1800.f);   // zweiter Hohlweg, St. 3 (05.12.: vorher -380/-260 = mitten im See)
			Camp(TEXT("schimmerwolf"), FVector2D(560.f, -200.f), 4, 2200.f);       // vor den Ruinen, St. 5
			Camp(TEXT("risskriecher"), FVector2D(560.f, -560.f), 3, 1500.f);       // Ruinen, St. 7
			Camp(TEXT("kraehe"), FVector2D(250.f, 50.f), 4, 3000.f);               // Felder
			// Dichter und näher (Thomas 05.12.: „viel mehr Monster in den Gegenden und nicht ganz so weitläufig“):
			// zweiter Ring 150–300 m um das Dorf (Mitte ≈ 23/28, Rand ≈ 107 m), an Weg und Waldrand; nicht im Dorf,
			// nicht an Kolbhof (300/-90), Fuhrhändler (200/60) und Außenposten (-316/324)
			Camp(TEXT("jungwolf"), FVector2D(-110.f, 200.f), 4, 1500.f);           // Waldrand Nordwest, St. 1
			Camp(TEXT("jungwolf"), FVector2D(-60.f, -160.f), 4, 1500.f);           // Wiesen im Süden, St. 1
			Camp(TEXT("frischling"), FVector2D(150.f, -120.f), 4, 1500.f);         // Feldrand Südost, St. 1
			Camp(TEXT("frischling"), FVector2D(120.f, 200.f), 2, 1200.f);          // Feldgehölz Nordost, St. 1
			Camp(TEXT("jungfuchs"), FVector2D(120.f, 200.f), 2, 1200.f);           // St. 2
			Camp(TEXT("jungfuchs"), FVector2D(-140.f, 110.f), 3, 1500.f);          // Wiesen im Westen, St. 2
			Camp(TEXT("felsling"), FVector2D(-190.f, -40.f), 3, 1200.f);           // Steine am Westhang, St. 2
			Camp(TEXT("kraehe"), FVector2D(-60.f, 170.f), 3, 2000.f);              // Felder nördlich des Dorfs
			Camp(TEXT("reh"), FVector2D(-200.f, 250.f), 4, 2500.f);                // Lichtung vor dem Graufichtenwald (scheu)
			Camp(TEXT("keiler"), FVector2D(200.f, -60.f), 4, 1800.f);              // Wiesen südlich des Wegs, diesseits des Flusses, St. 3
			Camp(TEXT("graufichtenwolf"), FVector2D(-250.f, 40.f), 4, 2000.f);     // Westwald, St. 3
			Camp(TEXT("graufichtenwolf"), FVector2D(60.f, 330.f), 4, 2000.f);      // Nordwald, St. 3
			Camp(TEXT("rissranke"), FVector2D(100.f, 400.f), 4, 1500.f);           // nördlich der Welken Lichtung, St. 4
			Camp(TEXT("schimmerwolf"), FVector2D(380.f, 40.f), 4, 1800.f);         // am Weg hinter dem Fluss, St. 5
			Camp(TEXT("risskriecher"), FVector2D(450.f, -380.f), 3, 1500.f);       // Weg zu den Ruinen, St. 7
		}
	}
	else if (Map.EndsWith(TEXT("Glutkessel")))
	{
		// Zahra Glutkreis, Kreismagierin – öffnet das Tor nach Falkenrast (Ezhari: Aschehaut mit Glut)
		Network(PortalNpc(Start + FVector(420.f, -380.f, 0.f), 180.f,
			LOCTEXT("Zahra", "Zahra Glutkreis"), LOCTEXT("ZahraTitel", "Portalwächterin am Lavablick"),
			TEXT("/Game/Blueprints/RetargetedCharacters/BP_Echo.BP_Echo_C"), true,
			TEXT("Falkenrast"), LOCTEXT("Falkenrast", "Falkenrast"), TEXT("falkenrast"), FLinearColor(0.95f, 0.78f, 0.35f)), Map, nullptr);
		// Zweiter Wächter an den Dampfquellen beim Lager der Fremden (P2-41)
		Network(PortalNpc(FVector(-184.f, -560.f, 0.f) * 100.f, 60.f,
			LOCTEXT("Ashkah", "Ashkah Flammsaum"), LOCTEXT("AshkahTitel", "Portalwächterin an den Dampfquellen"),
			TEXT("/Game/Blueprints/RetargetedCharacters/BP_Echo.BP_Echo_C"), true,
			TEXT("Falkenrast"), LOCTEXT("FalkenrastA", "Falkenrast"), TEXT("falkenrast"), FLinearColor(0.95f, 0.78f, 0.35f)), Map, TEXT("Dampfquellen"));
		// Figuren aus content-data/npcs (Zone asharra/glutkessel) – Ezhari mit Aschehaut, Haldis ist Händlerin aus Aldren
		{
			const TCHAR* Quinn = TEXT("/Game/Blueprints/RetargetedCharacters/BP_Echo.BP_Echo_C");
			const TCHAR* Twinblast = TEXT("/Game/Blueprints/RetargetedCharacters/BP_Twinblast.BP_Twinblast_C");
			UWorld* W = GetWorld();
			APortalisNpc::SpawnAt(W, TEXT("herdmutter-sarekh"), FVector2D(0.f, 8.5f), -90.f, Quinn, EPortalisNpcSkin::Ezhari);        // am Herdstein
			APortalisNpc::SpawnAt(W, TEXT("bakhar-kesselglut"), FVector2D(-9.f, -3.f), -60.f, Twinblast, EPortalisNpcSkin::Ezhari);   // Herdkoch neben dem Herdstein
			APortalisNpc::SpawnAt(W, TEXT("kesh-funkenschlag"), FVector2D(24.f, 12.f), 200.f, Twinblast, EPortalisNpcSkin::Ezhari);   // Schmied
			APortalisNpc::SpawnAt(W, TEXT("ishka-russwind"), FVector2D(555.f, -60.f), 160.f, Quinn, EPortalisNpcSkin::Ezhari);        // Schlackenfelder
			APortalisNpc::SpawnAt(W, TEXT("tavor-obsidianbrecher"), FVector2D(415.f, -455.f), 130.f, Twinblast, EPortalisNpcSkin::Ezhari); // Obsidianbruch
			APortalisNpc::SpawnAt(W, TEXT("mirun-aschenstimme"), FVector2D(330.f, 380.f), 30.f, Twinblast, EPortalisNpcSkin::Ezhari); // Ufer der Ahnen
			APortalisNpc::SpawnAt(W, TEXT("haldis-wegemann"), FVector2D(-200.f, -540.f), 90.f, TEXT("/Game/Blueprints/RetargetedCharacters/BP_Echo.BP_Echo_C"), EPortalisNpcSkin::Normal);     // Lager der Fremden an den Dampfquellen
		}
		// Drei Ahnenfeuer am Ufer der Ahnen (Quest „Die Namen der Ahnen“, P2-43): Feuerstelle mit Glutlicht
		{
			UStaticMesh* Fire = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ElderboomVillage/Meshes/SM_Campfire_uenpfeifa_lod3_Var1.SM_Campfire_uenpfeifa_lod3_Var1"));
			for (const FVector2D& M : { FVector2D(470.f, 420.f), FVector2D(565.f, 505.f), FVector2D(430.f, 520.f) })
			{
				const FVector G = Ground(FVector(M.X * 100.f, M.Y * 100.f, 0.f));
				FActorSpawnParameters SP;
				SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				if (AStaticMeshActor* A = GetWorld()->SpawnActor<AStaticMeshActor>(G, FRotator::ZeroRotator, SP))
				{
					A->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
					A->GetStaticMeshComponent()->SetStaticMesh(Fire);
					A->SetActorScale3D(FVector(1.6f));
					UPointLightComponent* L = NewObject<UPointLightComponent>(A);
					L->SetupAttachment(A->GetRootComponent());
					L->SetRelativeLocation(FVector(0, 0, 80.f));
					L->SetIntensity(9000.f);
					L->SetAttenuationRadius(1400.f);
					L->SetLightColor(FLinearColor(1.f, 0.5f, 0.15f));
					L->SetCastShadows(false);
					L->RegisterComponent();
				}
			}
		}
		if (bMonsters)
		{
			// Questorte aus docs/design/STARTGEBIETE.md (Meter, Mitte = Asharra)
			Camp(TEXT("junger-glutling"), FVector2D(600.f, -100.f), 5, 1500.f);    // Schlackenfelder
			Camp(TEXT("junger-glutling"), FVector2D(250.f, 200.f), 3, 900.f);      // Ascheebene vor der Ostrampe
			Camp(TEXT("schlackenkriecher"), FVector2D(450.f, -500.f), 3, 1000.f);  // Obsidianbruch
			// Quest-Gegner aus content-data/spawns (PC 2, Thomas 01.12.: „Quest-Monster in der Nähe der Quest“)
			Camp(TEXT("funkenhaeher"), FVector2D(-550.f, 200.f), 7, 2500.f);             // Obsidianhain, St. 4
			Camp(TEXT("rauchpirscher"), FVector2D(500.f, 450.f), 8, 2500.f);             // Ufer der Ahnen am Lavasee, St. 6
			Camp(TEXT("erwachter-glutwaechter"), FVector2D(-500.f, 650.f), 5, 2000.f);   // vor der Erloschenen Pforte, St. 9
			Camp(TEXT("aschekaefer"), FVector2D(180.f, 140.f), 7, 2500.f);              // Ascheebene, St. 1 („Käfer für den Kessel“, P2-43)
			// Mehr Gegner (P2-43)
			Camp(TEXT("aschekaefer"), FVector2D(-150.f, 180.f), 6, 2500.f);             // Asche westlich der Stadt, St. 1
			Camp(TEXT("junger-glutling"), FVector2D(520.f, -250.f), 5, 2000.f);         // Schlackenfelder Süd, St. 2
			Camp(TEXT("schlackenkriecher"), FVector2D(380.f, -430.f), 4, 1500.f);       // Obsidianbruch Rand, St. 3
			Camp(TEXT("funkenhaeher"), FVector2D(-430.f, 320.f), 5, 2500.f);            // Obsidianhain Nord, St. 4
			Camp(TEXT("rauchpirscher"), FVector2D(380.f, 540.f), 5, 2000.f);            // Ufer der Ahnen West, St. 6
			// Dichter und näher (Thomas 05.12.): Lager 260–400 m vor der Stadt an Rampen und Straßen, mind. 100 m von Lavarinnen
			Camp(TEXT("aschekaefer"), FVector2D(250.f, -120.f), 5, 2000.f);             // unter der Ostrampe, St. 1
			Camp(TEXT("aschekaefer"), FVector2D(-120.f, -260.f), 5, 2000.f);            // neben der Südrampe, St. 1
			Camp(TEXT("aschekaefer"), FVector2D(60.f, 260.f), 5, 2000.f);               // Ascheebene Nord, St. 1
			Camp(TEXT("junger-glutling"), FVector2D(300.f, 80.f), 4, 1500.f);           // nördlich der Oststraße, St. 3
			Camp(TEXT("junger-glutling"), FVector2D(120.f, -330.f), 4, 1500.f);         // Straße zum Obsidianbruch, St. 3
			Camp(TEXT("junger-glutling"), FVector2D(560.f, -200.f), 4, 1500.f);         // Schlackenfelder Mitte, St. 3
			Camp(TEXT("schlackenkriecher"), FVector2D(200.f, -470.f), 3, 1000.f);       // vor dem Obsidianbruch, St. 5
			Camp(TEXT("funkenhaeher"), FVector2D(-300.f, -60.f), 5, 2000.f);            // Weg zum Obsidianhain, St. 4
			Camp(TEXT("funkenhaeher"), FVector2D(-380.f, 120.f), 4, 2000.f);            // Rand des Obsidianhains, St. 4
			Camp(TEXT("rauchpirscher"), FVector2D(180.f, 330.f), 4, 1500.f);            // Weg zum Ufer der Ahnen, St. 6
			Camp(TEXT("rauchpirscher"), FVector2D(-150.f, 330.f), 4, 1500.f);           // vor der Westbrücke, St. 6
		}
	}
	else if (Map.EndsWith(TEXT("Frostkamm")))
	{
		// Ylva Frostkreis, Kreismagierin der Galerie (P2-14, PC 2) – öffnet das Tor nach Falkenrast; steht am Markt unter der Galerie
		Network(PortalNpc(Start + FVector(3200.f, 1600.f, 0.f), 200.f,
			LOCTEXT("Ylva", "Ylva Frostkreis"), LOCTEXT("YlvaTitel", "Portalwächterin der Galerie"),
			TEXT("/Game/Blueprints/RetargetedCharacters/BP_Echo.BP_Echo_C"), false,
			TEXT("Falkenrast"), LOCTEXT("FalkenrastF", "Falkenrast"), TEXT("falkenrast"), FLinearColor(0.55f, 0.82f, 1.f)), Map, nullptr);
		// Zweiter Wächter an den Heißen Quellen beim Lager der Fremden (P2-41)
		Network(PortalNpc(FVector(430.f, -452.f, 0.f) * 100.f, 120.f,
			LOCTEXT("Haldor", "Haldor Sturmkreis"), LOCTEXT("HaldorTitel", "Portalwächter an den Heißen Quellen"),
			TEXT("/Game/Blueprints/RetargetedCharacters/BP_Twinblast.BP_Twinblast_C"), false,
			TEXT("Falkenrast"), LOCTEXT("FalkenrastH", "Falkenrast"), TEXT("falkenrast"), FLinearColor(0.55f, 0.82f, 1.f)), Map, TEXT("HeisseQuellen"));
		// Figuren aus content-data/npcs (Zone velmhir/frostkamm) – sprechen ihre Begrüßung und Gerüchte (PortalisNpc.cpp)
		{
			const TCHAR* Quinn = TEXT("/Game/Blueprints/RetargetedCharacters/BP_Echo.BP_Echo_C");
			const TCHAR* Twinblast = TEXT("/Game/Blueprints/RetargetedCharacters/BP_Twinblast.BP_Twinblast_C");
			const TCHAR* Kellan = TEXT("/Game/MetaHumans/Kellan/BP_Kellan.BP_Kellan_C");
			UWorld* W = GetWorld();
			APortalisNpc::SpawnAt(W, TEXT("eisweberin-neyla"), FVector2D(-168.f, 8.f), 0.f, Quinn, EPortalisNpcSkin::Rhimen);         // vor der Halle des Stillen Frosts
			APortalisNpc::SpawnAt(W, TEXT("brann-kaltschmied"), FVector2D(-60.f, -104.f), 90.f, Twinblast, EPortalisNpcSkin::Rhimen); // Schmiede
			APortalisNpc::SpawnAt(W, TEXT("joren-eisbruch"), FVector2D(292.f, 36.f), 190.f, Twinblast, EPortalisNpcSkin::Rhimen);     // Seetor
			APortalisNpc::SpawnAt(W, TEXT("silja-reifhand"), FVector2D(-395.f, -375.f), 40.f, Quinn, EPortalisNpcSkin::Rhimen);       // Rand des Frostwalds
			APortalisNpc::SpawnAt(W, TEXT("torvik-spaltengaenger"), FVector2D(-32.f, 532.f), -100.f, Twinblast, EPortalisNpcSkin::Rhimen); // Expedition
			APortalisNpc::SpawnAt(W, TEXT("oswin-haller"), FVector2D(398.f, -425.f), 60.f, Kellan, EPortalisNpcSkin::Normal);          // Lager der Fremden
		}
		if (bMonsters)
		{
			// Questorte aus docs/design/STARTGEBIETE.md (Meter, Mitte = Velmhir-Mitte); Stufen steigen vom Tal zum Gletscher
			Camp(TEXT("schneehuhn"), FVector2D(60.f, -440.f), 5, 2500.f);                   // Moränenhügel, St. 1
			Camp(TEXT("schneehuhn"), FVector2D(-160.f, -330.f), 4, 2000.f);                 // vor der Stadt, St. 1
			Camp(TEXT("schneewolf"), FVector2D(-420.f, -420.f), 3, 1500.f);                 // Frostwald, St. 3 (9 Wölfe laut spawns/)
			Camp(TEXT("schneewolf"), FVector2D(-500.f, -490.f), 3, 1500.f);
			Camp(TEXT("schneewolf"), FVector2D(-390.f, -520.f), 3, 1500.f);
			Camp(TEXT("erschrockener-reifling"), FVector2D(-585.f, 300.f), 5, 1800.f);      // Eisfall, St. 4
			Camp(TEXT("seeschatten"), FVector2D(460.f, 50.f), 4, 3500.f);                   // Gefrorener See, St. 6
			Camp(TEXT("spaltenwurm"), FVector2D(30.f, 600.f), 5, 4000.f);                   // Spaltenfeld, St. 7
			Camp(TEXT("erwachter-raureifwaechter"), FVector2D(250.f, 775.f), 3, 1500.f);    // Eingeschlossene Pforte, St. 9
			// Mehr Leben im Windkamm (Thomas 01.12.: „mehr Kreaturen“, PC 2): Wild auf den Bergwiesen, Krähen, weitere Rudel und Greife
			Camp(TEXT("rothirsch"), FVector2D(150.f, -250.f), 3, 4000.f);                   // Bergwiesen südlich
			Camp(TEXT("hirschkuh"), FVector2D(190.f, -300.f), 5, 4000.f);
			Camp(TEXT("rothirsch"), FVector2D(-330.f, 380.f), 2, 3000.f);                   // Wiesen am Wasserfall
			Camp(TEXT("hirschkuh"), FVector2D(-300.f, 420.f), 3, 3000.f);
			Camp(TEXT("kraehe"), FVector2D(-20.f, -120.f), 4, 2500.f);                      // vor Velmhir
			Camp(TEXT("schneewolf"), FVector2D(350.f, -700.f), 4, 2500.f);                  // zweites Rudel am Pass, St. 3
			Camp(TEXT("spaltenwurm"), FVector2D(-480.f, 520.f), 3, 2500.f);                 // Klippenschwingen an der Windschlucht, St. 7
			// Mehr Gegner (P2-43)
			Camp(TEXT("schneehuhn"), FVector2D(200.f, -520.f), 5, 2500.f);                  // Moränen Ost, St. 1
			Camp(TEXT("schneewolf"), FVector2D(-300.f, -560.f), 4, 2000.f);                 // Frostwald Süd, St. 3
			Camp(TEXT("erschrockener-reifling"), FVector2D(-520.f, 200.f), 4, 1800.f);      // unter dem Eisfall, St. 4
			Camp(TEXT("seeschatten"), FVector2D(380.f, 160.f), 3, 2500.f);                  // Seeufer Nord, St. 6
			Camp(TEXT("spaltenwurm"), FVector2D(-120.f, 640.f), 3, 3000.f);                 // Spaltenfeld West, St. 7
			// Dichter und näher (Thomas 05.12.): Lager 230–500 m vor Velmhir an den Wegen, nicht an Silja, Joren und Torvik
			Camp(TEXT("schneehuhn"), FVector2D(40.f, -200.f), 5, 2000.f);                   // Weg zu den Moränen, St. 1
			Camp(TEXT("schneehuhn"), FVector2D(100.f, -80.f), 4, 2000.f);                   // Wiesen südlich des Seewegs, St. 1
			Camp(TEXT("kraehe"), FVector2D(60.f, 100.f), 3, 2000.f);                        // zwischen Seeweg und Bach
			Camp(TEXT("rothirsch"), FVector2D(-30.f, -300.f), 2, 3000.f);                   // Wiesen am Moränenweg
			Camp(TEXT("hirschkuh"), FVector2D(-60.f, -320.f), 4, 3000.f);
			Camp(TEXT("schneewolf"), FVector2D(-200.f, -250.f), 4, 2000.f);                 // Weg zum Frostwald, St. 3
			Camp(TEXT("schneewolf"), FVector2D(150.f, -380.f), 4, 2000.f);                  // Weg zu den Heißen Quellen, St. 3
			Camp(TEXT("schneewolf"), FVector2D(-520.f, -280.f), 3, 1500.f);                 // Nordrand des Frostwalds, St. 3
			Camp(TEXT("erschrockener-reifling"), FVector2D(-350.f, 160.f), 4, 1200.f);      // Weg zum Eisfall, St. 4
			Camp(TEXT("erschrockener-reifling"), FVector2D(-100.f, 280.f), 4, 1500.f);      // Weg zur Gletscherzunge, St. 4
			Camp(TEXT("seeschatten"), FVector2D(330.f, -120.f), 3, 1500.f);                 // Südufer des Sees, St. 6
			Camp(TEXT("spaltenwurm"), FVector2D(60.f, 420.f), 3, 2500.f);                   // Gletscherzunge, St. 7
		}
	}
	else if (Map.EndsWith(TEXT("HoheMark")))
	{
		// Die Hohe Mark (Akt I, St. 10–14; PC 2 02.12.): Brückenmarkt des Bundes der Brücke, Meter wie in welt_hohemark_bauen.py
		// Ysolde Farn, Kreismagierin des Bundes, an der Westseite der Brücke – Tore überall hin (Portalwächter-Netz)
		Network(PortalNpc(FVector(-30.f, 9.f, 0.f) * 100.f, 0.f,
			LOCTEXT("Ysolde", "Ysolde Farn"), LOCTEXT("YsoldeTitel", "Portalwächterin des Bundes"),
			TEXT("/Game/Blueprints/RetargetedCharacters/BP_Echo.BP_Echo_C"), false,
			TEXT("Falkenrast"), LOCTEXT("FalkenrastY", "Falkenrast"), TEXT("falkenrast"), FLinearColor(0.45f, 0.6f, 0.95f)), Map, nullptr);
		{
			const TCHAR* Echo = TEXT("/Game/Blueprints/RetargetedCharacters/BP_Echo.BP_Echo_C");
			const TCHAR* Twinblast = TEXT("/Game/Blueprints/RetargetedCharacters/BP_Twinblast.BP_Twinblast_C");
			const TCHAR* Kellan = TEXT("/Game/MetaHumans/Kellan/BP_Kellan.BP_Kellan_C");
			UWorld* W = GetWorld();
			APortalisNpc::SpawnAt(W, TEXT("halvard-esch"), FVector2D(-68.f, 30.f), 200.f, Kellan, EPortalisNpcSkin::Normal);          // Marktplatz am Brunnen
			APortalisNpc::SpawnAt(W, TEXT("gildenverwalter-jost"), FVector2D(-84.f, 41.f), -30.f, Twinblast, EPortalisNpcSkin::Normal);
			APortalisNpc::SpawnAt(W, TEXT("ottilie-brand"), FVector2D(-69.f, 45.f), 240.f, Echo, EPortalisNpcSkin::Normal);
			APortalisNpc::SpawnAt(W, TEXT("grete-hallmann"), FVector2D(-52.f, -11.f), 90.f, Echo, EPortalisNpcSkin::Normal);           // vor dem Gasthaus
			APortalisNpc::SpawnAt(W, TEXT("benno-griess"), FVector2D(-45.f, -12.f), 120.f, Kellan, EPortalisNpcSkin::Normal);
			APortalisNpc::SpawnAt(W, TEXT("lutz-wellbrink"), FVector2D(-4.f, 113.f), 0.f, Twinblast, EPortalisNpcSkin::Normal);         // Fährsteg
			APortalisNpc::SpawnAt(W, TEXT("hadrik-felsgrat"), FVector2D(79.f, 45.f), 200.f, Twinblast, EPortalisNpcSkin::Rhimen);       // Rhimen-Lager
			APortalisNpc::SpawnAt(W, TEXT("bodmar-russhand"), FVector2D(84.f, 48.f), 180.f, Twinblast, EPortalisNpcSkin::Rhimen);       // an der Schmiede
			APortalisNpc::SpawnAt(W, TEXT("temra-vom-salzpfad"), FVector2D(74.f, -42.f), 150.f, Echo, EPortalisNpcSkin::Ezhari);       // Ezhari-Zelt
			APortalisNpc::SpawnAt(W, TEXT("adela-von-harrwald"), FVector2D(-158.f, -7.f), 0.f, Echo, EPortalisNpcSkin::Normal);        // Wachposten am Westtor
		}
		// Leben auf dem Markt (immer): Bürger, Kinder, Krähen
		Camp(TEXT("buerger"), FVector2D(-75.f, 25.f), 4, 1800.f, true);
		Camp(TEXT("buergerin"), FVector2D(-60.f, 5.f), 4, 2500.f, true);
		Camp(TEXT("buergerin"), FVector2D(80.f, 0.f), 3, 2500.f, true);
		Camp(TEXT("stadtkind"), FVector2D(-80.f, 30.f), 3, 900.f, true);
		if (bMonsters)
		{
			// Lager nach content-data/spawns (Zone hohe-mark), auf die 2-km-Karte gelegt
			Camp(TEXT("schlickzange"), FVector2D(50.f, 220.f), 8, 1800.f);        // Ufer nördlich des Markts, St. 10
			Camp(TEXT("schlickzange"), FVector2D(-40.f, -420.f), 5, 1500.f);      // Ufer im Süden
			Camp(TEXT("rissbrut"), FVector2D(-62.f, -250.f), 10, 2200.f);         // Weidenufer, St. 11
			Camp(TEXT("huegelluchs"), FVector2D(720.f, 360.f), 6, 3000.f);        // Hügel im Osten, St. 11
			Camp(TEXT("huegelluchs"), FVector2D(-600.f, -250.f), 4, 3000.f);      // Hügel im Westen
			Camp(TEXT("graubaer"), FVector2D(-480.f, 640.f), 5, 2500.f);          // Falkenwehr-Ruine, St. 13
			Camp(TEXT("turmwaechter"), FVector2D(120.f, 745.f), 4, 1200.f);       // Nordwachturm, St. 13
			Camp(TEXT("turmwaechter"), FVector2D(200.f, -745.f), 4, 1200.f);      // Südwachturm
			Camp(TEXT("schmuggler"), FVector2D(580.f, -640.f), 8, 1600.f);        // vor der Zollfeste, St. 13
			Camp(TEXT("rothirsch"), FVector2D(-350.f, 250.f), 3, 4000.f);         // Wild in den Wäldchen
			Camp(TEXT("hirschkuh"), FVector2D(-300.f, 300.f), 4, 4000.f);
			Camp(TEXT("wildschwein"), FVector2D(400.f, 500.f), 4, 3000.f);
			Camp(TEXT("kraehe"), FVector2D(-120.f, 60.f), 4, 3000.f);
			// Dichter und näher (Thomas 05.12.): Lager 230–570 m vor dem Brückenmarkt an Straßen und Hainen
			Camp(TEXT("schlickzange"), FVector2D(20.f, -300.f), 5, 1500.f);       // Ostufer südlich des Markts, St. 10
			Camp(TEXT("rissbrut"), FVector2D(100.f, -380.f), 5, 2200.f);          // Weg zum Südwachturm, St. 11
			Camp(TEXT("huegelluchs"), FVector2D(350.f, 250.f), 4, 3000.f);        // Hügel nördlich der Oststraße, St. 11
			Camp(TEXT("huegelluchs"), FVector2D(-350.f, -200.f), 4, 3000.f);      // Hügel südlich der Weststraße
			Camp(TEXT("huegelluchs"), FVector2D(150.f, 400.f), 4, 3000.f);        // Weg zum Nordwachturm
			Camp(TEXT("wildschwein"), FVector2D(-300.f, 150.f), 4, 3000.f);       // Weg zur Ruine
			Camp(TEXT("wildschwein"), FVector2D(250.f, -200.f), 4, 3000.f);       // zwischen Oststraße und Zollweg
			Camp(TEXT("graubaer"), FVector2D(-380.f, 420.f), 3, 2500.f);          // Weg zur Falkenwehr, St. 13
			Camp(TEXT("schmuggler"), FVector2D(430.f, -380.f), 4, 1600.f);        // Zollweg, St. 13
			Camp(TEXT("kraehe"), FVector2D(200.f, 120.f), 3, 3000.f);
			Camp(TEXT("rothirsch"), FVector2D(-250.f, -120.f), 2, 4000.f);        // Wild vor dem Westtor
			Camp(TEXT("hirschkuh"), FVector2D(-220.f, -150.f), 3, 4000.f);
		}
	}
	else if (Map.EndsWith(TEXT("Zollfeste")))
	{
		// Dungeon der Hohen Mark (P2-44): Räume in Metern wie in welt_zollfeste_bauen.py; Decken ohne Kollision
		if (bMonsters)
		{
			Camp(TEXT("schmuggler"), FVector2D(0.f, 44.f), 6, 1000.f);           // Torhof
			Camp(TEXT("schmuggler"), FVector2D(46.f, 36.f), 2, 400.f);           // Wachen vor Marga
			Camp(TEXT("marga-russfinger"), FVector2D(56.f, 44.f), 1, 100.f);     // Lagerhalle, Boss 1
			Camp(TEXT("rissbrut"), FVector2D(0.f, 84.f), 6, 700.f);              // Staubgrube vorn
			Camp(TEXT("rissbrutmutter"), FVector2D(0.f, 100.f), 1, 100.f);       // Staubgrube, Boss 2
			Camp(TEXT("turmwaechter"), FVector2D(0.f, 138.f), 2, 600.f);         // vor dem Zollwächter
			Camp(TEXT("der-zollwaechter"), FVector2D(0.f, 154.f), 1, 100.f);     // Halle des Zollwächters, Endgegner
		}
	}
	else if (Map.EndsWith(TEXT("KalteKammer")))
	{
		// Erste Instanz (P2-18, PC 2): Räume in Metern wie in tools/editor-scripts/welt_kalte_kammer_bauen.py; Decken haben keine Kollision
		if (bMonsters)
		{
			Camp(TEXT("kammerfrost"), FVector2D(0.f, 46.f), 6, 1100.f);                     // Frosthalle
			Camp(TEXT("der-spaltenvater"), FVector2D(-54.f, 48.f), 1, 100.f);               // Schmelzgrotte, Boss 1
			Camp(TEXT("erwachter-raureifwaechter"), FVector2D(10.f, 88.f), 4, 600.f);       // Wachhalle: Die Erste Wache, Boss 2
			Camp(TEXT("kammerfrost"), FVector2D(10.f, 128.f), 4, 1300.f);                   // vor der Pforte
			Camp(TEXT("der-eingefrorene"), FVector2D(10.f, 152.f), 1, 100.f);               // Kammer der Pforte, Endgegner
		}
	}
	else if (Map.EndsWith(TEXT("Gruenschleier")))
	{
		// Lisan Blattkreis, Kreismagier der oberen Ebene (P2-15, PC 2) – öffnet das Tor nach Falkenrast; steht am Platz bei der Quelle
		Network(PortalNpc(Start + FVector(1400.f, 1600.f, 0.f), 220.f,
			LOCTEXT("Lisan", "Lisan Blattkreis"), LOCTEXT("LisanTitel", "Portalwächter der oberen Ebene"),
			TEXT("/Game/Blueprints/RetargetedCharacters/BP_Twinblast.BP_Twinblast_C"), false,
			TEXT("Falkenrast"), LOCTEXT("FalkenrastN", "Falkenrast"), TEXT("falkenrast"), FLinearColor(0.5f, 0.95f, 0.45f)), Map, nullptr);
		// Zweite Wächterin auf der Händlerlichtung am Pass (P2-41)
		Network(PortalNpc(FVector(788.f, 114.f, 0.f) * 100.f, 300.f,
			LOCTEXT("Ilwen", "Ilwen Moosring"), LOCTEXT("IlwenTitel", "Portalwächterin der Händlerlichtung"),
			TEXT("/Game/Blueprints/RetargetedCharacters/BP_Echo.BP_Echo_C"), false,
			TEXT("Falkenrast"), LOCTEXT("FalkenrastI", "Falkenrast"), TEXT("falkenrast"), FLinearColor(0.5f, 0.95f, 0.45f)), Map, TEXT("Haendlerlichtung"));
		// Figuren aus content-data/npcs (Zone lethwyn/gruenschleier)
		{
			const TCHAR* Quinn = TEXT("/Game/Blueprints/RetargetedCharacters/BP_Echo.BP_Echo_C");
			const TCHAR* Twinblast = TEXT("/Game/Blueprints/RetargetedCharacters/BP_Twinblast.BP_Twinblast_C");
			const TCHAR* Kellan = TEXT("/Game/MetaHumans/Kellan/BP_Kellan.BP_Kellan_C");
			UWorld* W = GetWorld();
			APortalisNpc::SpawnAt(W, TEXT("wurzelsprecher-tahren"), FVector2D(6.f, 12.f), -90.f, Twinblast, EPortalisNpcSkin::Velthari); // an der Quelle
			APortalisNpc::SpawnAt(W, TEXT("kerron-pilzhand"), FVector2D(-22.f, 24.f), -60.f, Twinblast, EPortalisNpcSkin::Velthari);      // Heiler am Platz
			APortalisNpc::SpawnAt(W, TEXT("aelin-moosweg"), FVector2D(-468.f, 12.f), 0.f, Quinn, EPortalisNpcSkin::Velthari);            // Lichtung der Blüten
			APortalisNpc::SpawnAt(W, TEXT("brom-hollerbach"), FVector2D(806.f, 94.f), 180.f, Kellan, EPortalisNpcSkin::Normal);          // Händlerlichtung
			APortalisNpc::SpawnAt(W, TEXT("faela-wasserlied"), FVector2D(285.f, 330.f), 60.f, Quinn, EPortalisNpcSkin::Velthari);        // unten am Wasserfall
			APortalisNpc::SpawnAt(W, TEXT("sirwen-rankengang"), FVector2D(470.f, -440.f), 220.f, Quinn, EPortalisNpcSkin::Velthari);     // Rand des Moors

			// Lebendige Waldstadt (P2-40, Thomas 01.12.: „Familien in Häusern, Kinder die spielen“): Bewohner auf den
			// Plätzen, die welt_gruenschleier_bauen.py als TargetPoint „Bewohnerplatz“ + Platzname in die Karte legt
			struct FResident { const TCHAR* Slot; const TCHAR* Id; bool bMale; };
			static const FResident Residents[] = {
				{TEXT("Gasthaus_Wirtin"), TEXT("rosalind-honigtau"), false}, {TEXT("Gasthaus_Bardin"), TEXT("lenja-blattsang"), false},
				{TEXT("Gasthaus_Gast"), TEXT("hollin-rindler"), true}, {TEXT("Platz_Erzaehlerin"), TEXT("wenna-moosbart"), false},
				{TEXT("Platz_Feenhueterin"), TEXT("tamsin-flimmerblatt"), false},
				{TEXT("Ringhaus_0_0"), TEXT("ilvar-laubwind"), true}, {TEXT("Ringhaus_0_1"), TEXT("maelis-laubwind"), false},
				{TEXT("Ringhaus_2_0"), TEXT("oren-tauglanz"), true}, {TEXT("Ringhaus_2_1"), TEXT("nyra-tauglanz"), false},
				{TEXT("Ringhaus_4_2"), TEXT("kael-zweigrufer"), true},
				{TEXT("Baumhaus_1"), TEXT("saya-morgentau"), false}, {TEXT("Baumhaus_4"), TEXT("bren-morgentau"), true},
				{TEXT("Haus_0"), TEXT("elda-sonnhain"), false}, {TEXT("Haus_1"), TEXT("tiro-sonnhain"), true},
				{TEXT("Haus_3"), TEXT("ylva-rindenruh"), false},
			};
			int32 Placed = 0;
			for (TActorIterator<AActor> It(W); It; ++It)
			{
				if (!It->ActorHasTag(TEXT("Bewohnerplatz")) || It->Tags.Num() < 2)
				{
					continue;
				}
				const FString Slot = It->Tags[1].ToString();
				for (const FResident& R : Residents)
				{
					if (Slot == R.Slot)
					{
						const FVector L = It->GetActorLocation();
						const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(-L.Y, -L.X));   // grob zur Stadtmitte
						APortalisNpc::SpawnAt(W, R.Id, FVector2D(L.X / 100.f, L.Y / 100.f), Yaw, R.bMale ? Twinblast : Quinn,
							EPortalisNpcSkin::Velthari, L.Z / 100.f);
						++Placed;
					}
				}
			}
			UE_LOG(LogPortalis, Display, TEXT("[Gebiet] Lethwyn: %d Bewohner in Häusern und auf dem Platz"), Placed);
		}
		// Leben in der Stadt (immer, auch ohne Monster): Leute, spielende Kinder, zahme Tiere – nur auf dem echten Boden
		Camp(TEXT("waldbewohner"), FVector2D(10.f, -10.f), 4, 2500.f, true);
		Camp(TEXT("waldbewohnerin"), FVector2D(-10.f, 10.f), 5, 2500.f, true);
		Camp(TEXT("waldbewohnerin"), FVector2D(0.f, 45.f), 2, 600.f, true);           // vor dem Gasthaus
		Camp(TEXT("velthari-kind"), FVector2D(0.f, -8.f), 4, 900.f, true);             // an der Quelle
		Camp(TEXT("sandkind"), FVector2D(9.2f, 20.2f), 2, 120.f, false);               // Sandkiste auf dem Spielplatz (02.12.)
		Camp(TEXT("sandjunge"), FVector2D(9.2f, 20.2f), 2, 120.f, false);
		Camp(TEXT("velthari-junge"), FVector2D(8.f, 4.f), 3, 900.f, true);
		Camp(TEXT("velthari-kind"), FVector2D(-55.f, 30.f), 2, 800.f, true);           // bei den Häusern
		Camp(TEXT("velthari-junge"), FVector2D(50.f, -35.f), 2, 800.f, true);
		Camp(TEXT("lichtreh"), FVector2D(-60.f, -70.f), 3, 2000.f, true);
		Camp(TEXT("moosfuchs"), FVector2D(70.f, 40.f), 2, 1500.f, true);
		Camp(TEXT("waldhirsch"), FVector2D(-80.f, 60.f), 2, 2000.f, true);
		if (bMonsters)
		{
			// Orte und Anzahl aus content-data/spawns (Meter, Mitte = Lethwyn); Stufen steigen mit der Entfernung
			Camp(TEXT("rindenkaefer"), FVector2D(150.f, -200.f), 5, 2500.f);               // Kronenwald, St. 1
			Camp(TEXT("rindenkaefer"), FVector2D(-180.f, 220.f), 5, 2500.f);
			Camp(TEXT("dornfuchs"), FVector2D(-440.f, 85.f), 4, 1800.f);                   // Rand der Lichtung, St. 3
			Camp(TEXT("dornfuchs"), FVector2D(-430.f, -80.f), 3, 1800.f);
			Camp(TEXT("welkling"), FVector2D(-520.f, -40.f), 5, 2000.f);                   // Lichtung der Blüten, St. 4
			Camp(TEXT("welkling"), FVector2D(-560.f, 30.f), 4, 1800.f);
			Camp(TEXT("leuchtschnecke"), FVector2D(-400.f, -600.f), 10, 3500.f);           // Pilzhain, St. 5
			Camp(TEXT("erwachter-moorgeist"), FVector2D(550.f, -500.f), 8, 5000.f);        // Moor, St. 6
			Camp(TEXT("steinwurzel"), FVector2D(300.f, 430.f), 5, 2000.f);                 // Wasserfall (oben), St. 8
			Camp(TEXT("steinwurzel"), FVector2D(-600.f, 600.f), 5, 2000.f);                // Verwurzelte Pforte, St. 8
			// Mehr Leben im Grünschleier (PC 2): Wild im Wald, Wildschweine am Moorrand, Krähen
			Camp(TEXT("rothirsch"), FVector2D(-260.f, -260.f), 3, 4000.f);                 // Wald Richtung Pilzhain
			Camp(TEXT("hirschkuh"), FVector2D(-300.f, -200.f), 4, 4000.f);
			Camp(TEXT("hirschkuh"), FVector2D(250.f, 150.f), 4, 3500.f);                    // Lichtungen am Fluss
			Camp(TEXT("wildschwein"), FVector2D(650.f, -150.f), 4, 3000.f);                 // Moorrand, St. 3
			Camp(TEXT("kraehe"), FVector2D(120.f, 320.f), 4, 2500.f);
			Camp(TEXT("dornfuchs"), FVector2D(-200.f, -450.f), 3, 2000.f);                 // Füchse am Weg zum Pilzhain, St. 3
			// Mehr Gegner (P2-43)
			Camp(TEXT("rindenkaefer"), FVector2D(220.f, 220.f), 5, 2500.f);                // Kronenwald Ost, St. 1
			Camp(TEXT("welkling"), FVector2D(-480.f, 90.f), 4, 1800.f);                    // Lichtung Nord, St. 4
			Camp(TEXT("leuchtschnecke"), FVector2D(-300.f, -680.f), 5, 2500.f);            // Pilzhain Süd, St. 5
			Camp(TEXT("erwachter-moorgeist"), FVector2D(640.f, -380.f), 4, 2500.f);        // Moor Nord, St. 6
			Camp(TEXT("steinwurzel"), FVector2D(-520.f, 480.f), 3, 1800.f);                // vor der Pforte, St. 8
			// Dichter und näher (Thomas 05.12.): Lager 200–550 m vor Lethwyn an den Wegen, nicht an Aelin, Faela und Sirwen
			Camp(TEXT("rindenkaefer"), FVector2D(-200.f, 60.f), 5, 2500.f);                // Weg zur Lichtung, St. 1
			Camp(TEXT("rindenkaefer"), FVector2D(200.f, -120.f), 5, 2500.f);               // zwischen Moorweg und Furtweg, St. 1
			Camp(TEXT("rindenkaefer"), FVector2D(60.f, -230.f), 4, 2000.f);                // südlich der Stadt, St. 1
			Camp(TEXT("kraehe"), FVector2D(-120.f, -200.f), 3, 2000.f);
			Camp(TEXT("dornfuchs"), FVector2D(-250.f, -200.f), 4, 2000.f);                 // Weg zum Pilzhain, St. 3
			Camp(TEXT("dornfuchs"), FVector2D(-220.f, 250.f), 3, 1800.f);                  // Weg zur Pforte, St. 3
			Camp(TEXT("wildschwein"), FVector2D(350.f, -260.f), 4, 2500.f);                // Moorweg, St. 3
			Camp(TEXT("wildschwein"), FVector2D(370.f, 110.f), 4, 2500.f);                 // Furtweg vor dem Fluss, St. 3
			Camp(TEXT("welkling"), FVector2D(-330.f, -60.f), 4, 1800.f);                   // vor der Lichtung, St. 4
			Camp(TEXT("welkling"), FVector2D(-250.f, 120.f), 3, 1800.f);                   // nördlich des Lichtungswegs, St. 4
			Camp(TEXT("leuchtschnecke"), FVector2D(-300.f, -430.f), 5, 2500.f);            // vor dem Pilzhain, St. 5
			Camp(TEXT("steinwurzel"), FVector2D(-380.f, 380.f), 3, 1800.f);                // Weg zur Pforte, St. 8
		}
	}

	else if (Map.EndsWith(TEXT("Gezeitenbucht")))
	{
		// Wasser-Startgebiet der Nerai (P2-24, PC 2): Meter wie in welt_gezeitenbucht_bauen.py, Mitte (0, 0) = Maelis.
		// Stege, Hauptplatz und Plattformen liegen auf 2,2 m – Figuren dort mit Bodenhöhe (sonst stehen sie im Wasser darunter).
		constexpr float Deck = 2.2f;
		// Lysara Gezeitenkreis, Kreismagierin am Ende des Hafenstegs – Tore überall hin (Portalwächter-Netz), zuerst nach Falkenrast
		// Blick 105° statt 126° (Stegrichtung): wer durch ein Tor ankommt, steht 6,5 m vor und 2,5 m rechts von ihr – so mitten auf dem Steg
		Network(PortalNpc(FVector(63.5f, -107.4f, 0.f) * 100.f, 105.f,
			LOCTEXT("Lysara", "Lysara Gezeitenkreis"), LOCTEXT("LysaraTitel", "Portalwächterin von Maelis"),
			TEXT("/Game/Blueprints/RetargetedCharacters/BP_Echo.BP_Echo_C"), false,
			TEXT("Falkenrast"), LOCTEXT("FalkenrastM", "Falkenrast"), TEXT("falkenrast"), FLinearColor(0.2f, 0.75f, 0.95f)), Map, nullptr);
		{
			const TCHAR* Echo = TEXT("/Game/Blueprints/RetargetedCharacters/BP_Echo.BP_Echo_C");
			const TCHAR* Twinblast = TEXT("/Game/Blueprints/RetargetedCharacters/BP_Twinblast.BP_Twinblast_C");
			const TCHAR* Kellan = TEXT("/Game/MetaHumans/Kellan/BP_Kellan.BP_Kellan_C");
			const EPortalisNpcSkin Nerai = EPortalisNpcSkin::Nerai;
			UWorld* W = GetWorld();
			// Questgeber
			APortalisNpc::SpawnAt(W, TEXT("gezeitenmutter-ysara"), FVector2D(0.f, -32.5f), 90.f, Echo, Nerai, Deck);        // Ältestensitz am Hauptplatz
			APortalisNpc::SpawnAt(W, TEXT("ruan-flutwind"), FVector2D(40.f, -75.5f), 126.f, Twinblast, Nerai, Deck);         // Hafenmeister am Anfang des Hafenstegs
			APortalisNpc::SpawnAt(W, TEXT("thalia-wellenlied"), FVector2D(73.5f, -107.5f), -54.f, Echo, Nerai, Deck);        // Fischerin auf dem Hafenkopf
			APortalisNpc::SpawnAt(W, TEXT("morven-tiefenruf"), FVector2D(-145.6f, -136.8f), 36.f, Kellan, Nerai);             // Leuchtturmwärter vor der Tür
			APortalisNpc::SpawnAt(W, TEXT("ondra-korallgrund"), FVector2D(296.f, 160.f), 200.f, Echo, Nerai);                // Schilfhütte im Delta
			// Gasthaus, Händler, Lehrer, Wachen im Strandviertel
			APortalisNpc::SpawnAt(W, TEXT("perla-muschelglanz"), FVector2D(-22.5f, 88.f), 0.f, Echo, Nerai);                 // vor dem Gasthaus „Zur Muschelschale“
			APortalisNpc::SpawnAt(W, TEXT("coralie-perlmutt"), FVector2D(38.8f, 86.2f), 190.f, Echo, Nerai);                  // Marktstand
			APortalisNpc::SpawnAt(W, TEXT("kai-gischtfeder"), FVector2D(20.9f, 96.0f), -67.f, Twinblast, Nerai);             // Fischstand
			APortalisNpc::SpawnAt(W, TEXT("thaleon-gezeitensang"), FVector2D(-40.f, 100.5f), -90.f, Kellan, Nerai);          // Lehrer Gezeitenwächter (Tank)
			APortalisNpc::SpawnAt(W, TEXT("maren-wellenbrecher"), FVector2D(-14.f, 100.5f), -90.f, Echo, Nerai);             // Lehrerin Wellenklinge (Nahkampf)
			APortalisNpc::SpawnAt(W, TEXT("nerys-tiefenblau"), FVector2D(14.f, 100.5f), -90.f, Echo, Nerai);                 // Lehrerin Flutrufer (Fernkampf)
			APortalisNpc::SpawnAt(W, TEXT("daelin-quellsang"), FVector2D(40.f, 100.5f), -90.f, Twinblast, Nerai);            // Lehrer Quellheiler (Heiler)
			APortalisNpc::SpawnAt(W, TEXT("korvin-riffschild"), FVector2D(3.f, 61.f), 90.f, Twinblast, Nerai);              // Wache am Tor zur Nordbrücke
			APortalisNpc::SpawnAt(W, TEXT("selka-strandhut"), FVector2D(10.f, 140.f), 90.f, Echo, Nerai);                    // Wache am Wachturm (Nordweg)

			// Bewohner in den Pfahlhäusern: Plätze legt welt_gezeitenbucht_bauen.py als TargetPoint „Bewohnerplatz“ + Platzname an
			struct FResident { const TCHAR* Slot; const TCHAR* Id; bool bMale; };
			static const FResident Residents[] = {
				{TEXT("Haus_Fischer"), TEXT("jorun-netzwurf"), true}, {TEXT("Haus_Fischerin"), TEXT("ilka-netzwurf"), false},
				{TEXT("Haus_Netzflickerin"), TEXT("wenna-knotenhand"), false}, {TEXT("Haus_Muschelsammler"), TEXT("pell-muschelfund"), true},
				{TEXT("Haus_Grossmutter"), TEXT("alva-sandlied"), false}, {TEXT("Haus_Bootsbauer"), TEXT("brom-kielholz"), true},
			};
			int32 Placed = 0;
			for (TActorIterator<AActor> It(W); It; ++It)
			{
				if (!It->ActorHasTag(TEXT("Bewohnerplatz")) || It->Tags.Num() < 2)
				{
					continue;
				}
				const FString Slot = It->Tags[1].ToString();
				for (const FResident& R : Residents)
				{
					if (Slot == R.Slot)
					{
						const FVector L = It->GetActorLocation();
						const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(-20.f * 100.f - L.Y, -L.X));   // grob zum Hauptplatz
						APortalisNpc::SpawnAt(W, R.Id, FVector2D(L.X / 100.f, L.Y / 100.f), Yaw, R.bMale ? Twinblast : Echo, Nerai, L.Z / 100.f);
						++Placed;
					}
				}
			}
			UE_LOG(LogPortalis, Display, TEXT("[Gebiet] Maelis: %d Bewohner vor ihren Pfahlhäusern"), Placed);
		}
		// Leben in der Stadt (immer): Möwen auf Strand und Stegen
		Camp(TEXT("moewe"), FVector2D(110.f, 88.f), 4, 2500.f, true);
		Camp(TEXT("moewe"), FVector2D(-70.f, 66.f), 3, 1500.f, true);
		Camp(TEXT("moewe"), FVector2D(40.f, -60.f), 3, 1200.f, false);   // auf dem Ringsteg
		if (bMonsters)
		{
			// Viele Lager 150–400 m vor Maelis, entlang der Wege und Ufer (Thomas 05.12.: „viel mehr Monster, nicht so weitläufig“).
			// Stufen steigen mit dem Weg: Strand → Lagune → Inseln/Tümpel → Delta → Grotte/Riff → Steinkreis
			Camp(TEXT("strandkrabbe"), FVector2D(130.f, 100.f), 5, 1500.f);        // Oststrand, St. 1
			Camp(TEXT("strandkrabbe"), FVector2D(190.f, 120.f), 5, 1500.f);        // Oststrand am Deltaweg
			Camp(TEXT("strandkrabbe"), FVector2D(240.f, 95.f), 4, 1500.f);         // vor dem Delta
			Camp(TEXT("strandkrabbe"), FVector2D(100.f, 130.f), 4, 1500.f);        // Dünen hinter dem Strand
			Camp(TEXT("strandkrabbe"), FVector2D(-135.f, 80.f), 5, 1500.f);        // Weststrand am Tümpelweg
			Camp(TEXT("riffhai"), FVector2D(150.f, -200.f), 4, 2200.f);            // Lagune Südost, St. 3
			Camp(TEXT("riffhai"), FVector2D(-90.f, -230.f), 4, 2200.f);            // Lagune Süd
			Camp(TEXT("riffhai"), FVector2D(250.f, -60.f), 4, 2200.f);             // Lagune Ost
			Camp(TEXT("riffhai"), FVector2D(-240.f, -110.f), 4, 2200.f);           // Lagune West
			Camp(TEXT("riffhai"), FVector2D(60.f, -250.f), 4, 2200.f);             // vor dem Hafen
			Camp(TEXT("riffhai"), FVector2D(-40.f, -180.f), 4, 1800.f);            // zwischen Hafen und Leuchtturm
			Camp(TEXT("gischtgeist"), FVector2D(-215.f, 75.f), 5, 1800.f);         // Gezeitentümpel, St. 4
			Camp(TEXT("gischtgeist"), FVector2D(-300.f, 112.f), 4, 1500.f);        // Felsband am Klippenfuß
			Camp(TEXT("gischtgeist"), FVector2D(-280.f, -250.f), 4, 1500.f);       // Felsinsel Südwest
			Camp(TEXT("gischtgeist"), FVector2D(190.f, -260.f), 4, 1500.f);        // Felsinsel Südost
			Camp(TEXT("gischtgeist"), FVector2D(330.f, -120.f), 3, 1200.f);        // Felsinsel Ost
			Camp(TEXT("gischtgeist"), FVector2D(-120.f, -200.f), 3, 1500.f);       // unter dem Leuchtturmfelsen
			Camp(TEXT("schlickkriecher"), FVector2D(320.f, 200.f), 5, 2000.f);     // Flussdelta, St. 5
			Camp(TEXT("schlickkriecher"), FVector2D(270.f, 140.f), 4, 1500.f);     // Westarm des Deltas
			Camp(TEXT("schlickkriecher"), FVector2D(250.f, 210.f), 4, 1500.f);     // Marsch am Deltaweg
			Camp(TEXT("tiefenrufer"), FVector2D(-380.f, 155.f), 3, 700.f);         // Grotte der Gezeiten, St. 6 (gut 400 m, Questort)
			Camp(TEXT("tiefenrufer"), FVector2D(-40.f, -380.f), 4, 1500.f);        // äußeres Riff Süd
			Camp(TEXT("tiefenrufer"), FVector2D(120.f, -370.f), 4, 1500.f);        // äußeres Riff Südost
			Camp(TEXT("tiefenrufer"), FVector2D(-160.f, -300.f), 3, 1500.f);       // Riff hinter dem Leuchtturm
			Camp(TEXT("gezeitenwaechter-golem"), FVector2D(-200.f, 330.f), 4, 1200.f);   // Steinkreis der Gezeiten, St. 8
			Camp(TEXT("gezeitenwaechter-golem"), FVector2D(-130.f, 370.f), 3, 1500.f);   // Hang hinter dem Steinkreis
			Camp(TEXT("gezeitenwaechter-golem"), FVector2D(-260.f, 280.f), 3, 1500.f);   // Weg zum Steinkreis
		}
	}

	// Stilvergleich der Tiermodelle (P2-26): -PortalisTierVergleich stellt je Modell ein Tier in eine Reihe 15 m vor den Start
	// (realistisch = Animal Variety Pack, Q… = Quaternius); Bild mit Tour-Aufnahme „V1_tiervergleich“
	if (FString(FCommandLine::Get()).Contains(TEXT("-PortalisTierVergleich")))
	{
		// -PortalisTierVergleich=fantasy: Greif, Drache, Barghest neben Wolf und Hirsch (Größe prüfen)
		FString Which;
		FParse::Value(FCommandLine::Get(), TEXT("PortalisTierVergleich="), Which);
		// -PortalisTierVergleich=teile: Wesen aus Teilen (E67) – je Bauart eins, echte Arten
		const bool bParts = Which == TEXT("teile");
		const TArray<const TCHAR*> Keys = Which == TEXT("fantasy")
			? TArray<const TCHAR*>{ TEXT("wolf"), TEXT("barghest"), TEXT("stag"), TEXT("griffon"), TEXT("dragon") }
			: bParts
			? TArray<const TCHAR*>{ TEXT("rindenkaefer"), TEXT("leuchtschnecke"), TEXT("felsling"), TEXT("junger-glutling"), TEXT("kammerfrost"), TEXT("welkling"), TEXT("schlickzange"), TEXT("erwachter-glutwaechter") }
			: TArray<const TCHAR*>{ TEXT("wolf"), TEXT("qwolf"), TEXT("fox"), TEXT("qfox"), TEXT("stag"), TEXT("qstag"), TEXT("doe"), TEXT("qdeer"), TEXT("pig"), TEXT("qbull"), TEXT("qhusky") };
		const float Gap = Which == TEXT("fantasy") ? 600.f : bParts ? 230.f : 320.f;
		for (int32 i = 0; i < Keys.Num(); ++i)
		{
			const FVector P = Start + FVector((i - (Keys.Num() - 1) * 0.5f) * Gap, Which == TEXT("fantasy") ? 2200.f : bParts ? 850.f : 1500.f, 0.f);
			Camp(bParts ? FName(Keys[i]) : FName(FString(TEXT("tier-")) + Keys[i]), FVector2D(P.X / 100.f, P.Y / 100.f), 1, 0.f);
		}
	}
}

#undef LOCTEXT_NAMESPACE
