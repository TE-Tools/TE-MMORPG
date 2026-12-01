#include "PortalisDungeons.h"
#include "PortalisCharacters.h"
#include "PortalisCombat.h"
#include "PortalisLog.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	// Merkt sich über den Kartenwechsel hinweg, dass man aus der Instanz kommt (Einzelspieler-Prototyp)
	bool GArriveAtFrostGate = false;

	const FVector2D FrostGate(250.f, 797.f);          // Eingeschlossene Pforte im Frostkamm (m)
	const FVector2D FrostGateArrival(250.f, 762.f);   // dort steht man nach dem Verlassen der Kammer
	const FVector2D ChamberExit(0.f, -8.5f);          // Portal in der Eingangshalle der Kalten Kammer (m)
	const FVector2D ChamberGate(10.f, 163.f);         // Pforte hinter dem Eingefrorenen
}

bool UPortalisDungeonSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && !PortalisCharacters::IsMenuWorld(World) && Super::ShouldCreateSubsystem(Outer);
}

TStatId UPortalisDungeonSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UPortalisDungeonSubsystem, STATGROUP_Tickables);
}

void UPortalisDungeonSubsystem::Travel(const TCHAR* Map, bool bArriveAtGate)
{
	bTravelling = true;
	GArriveAtFrostGate = bArriveAtGate;
	UE_LOG(LogPortalis, Display, TEXT("[Instanz] Reise nach %s"), Map);
	UGameplayStatics::OpenLevel(GetWorld(), FName(Map));
}

void UPortalisDungeonSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* World = GetWorld();
	if (bTravelling || !World || !World->HasBegunPlay())
	{
		return;
	}
	const APlayerController* PC = World->GetFirstPlayerController();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!Pawn)
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	if (Started < 0.0)
	{
		Started = Now;
	}
	const FString Map = World->GetMapName();
	const FVector2D Me(Pawn->GetActorLocation().X / 100.f, Pawn->GetActorLocation().Y / 100.f);

	// Testlauf (Startparameter -PortalisInstanzTest): einmal hinein und wieder hinaus, Ergebnis im Protokoll
	static int32 TestStage = 0;
	if (FParse::Param(FCommandLine::Get(), TEXT("PortalisInstanzTest")) && Now - Started > 6.0)
	{
		UPortalisCombatSubsystem* Combat = World->GetSubsystem<UPortalisCombatSubsystem>();
		if (Combat && TestStage == 0 && Map.EndsWith(TEXT("Frostkamm")))
		{
			TestStage = 1;
			UE_LOG(LogPortalis, Display, TEXT("[Instanz] Test: zur Eingeschlossenen Pforte"));
			Combat->TeleportToMeters(FrostGate.X, FrostGate.Y - 4.f);
			return;
		}
		if (Combat && TestStage == 1 && Map.EndsWith(TEXT("KalteKammer")))
		{
			TestStage = 2;
			UE_LOG(LogPortalis, Display, TEXT("[Instanz] Test: in der Kalten Kammer angekommen, gehe zum Ausgang"));
			bArmed = true;
			Combat->TeleportToMeters(ChamberExit.X, ChamberExit.Y + 1.f);
			return;
		}
	}

	if (Map.EndsWith(TEXT("Frostkamm")))
	{
		if (GArriveAtFrostGate && Now - Started > 0.6)
		{
			GArriveAtFrostGate = false;
			if (UPortalisCombatSubsystem* Combat = World->GetSubsystem<UPortalisCombatSubsystem>())
			{
				Combat->TeleportToMeters(FrostGateArrival.X, FrostGateArrival.Y);
				UE_LOG(LogPortalis, Display, TEXT("[Instanz] zurück an der Eingeschlossenen Pforte"));
			}
			return;
		}
		const float D = FVector2D::Distance(Me, FrostGate);
		bArmed |= D > 20.f;
		if (bArmed && D < 7.f && !GArriveAtFrostGate)
		{
			Travel(TEXT("KalteKammer"), false);
		}
	}
	else if (Map.EndsWith(TEXT("KalteKammer")))
	{
		const float D = FMath::Min(FVector2D::Distance(Me, ChamberExit), FVector2D::Distance(Me, ChamberGate));
		bArmed |= D > 8.f && Now - Started > 1.0;
		if (bArmed && D < 3.f)
		{
			Travel(TEXT("Frostkamm"), true);
		}
	}
}
