#include "PortalisQuestUi.h"
#include "PortalisCharacters.h"
#include "PortalisCombat.h"
#include "PortalisMonster.h"
#include "PortalisNpc.h"
#include "PortalisLog.h"
#include "PortalisQuests.h"
#include "PortalisUnit.h"
#include "PortalisWindows.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PortalisQuestUi"

bool UPortalisQuestUiSubsystem::bBookOpen = false;
bool UPortalisQuestUiSubsystem::bTalkOpen = false;

namespace
{
	// Farben wie die Fenster von PC 1 (PortalisWindows.cpp), damit alles aus einem Guss wirkt
	// Heller, bunter Stil wie die Fenster von PC 1 (docs/design/UI-STIL.md, T-6): warm-bronze, halbdurchsichtig, Goldrand
	const FLinearColor Fill(0.227f, 0.173f, 0.118f, 0.85f);
	const FLinearColor Edge(0.94f, 0.77f, 0.39f, 1.f);
	const FLinearColor Gold(1.f, 0.863f, 0.51f);
	const FLinearColor Light(0.96f, 0.933f, 0.87f);
	const FLinearColor Dim(0.784f, 0.725f, 0.627f);
	const FLinearColor Green(0.55f, 0.95f, 0.45f);
	const FLinearColor Yellow(1.f, 0.86f, 0.2f);

	const FSlateBrush* Round(const FLinearColor& F, float R, const FLinearColor& O = FLinearColor::Transparent, float W = 0.f)
	{
		static TArray<TSharedPtr<FSlateRoundedBoxBrush>> Keep;
		Keep.Add(MakeShared<FSlateRoundedBoxBrush>(F, R, O, W));
		return Keep.Last().Get();
	}

	FSlateFontInfo Font(int32 Size, bool bBold = true)
	{
		FSlateFontInfo Fo = FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size);
		Fo.OutlineSettings.OutlineSize = 1;
		Fo.OutlineSettings.OutlineColor = FLinearColor(0, 0, 0, 0.85f);
		return Fo;
	}

	/** Titelschrift Cinzel (OFL, Content/Slate/Schrift/Cinzel.ttf) wie bei PC 1; ohne Datei die Standardschrift. */
	FSlateFontInfo TitleFont(int32 Size)
	{
		static const FString Path = FPaths::ProjectContentDir() / TEXT("Slate/Schrift/Cinzel.ttf");
		FSlateFontInfo F = FPaths::FileExists(Path) ? FSlateFontInfo(Path, Size) : FCoreStyle::GetDefaultFontStyle("Bold", Size);
		F.OutlineSettings.OutlineSize = 1;
		F.OutlineSettings.OutlineColor = FLinearColor(0.f, 0.f, 0.f, 0.85f);
		return F;
	}

	TSharedRef<SWidget> Txt(const FText& T, int32 Size, const FLinearColor& C, bool bBold = true)
	{
		return SNew(STextBlock).Font(Font(Size, bBold)).ColorAndOpacity(C).Text(T).AutoWrapText(true);
	}

	TSharedRef<SWidget> Button(const FText& Label, TFunction<void()> OnClick, const FLinearColor& Color = Light)
	{
		return SNew(SButton).ContentPadding(FMargin(14, 5)).HAlign(HAlign_Center)
			.OnClicked_Lambda([OnClick]() { OnClick(); return FReply::Handled(); })
			[ Txt(Label, 12, Color) ];
	}

	TSharedRef<SWidget> Window(const FText& Title, const FText& Key, TFunction<void()> Close, TSharedRef<SWidget> Body)
	{
		return SNew(SBorder).BorderImage(Round(Fill, 10.f, Edge, 2.f)).Padding(12.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(2, 0, 2, 10)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ SNew(STextBlock).Font(TitleFont(18)).ColorAndOpacity(Gold).Text(Title) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 10, 0)[ Txt(Key, 10, Dim, false) ]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SButton).ContentPadding(FMargin(8, 2)).OnClicked_Lambda([Close]() { Close(); return FReply::Handled(); })
						[ Txt(FText::FromString(TEXT("×")), 13, Light) ]
					]
				]
				+ SVerticalBox::Slot().FillHeight(1.f)[ Body ]
			];
	}

	FString Simplify(FString S)
	{
		for (const TCHAR* P : { TEXT("Die "), TEXT("Der "), TEXT("Das ") })
		{
			S.RemoveFromStart(P);
		}
		return S.ToLower();
	}

	TWeakObjectPtr<UPortalisQuestUiSubsystem> GUi;

	FAutoConsoleCommandWithWorldAndArgs CmdQuestTest(TEXT("portalis.QuestTest"),
		TEXT("Questsystem testen: 1 Gespräch mit Silja (Angebot), 2 annehmen + Ziele teilweise, 3 Questbuch, 4 fertig + Abgabe-Fenster, 5 abschließen"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UPortalisQuestUiSubsystem* Ui = World ? World->GetSubsystem<UPortalisQuestUiSubsystem>() : nullptr)
			{
				Ui->RunTest(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 1);
			}
		}));
	FAutoConsoleCommandWithWorldAndArgs CmdQuest(TEXT("portalis.Quest"),
		TEXT("portalis.Quest annehmen|fertig|abbrechen <id>, portalis.Quest toeten <art> [n], portalis.Quest sprechen <figur>, portalis.Quest liste"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UPortalisQuestSubsystem* Q = World && World->GetGameInstance() ? World->GetGameInstance()->GetSubsystem<UPortalisQuestSubsystem>() : nullptr;
			if (!Q || Args.Num() == 0)
			{
				return;
			}
			const FName Id = Args.Num() > 1 ? FName(*Args[1]) : NAME_None;
			if (Args[0] == TEXT("annehmen")) { Q->Accept(Id); }
			else if (Args[0] == TEXT("fertig")) { Q->Complete(Id, World); }
			else if (Args[0] == TEXT("abbrechen")) { Q->Abandon(Id); }
			else if (Args[0] == TEXT("sprechen")) { Q->OnTalk(Id); }
			else if (Args[0] == TEXT("toeten"))
			{
				for (int32 i = 0; i < (Args.Num() > 2 ? FCString::Atoi(*Args[2]) : 1); ++i) { Q->OnKill(Id); }
			}
			else if (Args[0] == TEXT("liste"))
			{
				for (const TPair<FName, FPortalisQuestState>& P : Q->GetActive())
				{
					UE_LOG(LogPortalis, Display, TEXT("[Quests] aktiv: %s %s"), *P.Key.ToString(), Q->IsComplete(P.Key) ? TEXT("(fertig)") : TEXT(""));
				}
			}
		}));
}

bool UPortalisQuestUiSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && !PortalisCharacters::IsMenuWorld(World) && Super::ShouldCreateSubsystem(Outer);
}

UPortalisQuestSubsystem* UPortalisQuestUiSubsystem::Quests() const
{
	const UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UPortalisQuestSubsystem>() : nullptr;
}

int32 UPortalisQuestUiSubsystem::PlayerLevel() const
{
	const UPortalisCombatSubsystem* C = GetWorld() ? GetWorld()->GetSubsystem<UPortalisCombatSubsystem>() : nullptr;
	const UPortalisUnitComponent* U = C ? C->GetPlayerUnit() : nullptr;
	return U ? U->Level : 1;
}

void UPortalisQuestUiSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	GUi = this;
	bBookOpen = bTalkOpen = false;
	UPortalisQuestSubsystem* Q = Quests();
	UGameViewportClient* Viewport = InWorld.GetGameViewport();
	if (!Q || !Viewport)
	{
		return;
	}
	Q->LoadState();
	FString Fokus;
	GConfig->GetString(*PortalisCharacters::Section(), TEXT("QuestFokus"), Fokus, GGameUserSettingsIni);
	FocusQuest = Fokus.IsEmpty() ? NAME_None : FName(*Fokus);
	TWeakObjectPtr<UPortalisQuestUiSubsystem> Weak(this);
	Q->Notify = [Weak](const FText& T) { if (Weak.IsValid()) { Weak->Toast(T); } };
	ChangedHandle = Q->OnChanged.AddWeakLambda(this, [this]() { RebuildAll(); });
	UPortalisWindowsSubsystem::QuestLogToggle = []() { bBookOpen = !bBookOpen; };
	UPortalisWindowsSubsystem::QuestLogIsOpen = []() { return bBookOpen; };
	LoadPlaces();

	Root = SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0, 300, 24, 0)[ BuildTracker() ]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[ BuildBook() ]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0, 0, 0, 80)[ BuildTalk() ]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 120, 0, 0)
		[
			SNew(STextBlock).Font(Font(16)).ColorAndOpacity(Yellow)
			.Text_Lambda([this]() { return ToastText; })
			.Visibility_Lambda([this]() { return GetWorld() && GetWorld()->GetTimeSeconds() < ToastUntil ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		];
	Viewport->AddViewportWidgetContent(Root.ToSharedRef(), 21);
	RebuildAll();

	if (FParse::Param(FCommandLine::Get(), TEXT("PortalisQuestTest")))
	{
		RunTest(1);
	}
}

void UPortalisQuestUiSubsystem::Deinitialize()
{
	if (UPortalisQuestSubsystem* Q = Quests())
	{
		Q->OnChanged.Remove(ChangedHandle);
		Q->Notify = nullptr;
	}
	UPortalisWindowsSubsystem::QuestLogToggle = nullptr;
	UPortalisWindowsSubsystem::QuestLogIsOpen = nullptr;
	if (Root.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
	{
		GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Root.ToSharedRef());
	}
	Root.Reset();
	Super::Deinitialize();
}

bool UPortalisQuestUiSubsystem::CloseAny()
{
	if (bTalkOpen) { bTalkOpen = false; return true; }
	if (bBookOpen) { bBookOpen = false; return true; }
	return false;
}

void UPortalisQuestUiSubsystem::Toast(const FText& Text)
{
	ToastText = Text;
	ToastUntil = GetWorld() ? GetWorld()->GetTimeSeconds() + 4.0 : 0.0;
}

void UPortalisQuestUiSubsystem::Tick(float DeltaSeconds)
{
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (PC && PC->WasInputKeyJustPressed(EKeys::L))
	{
		bBookOpen = !bBookOpen;
	}
	if (World && World->GetTimeSeconds() >= NextPlaceCheck)
	{
		NextPlaceCheck = World->GetTimeSeconds() + 0.5;
		CheckPlaces();
	}
	if (World && World->GetTimeSeconds() >= NextFocusUpdate)
	{
		NextFocusUpdate = World->GetTimeSeconds() + 0.5;
		UpdateFocusTarget();
	}
}

// ---------------------------------------------------------------------------------------------
// Orte für „erreichen“
// ---------------------------------------------------------------------------------------------

void UPortalisQuestUiSubsystem::LoadPlaces()
{
	Places.Reset();
	Zones.Reset();
	const FString Map = GetWorld()->GetMapName();
	FString MapFile;
	struct FMapZones { const TCHAR* Map; const TCHAR* File; TArray<const TCHAR*> Zones; };
	const FMapZones All[] = {
		{ TEXT("Frostkamm"), TEXT("frostkamm"), { TEXT("frostkamm"), TEXT("velmhir") } },
		{ TEXT("Gruenschleier"), TEXT("gruenschleier"), { TEXT("gruenschleier"), TEXT("lethwyn") } },
		{ TEXT("Glutkessel"), TEXT("glutkessel"), { TEXT("glutkessel"), TEXT("asharra") } },
		{ TEXT("Falkenrast"), TEXT("falkenrast"), { TEXT("falkenrast"), TEXT("graufichtenwald") } },
		{ TEXT("HoheMark"), TEXT("hohemark"), { TEXT("hohe-mark") } },
		{ TEXT("Gezeitenbucht"), TEXT("gezeitenbucht"), { TEXT("gezeitenbucht"), TEXT("maelis") } },
	};
	for (const FMapZones& M : All)
	{
		if (Map.EndsWith(M.Map))
		{
			MapFile = M.File;
			for (const TCHAR* Z : M.Zones) { Zones.Add(FName(Z)); }
		}
	}
	if (MapFile.IsEmpty())
	{
		return;
	}
	// Orte der Gebietskarte (P2-16) – gelten für alle Zonen dieser Karte
	FString Text;
	TSharedPtr<FJsonObject> O;
	if (FFileHelper::LoadFileToString(Text, *(FPaths::ProjectContentDir() / TEXT("Slate/Karte") / (MapFile + TEXT(".json"))))
		&& FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), O) && O.IsValid())
	{
		const TArray<TSharedPtr<FJsonValue>>* Orte = nullptr;
		if (O->TryGetArrayField(TEXT("orte"), Orte))
		{
			for (const TSharedPtr<FJsonValue>& V : *Orte)
			{
				const TSharedPtr<FJsonObject> P = V->AsObject();
				FPlace Pl;
				Pl.Name = P->GetStringField(TEXT("name"));
				Pl.Meters = FVector2D(P->GetNumberField(TEXT("x")), P->GetNumberField(TEXT("y")));
				Places.Add(Pl);
			}
		}
	}
	// Questorte, die (noch) nicht auf der Karte stehen – Bauplan-Meter wie in den Weltskripten
	const TArray<TTuple<const TCHAR*, const TCHAR*, FVector2D, float>> Extra = {
		{ TEXT("Frostkamm"), TEXT("Halle des Stillen Frosts"), FVector2D(-172, 0), 25.f },
		{ TEXT("Frostkamm"), TEXT("Galerie"), FVector2D(-182, 180), 25.f },
		{ TEXT("Frostkamm"), TEXT("Lager der Fremden"), FVector2D(405, -415), 35.f },
		{ TEXT("Gruenschleier"), TEXT("Ratsplattform"), FVector2D(0, 30), 45.f },
		{ TEXT("Gruenschleier"), TEXT("Irrlichtbulten"), FVector2D(600, -460), 45.f },
		{ TEXT("Gruenschleier"), TEXT("Tiefer Tümpel"), FVector2D(500, -560), 35.f },
		{ TEXT("Gruenschleier"), TEXT("Obere Furt"), FVector2D(304, 760), 25.f },
		{ TEXT("Gruenschleier"), TEXT("Untere Furt"), FVector2D(545, 68), 25.f },
		// P2-43 (PC 2): Orte der ersten Quests, die noch fehlten
		{ TEXT("Falkenrast"), TEXT("Welke Lichtung"), FVector2D(180, 320), 40.f },
		{ TEXT("Falkenrast"), TEXT("Ruinentor"), FVector2D(585, -445), 35.f },
		{ TEXT("Glutkessel"), TEXT("Herdstein"), FVector2D(0, 6), 20.f },
		{ TEXT("Glutkessel"), TEXT("Lager der Fremden"), FVector2D(-200, -550), 35.f },
		{ TEXT("Glutkessel"), TEXT("Altes Ahnenfeuer"), FVector2D(470, 420), 20.f },
		{ TEXT("Glutkessel"), TEXT("Ahnenfeuer am Kraterrand"), FVector2D(565, 505), 20.f },
		{ TEXT("Glutkessel"), TEXT("Ahnenfeuer der Ersten"), FVector2D(430, 520), 20.f },
		// Die Hohe Mark (Akt I, PC 2 02.12.)
		{ TEXT("HoheMark"), TEXT("Brückenmarkt"), FVector2D(-20, 0), 60.f },
		{ TEXT("HoheMark"), TEXT("Weidenufer"), FVector2D(-62, -250), 40.f },
		{ TEXT("HoheMark"), TEXT("Falkenwehr-Ruine"), FVector2D(-480, 600), 45.f },
		{ TEXT("HoheMark"), TEXT("Nordwachturm"), FVector2D(120, 760), 30.f },
		{ TEXT("HoheMark"), TEXT("Südwachturm"), FVector2D(200, -760), 30.f },
		{ TEXT("HoheMark"), TEXT("Zollfeste"), FVector2D(600, -640), 40.f },
		// Die Gezeitenbucht (Nerai-Prolog, P2-24): Meter wie in welt_gezeitenbucht_bauen.py, Mitte = Maelis
		{ TEXT("Gezeitenbucht"), TEXT("Muschelplatz"), FVector2D(0, -20), 30.f },
		{ TEXT("Gezeitenbucht"), TEXT("Leuchtturmfelsen"), FVector2D(-150, -140), 30.f },
		{ TEXT("Gezeitenbucht"), TEXT("Gezeitentümpel"), FVector2D(-215, 75), 40.f },
		{ TEXT("Gezeitenbucht"), TEXT("Grotte der Gezeiten"), FVector2D(-380, 165), 30.f },
		{ TEXT("Gezeitenbucht"), TEXT("Flussdelta"), FVector2D(340, 200), 70.f },
		{ TEXT("Gezeitenbucht"), TEXT("Steinkreis der Gezeiten"), FVector2D(-200, 330), 35.f },
	};
	for (const auto& E : Extra)
	{
		if (Map.EndsWith(E.Get<0>()))
		{
			FPlace Pl;
			Pl.Name = E.Get<1>();
			Pl.Meters = E.Get<2>();
			Pl.Radius = E.Get<3>();
			Places.Add(Pl);
		}
	}
	UE_LOG(LogPortalis, Display, TEXT("[Quests] %d Orte für „erreichen“ in %s"), Places.Num(), *MapFile);
}

void UPortalisQuestUiSubsystem::CheckPlaces()
{
	UPortalisQuestSubsystem* Q = Quests();
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APawn* P = PC ? PC->GetPawn() : nullptr;
	if (!Q || !P || Places.Num() == 0)
	{
		return;
	}
	const FVector2D Me(P->GetActorLocation().X / 100.f, P->GetActorLocation().Y / 100.f);
	for (const TPair<FName, FPortalisQuestState>& A : Q->GetActive())
	{
		const FPortalisQuestDef* D = Q->Find(A.Key);
		for (int32 i = 0; D && i < D->Objectives.Num(); ++i)
		{
			const FPortalisQuestObjective& Ob = D->Objectives[i];
			if (Ob.Type != TEXT("erreichen") || !Zones.Contains(Ob.Target) || Q->IsObjectiveDone(A.Key, i))
			{
				continue;
			}
			for (const FPlace& Pl : Places)
			{
				if (Simplify(Pl.Name) == Simplify(Ob.Place) && FVector2D::Distance(Me, Pl.Meters) < Pl.Radius)
				{
					Q->OnReach(Ob.Target, Ob.Place);
					return;   // Zustand hat sich geändert – nächster Durchlauf prüft weiter
				}
			}
		}
	}
}

// ---------------------------------------------------------------------------------------------
// Aktive Quest und ihr Ziel (Minikarte)
// ---------------------------------------------------------------------------------------------

FName UPortalisQuestUiSubsystem::GetFocusQuest() const
{
	const UPortalisQuestSubsystem* Q = Quests();
	if (!Q)
	{
		return NAME_None;
	}
	if (const FPortalisQuestState* S = Q->GetActive().Find(FocusQuest))
	{
		if (S->bTracked)
		{
			return FocusQuest;
		}
	}
	for (const TPair<FName, FPortalisQuestState>& A : Q->GetActive())
	{
		if (A.Value.bTracked)
		{
			return A.Key;
		}
	}
	return NAME_None;
}

void UPortalisQuestUiSubsystem::SetFocus(FName Quest)
{
	FocusQuest = Quest;
	GConfig->SetString(*PortalisCharacters::Section(), TEXT("QuestFokus"), *Quest.ToString(), GGameUserSettingsIni);
	NextFocusUpdate = 0.0;
	RebuildTracker();
}

void UPortalisQuestUiSubsystem::UpdateFocusTarget()
{
	bHasFocusTarget = false;
	UWorld* World = GetWorld();
	const UPortalisQuestSubsystem* Q = Quests();
	const FName Id = GetFocusQuest();
	const FPortalisQuestDef* D = Q ? Q->Find(Id) : nullptr;
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	const APawn* Me = PC ? PC->GetPawn() : nullptr;
	if (!D || !Me)
	{
		return;
	}
	auto FindNpc = [World, this](FName Npc) -> bool
	{
		for (TActorIterator<APortalisNpc> It(World); It; ++It)
		{
			if (It->GetId() == Npc)
			{
				FocusWorld = It->GetActorLocation();
				return bHasFocusTarget = true;
			}
		}
		return false;
	};
	if (Q->IsComplete(Id))
	{
		FindNpc(D->TurnIn);
		return;
	}
	for (int32 i = 0; i < D->Objectives.Num(); ++i)
	{
		const FPortalisQuestObjective& Ob = D->Objectives[i];
		if (Q->IsObjectiveDone(Id, i))
		{
			continue;
		}
		if (Ob.Type == TEXT("erreichen"))
		{
			for (const FPlace& Pl : Places)
			{
				if (Zones.Contains(Ob.Target) && Simplify(Pl.Name) == Simplify(Ob.Place))
				{
					FocusWorld = FVector(Pl.Meters.X * 100.0, Pl.Meters.Y * 100.0, Me->GetActorLocation().Z);
					bHasFocusTarget = true;
					return;
				}
			}
		}
		else if (Ob.Type == TEXT("sprechen") && FindNpc(Ob.Target))
		{
			return;
		}
		else if (Ob.Type == TEXT("abgeben") && FindNpc(Ob.Npc))
		{
			return;
		}
		else if (Ob.Type == TEXT("toeten"))
		{
			// nächster lebender Gegner dieser Art („soeldner“ heißt im Spiel noch graufichtenwolf, wie in PortalisQuests.cpp)
			const FName Want = Ob.Target == TEXT("soeldner") ? FName(TEXT("graufichtenwolf")) : Ob.Target;
			double Best = TNumericLimits<double>::Max();
			for (TActorIterator<APortalisMonster> It(World); It; ++It)
			{
				if (It->GetType() && It->GetType()->Id == Want && It->Unit && It->Unit->IsAlive())
				{
					const double Dist = FVector::DistSquared2D(It->GetActorLocation(), Me->GetActorLocation());
					if (Dist < Best)
					{
						Best = Dist;
						FocusWorld = It->GetActorLocation();
						bHasFocusTarget = true;
					}
				}
			}
			if (bHasFocusTarget)
			{
				return;
			}
		}
		// sammeln und Ziele auf anderen Karten: kein Punkt – nächstes Ziel versuchen
	}
}

// ---------------------------------------------------------------------------------------------
// Bausteine
// ---------------------------------------------------------------------------------------------

TSharedRef<SWidget> UPortalisQuestUiSubsystem::BuildTracker()
{
	return SNew(SBox).WidthOverride(300.f).Visibility(EVisibility::SelfHitTestInvisible)[ SAssignNew(TrackerBox, SBox) ];
}

TSharedRef<SWidget> UPortalisQuestUiSubsystem::BuildBook()
{
	return SNew(SBox).WidthOverride(900.f).HeightOverride(560.f)
		.Visibility_Lambda([]() { return bBookOpen ? EVisibility::Visible : EVisibility::Collapsed; })
		[
			Window(LOCTEXT("Questbuch", "Questbuch"), LOCTEXT("TasteL", "L: schließen"), []() { bBookOpen = false; },
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(0.38f).Padding(0, 0, 10, 0)[ SNew(SScrollBox) + SScrollBox::Slot()[ SAssignNew(BookList, SBox) ] ]
				+ SHorizontalBox::Slot().FillWidth(0.62f)[ SNew(SScrollBox) + SScrollBox::Slot()[ SAssignNew(BookDetail, SBox) ] ])
		];
}

TSharedRef<SWidget> UPortalisQuestUiSubsystem::BuildTalk()
{
	return SNew(SBox).WidthOverride(620.f)
		.Visibility_Lambda([]() { return bTalkOpen ? EVisibility::Visible : EVisibility::Collapsed; })
		[ SAssignNew(TalkBody, SBox) ];
}

void UPortalisQuestUiSubsystem::RebuildAll()
{
	RebuildTracker();
	RebuildBook();
	RebuildTalk();
}

namespace
{
	/** Ziele einer Quest als Zeilen („Schneewolf besiegt 3/6“), erledigte grün. */
	TSharedRef<SWidget> ObjectiveLines(const UPortalisQuestSubsystem* Q, const FPortalisQuestDef& D, bool bActive, int32 Size)
	{
		TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
		for (int32 i = 0; i < D.Objectives.Num(); ++i)
		{
			const FPortalisQuestObjective& Ob = D.Objectives[i];
			const bool bDone = bActive && Q->IsObjectiveDone(D.Id, i);
			FText Line = Q->Describe(Ob);
			if (Ob.Count > 1 || Ob.Type == TEXT("toeten") || Ob.Type == TEXT("sammeln"))
			{
				Line = FText::Format(LOCTEXT("ZielZahl", "{0}  {1}/{2}"), Line, FText::AsNumber(bActive ? Q->ProgressOf(D.Id, i) : 0), FText::AsNumber(Ob.Count));
			}
			Box->AddSlot().AutoHeight().Padding(0, 1)[ Txt(FText::Format(LOCTEXT("Punkt", "• {0}"), Line), Size, bDone ? Green : Light, false) ];
		}
		return Box;
	}
}

void UPortalisQuestUiSubsystem::RebuildTracker()
{
	UPortalisQuestSubsystem* Q = Quests();
	if (!TrackerBox.IsValid() || !Q)
	{
		return;
	}
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	int32 Shown = 0;
	const FName Focus = GetFocusQuest();
	for (const TPair<FName, FPortalisQuestState>& A : Q->GetActive())
	{
		const FPortalisQuestDef* D = Q->Find(A.Key);
		if (!D || !A.Value.bTracked)
		{
			continue;
		}
		++Shown;
		const FName Id = A.Key;
		const bool bFocus = Id == Focus;
		TSharedRef<SVerticalBox> Entry = SNew(SVerticalBox);
		Entry->AddSlot().AutoHeight().Padding(0, 0, 0, 2)[ Txt(bFocus ? FText::Format(LOCTEXT("AktivName", "◆ {0}"), D->Name) : D->Name, 13, bFocus ? Gold : Light) ];
		if (Q->IsComplete(Id))
		{
			Entry->AddSlot().AutoHeight()[ Txt(FText::Format(LOCTEXT("Abgeben", "• Zurück zu {0}"), Q->DisplayName(TEXT("sprechen"), D->TurnIn)), 11, Green, false) ];
		}
		else
		{
			Entry->AddSlot().AutoHeight()[ ObjectiveLines(Q, *D, true, 11) ];
		}
		Box->AddSlot().AutoHeight().Padding(0, 3)
		[
			SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").Cursor(EMouseCursor::Hand)
			.ToolTipText(bFocus ? LOCTEXT("IstAktiv", "Aktive Quest – ihr Ziel steht auf der Minikarte") : LOCTEXT("AktivMachen", "Klick: diese Quest aktiv machen (Ziel auf der Minikarte)"))
			.OnClicked_Lambda([this, Id]() { SetFocus(Id); return FReply::Handled(); })
			[
				SNew(SBorder).Padding(FMargin(8, 4))
				.BorderImage(bFocus ? Round(FLinearColor(0.42f, 0.31f, 0.14f, 0.75f), 6.f, Gold, 1.5f) : Round(FLinearColor(0.31f, 0.235f, 0.155f, 0.45f), 6.f))
				[ Entry ]
			]
		];
	}
	TrackerBox->SetContent(Shown > 0 ? StaticCastSharedRef<SWidget>(Box) : SNullWidget::NullWidget);
}

void UPortalisQuestUiSubsystem::RebuildBook()
{
	UPortalisQuestSubsystem* Q = Quests();
	if (!BookList.IsValid() || !Q)
	{
		return;
	}
	TArray<FName> Ids;
	Q->GetActive().GetKeys(Ids);
	if (!Ids.Contains(BookQuest))
	{
		BookQuest = Ids.Num() > 0 ? Ids[0] : NAME_None;
	}
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	for (const FName& Id : Ids)
	{
		const FPortalisQuestDef* D = Q->Find(Id);
		const bool bSel = Id == BookQuest;
		List->AddSlot().AutoHeight().Padding(0, 0, 0, 6)
		[
			SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").OnClicked_Lambda([this, Id]() { BookQuest = Id; RebuildBook(); return FReply::Handled(); })
			[
				SNew(SBorder).BorderImage(Round(bSel ? FLinearColor(0.35f, 0.27f, 0.12f, 0.9f) : FLinearColor(1, 1, 1, 0.06f), 5.f, bSel ? Gold : FLinearColor::Transparent, bSel ? 1.5f : 0.f)).Padding(FMargin(10, 6))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ Txt(D->Name, 13, Q->IsComplete(Id) ? Green : Light) ]
					+ SVerticalBox::Slot().AutoHeight()[ Txt(FText::Format(LOCTEXT("StufeListe", "Stufe {0}{1}"), FText::AsNumber(D->Level),
						Q->IsComplete(Id) ? LOCTEXT("FertigMark", "  ·  fertig") : FText::GetEmpty()), 10, Dim, false) ]
				]
			]
		];
	}
	if (Ids.Num() == 0)
	{
		List->AddSlot().AutoHeight()[ Txt(LOCTEXT("Leer", "Keine Quests angenommen. Figuren mit gelbem „!“ über dem Kopf haben Aufgaben für dich."), 12, Dim, false) ];
	}
	BookList->SetContent(List);

	const FPortalisQuestDef* D = Q->Find(BookQuest);
	if (!D)
	{
		BookDetail->SetContent(SNullWidget::NullWidget);
		return;
	}
	const FName Id = BookQuest;
	const bool bTracked = Q->GetActive().Contains(Id) && Q->GetActive()[Id].bTracked;
	BookDetail->SetContent(
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[ Txt(D->Name, 18, Gold) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 8)[ Txt(FText::Format(LOCTEXT("Kopf", "Stufe {0}  ·  von {1}  ·  abgeben bei {2}"),
			FText::AsNumber(D->Level), Q->DisplayName(TEXT("sprechen"), D->Giver), Q->DisplayName(TEXT("sprechen"), D->TurnIn)), 11, Dim, false) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)[ Txt(FText::FromString(D->Intro), 12, Light, false) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)[ Txt(LOCTEXT("Ziele", "Ziele"), 13, Gold) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)[ ObjectiveLines(Q, *D, true, 12) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 12)[ Txt(FText::Format(LOCTEXT("Lohn", "Belohnung: {0} EP"), FText::AsNumber(D->Xp)), 12, Light) ]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 10, 0)[ Button(bTracked ? LOCTEXT("NichtVerfolgen", "Nicht verfolgen") : LOCTEXT("Verfolgen", "Verfolgen"),
				[this, Id, bTracked]() { if (UPortalisQuestSubsystem* QQ = Quests()) { QQ->SetTracked(Id, !bTracked); } }) ]
			+ SHorizontalBox::Slot().AutoWidth()[ Button(LOCTEXT("Abbrechen", "Abbrechen"),
				[this, Id]() { if (UPortalisQuestSubsystem* QQ = Quests()) { QQ->Abandon(Id); } }, FLinearColor(1.f, 0.55f, 0.45f)) ]
		]);
}

bool UPortalisQuestUiSubsystem::OpenTalk(FName Npc, const FText& NpcName)
{
	UPortalisQuestSubsystem* Q = Quests();
	if (!Q)
	{
		return false;
	}
	Q->OnTalk(Npc);   // „sprich mit …“-Ziele
	const TArray<const FPortalisQuestDef*> Done = Q->CompletableAt(Npc);
	const TArray<const FPortalisQuestDef*> Offer = Q->AvailableFrom(Npc, PlayerLevel());
	if (Done.Num() + Offer.Num() == 0)
	{
		return false;
	}
	TalkNpc = Npc;
	TalkNpcName = NpcName;
	// Nur eine Quest: gleich ihren Text zeigen, sonst die Liste
	TalkQuest = Done.Num() + Offer.Num() == 1 ? (Done.Num() ? Done[0]->Id : Offer[0]->Id) : NAME_None;
	bTalkOpen = true;
	RebuildTalk();
	return true;
}

void UPortalisQuestUiSubsystem::CloseTalk()
{
	bTalkOpen = false;
}

void UPortalisQuestUiSubsystem::RebuildTalk()
{
	UPortalisQuestSubsystem* Q = Quests();
	if (!TalkBody.IsValid() || !Q || TalkNpc.IsNone())
	{
		return;
	}
	const TArray<const FPortalisQuestDef*> Done = Q->CompletableAt(TalkNpc);
	const TArray<const FPortalisQuestDef*> Offer = Q->AvailableFrom(TalkNpc, PlayerLevel());
	TSharedRef<SVerticalBox> Body = SNew(SVerticalBox);
	const FPortalisQuestDef* D = Q->Find(TalkQuest);
	const bool bTurnIn = D && Q->IsActive(TalkQuest) && Q->IsComplete(TalkQuest);
	const bool bOffer = D && !Q->IsActive(TalkQuest) && !Q->IsDone(TalkQuest);
	if (D && (bTurnIn || bOffer))
	{
		const FName Id = TalkQuest;
		Body->AddSlot().AutoHeight()[ Txt(D->Name, 16, Gold) ];
		Body->AddSlot().AutoHeight().Padding(0, 6, 0, 10)[ Txt(FText::FromString(bTurnIn ? D->Done : D->Intro), 13, Light, false) ];
		if (bOffer)
		{
			Body->AddSlot().AutoHeight().Padding(0, 0, 0, 4)[ Txt(LOCTEXT("ZieleT", "Ziele"), 13, Gold) ];
			Body->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[ ObjectiveLines(Q, *D, false, 12) ];
		}
		Body->AddSlot().AutoHeight().Padding(0, 0, 0, 12)[ Txt(FText::Format(LOCTEXT("LohnT", "Belohnung: {0} EP"), FText::AsNumber(D->Xp)), 12, Light) ];
		Body->AddSlot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 10, 0)
			[
				bTurnIn
				? Button(LOCTEXT("Abschliessen", "Abschließen"), [this, Id]() { if (UPortalisQuestSubsystem* QQ = Quests()) { QQ->Complete(Id, GetWorld()); } bTalkOpen = false; }, Green)
				: Button(LOCTEXT("Annehmen", "Annehmen"), [this, Id]() { if (UPortalisQuestSubsystem* QQ = Quests()) { QQ->Accept(Id); } bTalkOpen = false; }, Green)
			]
			+ SHorizontalBox::Slot().AutoWidth()[ Button(bTurnIn ? LOCTEXT("Spaeter", "Später") : LOCTEXT("Ablehnen", "Ablehnen"), [this]() { bTalkOpen = false; }) ]
		];
	}
	else
	{
		Body->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[ Txt(LOCTEXT("WasGibt", "Was gibt es?"), 13, Light, false) ];
		auto Row = [this, &Body](const FPortalisQuestDef* Q2, bool bReady)
		{
			const FName Id = Q2->Id;
			Body->AddSlot().AutoHeight().Padding(0, 0, 0, 4)
			[
				SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").OnClicked_Lambda([this, Id]() { TalkQuest = Id; RebuildTalk(); return FReply::Handled(); })
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)[ Txt(FText::FromString(bReady ? TEXT("?") : TEXT("!")), 15, Yellow) ]
					+ SHorizontalBox::Slot().FillWidth(1.f)[ Txt(FText::Format(LOCTEXT("Zeile", "{0}  (Stufe {1})"), Q2->Name, FText::AsNumber(Q2->Level)), 13, Light) ]
				]
			];
		};
		for (const FPortalisQuestDef* X : Done) { Row(X, true); }
		for (const FPortalisQuestDef* X : Offer) { Row(X, false); }
	}
	TalkBody->SetContent(Window(TalkNpcName, LOCTEXT("EscSchliessen", "Esc: schließen"), []() { bTalkOpen = false; }, Body));
}

// ---------------------------------------------------------------------------------------------
// Test für die Tour (Frostkamm, Silja Reifhand: „Hühner für die Halle“ und „Wölfe im Frostwald“)
// ---------------------------------------------------------------------------------------------

void UPortalisQuestUiSubsystem::RunTest(int32 Step)
{
	UPortalisQuestSubsystem* Q = Quests();
	if (!Q)
	{
		return;
	}
	const FName Npc(TEXT("silja-reifhand"));
	TArray<const FPortalisQuestDef*> Offer = Q->AvailableFrom(Npc, FMath::Max(3, PlayerLevel()));
	UE_LOG(LogPortalis, Display, TEXT("[Quests] Test %d: Silja bietet %d Quests an"), Step, Offer.Num());
	switch (Step)
	{
	case 1:   // frischer Stand, Gespräch öffnen (Liste der Angebote)
		Q->ResetAll();
		Offer = Q->AvailableFrom(Npc, FMath::Max(3, PlayerLevel()));
		bBookOpen = false;
		OpenTalk(Npc, Q->DisplayName(TEXT("sprechen"), Npc));
		break;
	case 2:   // beide annehmen, teilweise erfüllen → Verfolger
		for (const FPortalisQuestDef* D : Offer) { Q->Accept(D->Id); }
		bTalkOpen = false;
		for (int32 i = 0; i < 3; ++i) { Q->OnKill(TEXT("schneewolf")); }
		Q->OnReach(TEXT("frostkamm"), TEXT("Frostwald"));
		break;
	case 3:   // Questbuch
		bBookOpen = true;
		break;
	case 4:   // alles erfüllen, Abgabe-Fenster
		bBookOpen = false;
		for (int32 i = 0; i < 6; ++i) { Q->OnKill(TEXT("schneewolf")); }
		GEngine->Exec(GetWorld(), TEXT("portalis.Gib schneehuhnfleisch 6"));
		OpenTalk(Npc, Q->DisplayName(TEXT("sprechen"), Npc));
		break;
	case 5:   // alle fertigen abschließen
		for (const FPortalisQuestDef* D : Q->CompletableAt(Npc)) { Q->Complete(D->Id, GetWorld()); }
		bTalkOpen = false;
		break;
	default:
		break;
	}
}

#undef LOCTEXT_NAMESPACE
