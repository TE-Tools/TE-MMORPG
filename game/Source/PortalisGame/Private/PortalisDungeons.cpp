#include "PortalisDungeons.h"
#include "PortalisCharacters.h"
#include "PortalisCombat.h"
#include "PortalisLog.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Dom/JsonObject.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PortalisDungeons"

FName UPortalisDungeonSubsystem::Difficulty = TEXT("normal");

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
		const TCHAR* DungeonId;   // content-data/dungeons/<id>.json
	};

	const TArray<FInstance>& Instances()
	{
		static const TArray<FInstance> I = {
			// Erste Instanz (P2-18): Eingeschlossene Pforte im Frostkamm/Windkamm → Die Kalte Kammer
			{ TEXT("Frostkamm"), FVector2D(250.f, 797.f), FVector2D(250.f, 762.f), TEXT("KalteKammer"), { FVector2D(0.f, -8.5f), FVector2D(10.f, 163.f) }, TEXT("kalte-kammer") },
			// Die Zollfeste (P2-44): Tor in der Festungsfront in der Hohen Mark → Dungeon; Ausgang an der Eingangshalle oder hinter dem Zollwächter
			{ TEXT("HoheMark"), FVector2D(601.5f, -640.f), FVector2D(588.f, -640.f), TEXT("Zollfeste"), { FVector2D(0.f, -7.5f), FVector2D(0.f, 168.5f) }, TEXT("zollfeste") },
		};
		return I;
	}

	// Merkt sich über den Kartenwechsel hinweg, vor welchem Tor man beim Verlassen ankommt (Einzelspieler-Prototyp)
	FString GArriveOutsideOf;

	/** Name und Schwierigkeiten aus content-data/dungeons/<id>.json. */
	bool ReadDungeon(const TCHAR* Id, FString& OutName, TArray<FString>& OutDifficulties)
	{
		FString Json;
		const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../content-data/dungeons") / (FString(Id) + TEXT(".json")));
		TSharedPtr<FJsonObject> Obj;
		if (!FFileHelper::LoadFileToString(Json, *File) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Obj) || !Obj.IsValid())
		{
			return false;
		}
		OutName = Obj->GetStringField(TEXT("name"));
		const TArray<TSharedPtr<FJsonValue>>* D = nullptr;
		if (Obj->TryGetArrayField(TEXT("difficulties"), D))
		{
			for (const TSharedPtr<FJsonValue>& V : *D)
			{
				OutDifficulties.Add(V->AsString());
			}
		}
		return true;
	}

	const FSlateBrush* WhiteRound(float Radius)
	{
		static TMap<int32, TSharedPtr<FSlateRoundedBoxBrush>> Cache;
		TSharedPtr<FSlateRoundedBoxBrush>& B = Cache.FindOrAdd(FMath::RoundToInt(Radius));
		if (!B.IsValid())
		{
			B = MakeShared<FSlateRoundedBoxBrush>(FLinearColor::White, Radius);
		}
		return B.Get();
	}
}

FName UPortalisDungeonSubsystem::DungeonIdOf(const UWorld* World)
{
	if (!World)
	{
		return NAME_None;
	}
	const FString Map = World->GetMapName();
	for (const FInstance& I : Instances())
	{
		if (Map.EndsWith(I.Inside))
		{
			return I.DungeonId;
		}
	}
	return NAME_None;
}

bool UPortalisDungeonSubsystem::IsHeroic(const UWorld* World)
{
	static const bool bTestHeroic = FParse::Param(FCommandLine::Get(), TEXT("PortalisHeroisch"));   // Test: Karte direkt heroisch laden
	return (Difficulty == TEXT("heroisch") || bTestHeroic) && !DungeonIdOf(World).IsNone();
}

void UPortalisDungeonSubsystem::Deinitialize()
{
	CloseChoice();
	Super::Deinitialize();
}

void UPortalisDungeonSubsystem::CloseChoice()
{
	if (ChoiceWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(ChoiceWidget.ToSharedRef());
	}
	ChoiceWidget.Reset();
	ChoiceFor.Reset();
}

void UPortalisDungeonSubsystem::ShowChoice(const TCHAR* Inside, const FString& DungeonName)
{
	if (ChoiceWidget.IsValid() || !GEngine || !GEngine->GameViewport)
	{
		return;
	}
	ChoiceFor = Inside;
	TWeakObjectPtr<UPortalisDungeonSubsystem> Weak(this);
	const FString Map = Inside;
	auto Button = [Weak, Map](const FText& Label, const FText& Sub, FName Diff, const FLinearColor& Tint)
	{
		return SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.OnClicked_Lambda([Weak, Map, Diff]()
			{
				if (UPortalisDungeonSubsystem* S = Weak.Get())
				{
					if (Diff.IsNone())
					{
						S->ChoiceDeclined = Map;   // erst nach Weggehen wieder fragen
						S->CloseChoice();
					}
					else
					{
						Difficulty = Diff;
						UE_LOG(LogPortalis, Display, TEXT("[Instanz] Schwierigkeit %s gewählt"), *Diff.ToString());
						S->CloseChoice();
						S->Travel(*Map, false);
					}
				}
				return FReply::Handled();
			})
			[
				SNew(SBorder).BorderImage(WhiteRound(6.f)).BorderBackgroundColor(Tint).Padding(FMargin(14, 8))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[ SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).ColorAndOpacity(FLinearColor(1.f, 0.93f, 0.78f)).Text(Label) ]
					+ SVerticalBox::Slot().AutoHeight()
					[ SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 10)).ColorAndOpacity(FLinearColor(0.85f, 0.8f, 0.7f)).AutoWrapText(true).Text(Sub) ]
				]
			];
	};
	SAssignNew(ChoiceWidget, SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
	[
		SNew(SBox).WidthOverride(380.f)
		[
			SNew(SBorder).BorderImage(WhiteRound(10.f)).BorderBackgroundColor(FLinearColor(0.09f, 0.07f, 0.05f, 0.94f)).Padding(16)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
				[ SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 18)).ColorAndOpacity(FLinearColor(0.95f, 0.78f, 0.38f)).Text(FText::FromString(DungeonName)) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)
				[ SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 11)).ColorAndOpacity(FLinearColor(0.85f, 0.8f, 0.7f)).Text(LOCTEXT("Waehle", "Schwierigkeit wählen:")) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 3)
				[ Button(LOCTEXT("Normal", "Normal"), LOCTEXT("NormalText", "Für den ersten Besuch."), TEXT("normal"), FLinearColor(0.22f, 0.3f, 0.2f, 1.f)) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 3)
				[ Button(LOCTEXT("Heroisch", "Heroisch"), LOCTEXT("HeroischText", "Stärkere Gegner (+60 % Leben, +35 % Schaden), zusätzliche Bossmechaniken, bessere Beute."), TEXT("heroisch"), FLinearColor(0.42f, 0.16f, 0.12f, 1.f)) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
				[ Button(LOCTEXT("Abbrechen", "Abbrechen"), FText::GetEmpty(), NAME_None, FLinearColor(0.2f, 0.18f, 0.16f, 1.f)) ]
			]
		]
	];
	GEngine->GameViewport->AddViewportWidgetContent(ChoiceWidget.ToSharedRef(), 50);
	UE_LOG(LogPortalis, Display, TEXT("[Instanz] Auswahl Schwierigkeit für %s"), *DungeonName);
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
			if (D > 10.f)
			{
				// weggegangen: Fenster zu, beim nächsten Mal wieder fragen
				if (ChoiceFor == I.Inside) { CloseChoice(); }
				if (ChoiceDeclined == I.Inside) { ChoiceDeclined.Reset(); }
			}
			if (bArmed && D < 6.f && GArriveOutsideOf.IsEmpty())
			{
				FString Name;
				TArray<FString> Diffs;
				const bool bChoice = ReadDungeon(I.DungeonId, Name, Diffs) && Diffs.Contains(TEXT("heroisch"));
				// Test: -PortalisHeroisch wählt ohne Fenster „heroisch“; -PortalisAuswahlBild zeigt erst 2 s das Fenster (Bildschirmfoto)
				static double ShotAt = -1.0;
				if (bTest && bChoice && FParse::Param(FCommandLine::Get(), TEXT("PortalisAuswahlBild")) && ShotAt < 0.0)
				{
					ShowChoice(I.Inside, Name);
					ShotAt = Now + 2.0;
					return;
				}
				static bool bShot = false;
				if (ShotAt > 0.0 && Now < ShotAt)
				{
					if (Now > ShotAt - 1.0 && !bShot)
					{
						bShot = true;
						FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Rundgang/Screenshots/instanz_auswahl.png"), true, false);   // mit Oberfläche
					}
					return;
				}
				CloseChoice();
				if (bTest || !bChoice)
				{
					Difficulty = bChoice && FParse::Param(FCommandLine::Get(), TEXT("PortalisHeroisch")) ? FName(TEXT("heroisch")) : FName(TEXT("normal"));
					Travel(I.Inside, false);
				}
				else if (ChoiceDeclined != I.Inside)
				{
					ShowChoice(I.Inside, Name);
				}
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

#undef LOCTEXT_NAMESPACE
