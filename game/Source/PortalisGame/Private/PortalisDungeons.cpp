#include "PortalisDungeons.h"
#include "PortalisCharacters.h"
#include "PortalisCombat.h"
#include "PortalisLog.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"

namespace
{
	/** Ein Dungeon: Eingang draußen (Karte, Tor, Ankunftspunkt beim Verlassen) und Ausgänge drinnen (Meter). */
	struct FInstance
	{
		const TCHAR* Outside;
		FVector2D Gate;
		FVector2D Arrival;
		const TCHAR* Inside;
		TArray<FVector2D> Exits;
	};

	const TArray<FInstance>& Instances()
	{
		static const TArray<FInstance> I = {
			// Erste Instanz (P2-18): Eingeschlossene Pforte im Frostkamm/Windkamm → Die Kalte Kammer
			{ TEXT("Frostkamm"), FVector2D(250.f, 797.f), FVector2D(250.f, 762.f), TEXT("KalteKammer"), { FVector2D(0.f, -8.5f), FVector2D(10.f, 163.f) } },
			// Die Zollfeste (P2-44): Tor in der Festungsfront in der Hohen Mark → Dungeon; Ausgang an der Eingangshalle oder hinter dem Zollwächter
			{ TEXT("HoheMark"), FVector2D(601.5f, -640.f), FVector2D(588.f, -640.f), TEXT("Zollfeste"), { FVector2D(0.f, -7.5f), FVector2D(0.f, 168.5f) } },
		};
		return I;
	}

	// Merkt sich über den Kartenwechsel hinweg, vor welchem Tor man beim Verlassen ankommt (Einzelspieler-Prototyp)
	FString GArriveOutsideOf;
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
	if (!bArriveAtGate)
	{
		GArriveOutsideOf.Reset();
	}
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
	UPortalisCombatSubsystem* Combat = World->GetSubsystem<UPortalisCombatSubsystem>();

	// Testlauf (-PortalisInstanzTest[=Dungeon]): einmal hinein und wieder hinaus, Ergebnis im Protokoll
	static int32 TestStage = 0;
	FString TestTarget = TEXT("KalteKammer");
	const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("PortalisInstanzTest")) || FParse::Value(FCommandLine::Get(), TEXT("PortalisInstanzTest="), TestTarget);
	FParse::Value(FCommandLine::Get(), TEXT("PortalisInstanzTest="), TestTarget);

	for (const FInstance& I : Instances())
	{
		if (Map.EndsWith(I.Outside))
		{
			if (bTest && Combat && TestStage == 0 && TestTarget == I.Inside && Now - Started > 6.0)
			{
				TestStage = 1;
				UE_LOG(LogPortalis, Display, TEXT("[Instanz] Test: zum Eingang von %s"), I.Inside);
				Combat->TeleportToMeters(I.Gate.X - 3.f, I.Gate.Y);
				return;
			}
			if (GArriveOutsideOf == I.Inside && Now - Started > 0.6)
			{
				GArriveOutsideOf.Reset();
				if (Combat)
				{
					Combat->TeleportToMeters(I.Arrival.X, I.Arrival.Y);
					UE_LOG(LogPortalis, Display, TEXT("[Instanz] zurück vor dem Eingang von %s"), I.Inside);
				}
				return;
			}
			const float D = FVector2D::Distance(Me, I.Gate);
			bArmed |= D > 20.f;
			if (bArmed && D < 6.f && GArriveOutsideOf.IsEmpty())
			{
				Travel(I.Inside, false);
				return;
			}
		}
		else if (Map.EndsWith(I.Inside))
		{
			if (bTest && Combat && TestStage == 1 && Now - Started > 6.0)
			{
				TestStage = 2;
				UE_LOG(LogPortalis, Display, TEXT("[Instanz] Test: in %s angekommen, gehe zum Ausgang"), I.Inside);
				bArmed = true;
				Combat->TeleportToMeters(I.Exits[0].X, I.Exits[0].Y + 1.f);
				return;
			}
			float D = 1e9f;
			for (const FVector2D& E : I.Exits)
			{
				D = FMath::Min(D, FVector2D::Distance(Me, E));
			}
			bArmed |= D > 8.f && Now - Started > 1.0;
			if (bArmed && D < 3.f)
			{
				GArriveOutsideOf = I.Inside;
				Travel(I.Outside, true);
				return;
			}
		}
	}
}
