#include "PortalisWindows.h"
#include "PortalisCharacters.h"
#include "PortalisCombat.h"
#include "PortalisHUD.h"
#include "PortalisInventory.h"
#include "PortalisLog.h"
#include "PortalisMonster.h"
#include "PortalisSettingsMenu.h"
#include "PortalisUnit.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Dom/JsonObject.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "ImageUtils.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Input/DragAndDrop.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PortalisWindows"

bool UPortalisWindowsSubsystem::bCharacterOpen = false;
bool UPortalisWindowsSubsystem::bGuideOpen = false;
bool UPortalisWindowsSubsystem::bVendorOpen = false;
bool UPortalisWindowsSubsystem::bLootOpen = false;
TFunction<void()> UPortalisWindowsSubsystem::QuestLogToggle;
TFunction<bool()> UPortalisWindowsSubsystem::QuestLogIsOpen;

namespace
{
	const FLinearColor Fill(0.31f, 0.235f, 0.155f, 0.86f);   // UI-STIL.md
	const FLinearColor Edge(0.94f, 0.77f, 0.39f, 1.f);
	const FLinearColor Gold(1.f, 0.863f, 0.51f);
	const FLinearColor Light(0.96f, 0.933f, 0.87f);
	const FLinearColor Dim(0.784f, 0.725f, 0.627f);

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

	/** Titelschrift Cinzel (OFL, Content/Slate/Schrift/Cinzel.ttf, UI-STIL.md); ohne Datei die Standardschrift. */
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

	TSharedRef<SWidget> Txt(const FString& T, int32 Size, const FLinearColor& C, bool bBold = true)
	{
		return Txt(FText::FromString(T), Size, C, bBold);
	}

	/** Dünne Leiste in den fünf Element-Farben (Feuer, Wasser, Natur, Erde, Luft) – das Portal-Motiv in jedem Fenster. */
	TSharedRef<SWidget> ElementBar()
	{
		const FLinearColor Cols[] = { FLinearColor(1.f, 0.47f, 0.157f), FLinearColor(0.235f, 0.55f, 0.92f), FLinearColor(0.43f, 0.745f, 0.314f), FLinearColor(0.77f, 0.59f, 0.314f), FLinearColor(0.667f, 0.882f, 0.92f) };
		TSharedRef<SHorizontalBox> Bar = SNew(SHorizontalBox);
		for (const FLinearColor& Col : Cols)
		{
			Bar->AddSlot().FillWidth(1.f).Padding(1.f, 0.f)[ SNew(SBox).HeightOverride(4.f)[ SNew(SBorder).BorderImage(Round(Col, 2.f)) ] ];
		}
		return Bar;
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
						SNew(SButton).ContentPadding(FMargin(8, 2))
						.OnClicked_Lambda([Close]() { Close(); return FReply::Handled(); })
						[ Txt(FText::FromString(TEXT("×")), 13, Light) ]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(2, 0, 2, 10)[ ElementBar() ]
				+ SVerticalBox::Slot().FillHeight(1.f)[ Body ]
			];
	}

	TSharedPtr<FJsonObject> LoadJson(const FString& File)
	{
		FString Text;
		TSharedPtr<FJsonObject> Obj;
		if (FFileHelper::LoadFileToString(Text, *File))
		{
			FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Obj);
		}
		return Obj;
	}

	FString ContentDir(const TCHAR* Sub)
	{
		return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../content-data") / Sub);
	}

	FAutoConsoleCommandWithWorldAndArgs CmdClickCast(TEXT("portalis.Klickzauber"), TEXT("Fenster Klickzauber öffnen/schließen (Maustasten → Heilzauber im Gruppenfenster)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World) { UPortalisWindowsSubsystem::ToggleClickCast(World); }));
	FAutoConsoleCommand CmdChar(TEXT("portalis.Charakterfenster"), TEXT("Charakterfenster öffnen/schließen (wie Taste C)"),
		FConsoleCommandDelegate::CreateLambda([]() { UPortalisWindowsSubsystem::SetCharacterOpen(!UPortalisWindowsSubsystem::IsCharacterOpen()); }));
	FAutoConsoleCommandWithWorldAndArgs CmdGuide(TEXT("portalis.Fuehrer"), TEXT("Abenteuerführer öffnen/schließen (wie Taste J); portalis.Fuehrer 0|1|2 öffnet Dungeons|Geschichte|Begleiter"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (Args.Num() > 0)
			{
				UPortalisWindowsSubsystem::SetGuideOpen(true);
				if (UPortalisWindowsSubsystem* W = World ? World->GetSubsystem<UPortalisWindowsSubsystem>() : nullptr) { W->OpenTab(FCString::Atoi(*Args[0])); }
				return;
			}
			UPortalisWindowsSubsystem::SetGuideOpen(!UPortalisWindowsSubsystem::IsGuideOpen());
		}));
}

bool UPortalisWindowsSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && !PortalisCharacters::IsMenuWorld(World) && Super::ShouldCreateSubsystem(Outer);
}

bool UPortalisWindowsSubsystem::bClickCastOpen = false;

bool UPortalisWindowsSubsystem::CloseAny()
{
	if (bLootOpen) { bLootOpen = false; return true; }
	if (bClickCastOpen) { bClickCastOpen = false; return true; }
	if (bVendorOpen) { bVendorOpen = false; return true; }
	if (bGuideOpen) { bGuideOpen = false; return true; }
	if (bCharacterOpen) { bCharacterOpen = false; return true; }
	return false;
}

void UPortalisWindowsSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UGameViewportClient* Viewport = InWorld.GetGameViewport();
	if (!Viewport || InWorld.GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	LoadDungeons();
	LoadChapters();
	LoadVendorData();
	bVendorOpen = false;
	bLootOpen = false;
	InteractHandle = UPortalisUnitComponent::OnInteract.AddUObject(this, &UPortalisWindowsSubsystem::OnUnitInteract);
	Root = SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(0, 0, 300, 60)[ BuildVendor() ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(380, 0, 0, 80)[ BuildLoot() ]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 18, 16)[ BuildMicroBar() ]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(30, 150, 0, 0)[ BuildCharacter() ]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[ BuildGuide() ]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[ BuildClickCast() ];
	bClickCastOpen = false;
	Viewport->AddViewportWidgetContent(Root.ToSharedRef(), 20);
}

void UPortalisWindowsSubsystem::Deinitialize()
{
	UPortalisUnitComponent::OnInteract.Remove(InteractHandle);
	bVendorOpen = false;
	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UPortalisInventorySubsystem* Inv = GI->GetSubsystem<UPortalisInventorySubsystem>()) { Inv->OnChanged.Remove(InventoryHandle); }
	}
	if (Root.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
	{
		GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Root.ToSharedRef());
	}
	Root.Reset();
	Super::Deinitialize();
}

// ---------------------------------------------------------------------------------------------
// Klickzauber
// ---------------------------------------------------------------------------------------------

void UPortalisWindowsSubsystem::ToggleClickCast(UWorld* World)
{
	UPortalisWindowsSubsystem* S = World ? World->GetSubsystem<UPortalisWindowsSubsystem>() : nullptr;
	bClickCastOpen = !bClickCastOpen;
	if (bClickCastOpen && S)
	{
		S->RebuildClickCast();
	}
}

TSharedRef<SWidget> UPortalisWindowsSubsystem::BuildClickCast()
{
	return SNew(SBox).WidthOverride(880.f)
		.Visibility_Lambda([]() { return bClickCastOpen ? EVisibility::Visible : EVisibility::Collapsed; })
		[
			Window(LOCTEXT("KlickTitel", "Klickzauber"), LOCTEXT("KlickTaste", "Esc: schließen"), []() { bClickCastOpen = false; },
				SAssignNew(ClickCastBody, SBox))
		];
}

namespace
{
	/** Ziehen eines Zaubers im Klickzauber-Fenster (Thomas, 01.12.: „nach links ziehen, damit man sieht, was wofür ist“). */
	class FPortalisSpellDragOp : public FDragDropOperation
	{
	public:
		DRAG_DROP_OPERATOR_TYPE(FPortalisSpellDragOp, FDragDropOperation)
		FName Spell;
		const FSlateBrush* Icon = nullptr;
		FText Label;

		static TSharedRef<FPortalisSpellDragOp> New(FName InSpell, const FSlateBrush* InIcon, const FText& InLabel)
		{
			TSharedRef<FPortalisSpellDragOp> Op = MakeShared<FPortalisSpellDragOp>();
			Op->Spell = InSpell;
			Op->Icon = InIcon;
			Op->Label = InLabel;
			Op->Construct();
			return Op;
		}

		virtual TSharedPtr<SWidget> GetDefaultDecorator() const override
		{
			return SNew(SBorder).BorderImage(Round(FLinearColor(0.2f, 0.15f, 0.1f, 0.9f), 6.f, Gold, 1.5f)).Padding(4.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(40.f).HeightOverride(40.f)[ Icon ? StaticCastSharedRef<SWidget>(SNew(SImage).Image(Icon)) : SNullWidget::NullWidget ] ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6, 0)[ Txt(Label, 12, Light) ]
				];
		}
	};

	/** Zauber zum Wegziehen (rechte Seite). Klick wählt ihn auch aus (dann Klick auf eine Maustaste). */
	class SPortalisSpellSource : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SPortalisSpellSource) {}
			SLATE_ARGUMENT(FName, Spell)
			SLATE_ARGUMENT(const FSlateBrush*, Icon)
			SLATE_ARGUMENT(FText, Label)
			SLATE_DEFAULT_SLOT(FArguments, Content)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args)
		{
			Spell = Args._Spell;
			Icon = Args._Icon;
			Label = Args._Label;
			SetCursor(EMouseCursor::GrabHand);
			ChildSlot[ Args._Content.Widget ];
		}
		virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent& E) override
		{
			return E.GetEffectingButton() == EKeys::LeftMouseButton ? FReply::Handled().DetectDrag(SharedThis(this), EKeys::LeftMouseButton) : FReply::Unhandled();
		}
		virtual FReply OnDragDetected(const FGeometry&, const FPointerEvent&) override
		{
			return FReply::Handled().BeginDragDrop(FPortalisSpellDragOp::New(Spell, Icon, Label));
		}

	private:
		FName Spell;
		const FSlateBrush* Icon = nullptr;
		FText Label;
	};

	/** Maustaste als Ablage (linke Seite): Zauber hierher ziehen; Rechtsklick leert. */
	class SPortalisSpellSlot : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SPortalisSpellSlot) {}
			SLATE_ARGUMENT(TFunction<void(FName)>, OnAssign)
			SLATE_DEFAULT_SLOT(FArguments, Content)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args)
		{
			OnAssign = Args._OnAssign;
			ChildSlot
			[
				SNew(SBorder).Padding(6.f)
				.BorderImage_Lambda([this]() { return bHover ? Round(FLinearColor(1.f, 0.82f, 0.35f, 0.45f), 8.f, Gold, 2.5f) : Round(FLinearColor(0.157f, 0.122f, 0.086f, 0.75f), 8.f, Edge, 1.f); })
				[ Args._Content.Widget ]
			];
		}
		virtual void OnDragEnter(const FGeometry&, const FDragDropEvent& E) override { bHover = E.GetOperationAs<FPortalisSpellDragOp>().IsValid(); }
		virtual void OnDragLeave(const FDragDropEvent&) override { bHover = false; }
		virtual FReply OnDrop(const FGeometry&, const FDragDropEvent& E) override
		{
			bHover = false;
			if (TSharedPtr<FPortalisSpellDragOp> Op = E.GetOperationAs<FPortalisSpellDragOp>())
			{
				if (OnAssign) { OnAssign(Op->Spell); }
				return FReply::Handled();
			}
			return FReply::Unhandled();
		}
		virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent& E) override
		{
			if (E.GetEffectingButton() == EKeys::RightMouseButton && OnAssign) { OnAssign(NAME_None); return FReply::Handled(); }
			return FReply::Unhandled();
		}

	private:
		TFunction<void(FName)> OnAssign;
		bool bHover = false;
	};
}

void UPortalisWindowsSubsystem::RebuildClickCast()
{
	UPortalisCombatSubsystem* C = GetWorld() ? GetWorld()->GetSubsystem<UPortalisCombatSubsystem>() : nullptr;
	if (!ClickCastBody.IsValid() || !C)
	{
		return;
	}
	TWeakObjectPtr<UPortalisWindowsSubsystem> Weak(this);
	const TArray<FName> Heals = C->GetHealAbilities();
	auto Assign = [Weak](const FString& Combo)
	{
		return [Weak, Combo](FName Id)
		{
			if (!Weak.IsValid()) { return; }
			if (UPortalisCombatSubsystem* CC = Weak->GetWorld()->GetSubsystem<UPortalisCombatSubsystem>()) { CC->SetClickBinding(Combo, Id); }
			Weak->RebuildClickCast();
		};
	};
	auto IconOf = [C](FName Id) -> const FSlateBrush*
	{
		const FPortalisAbility* A = C->FindAbility(Id);
		return A && A->Icon.IsValid() ? A->Icon.Get() : nullptr;
	};
	auto NameOf = [C](FName Id) -> FText
	{
		if (Id == TEXT("ziel")) { return LOCTEXT("KlickZielKurz", "Ziel wählen"); }
		const FPortalisAbility* A = C->FindAbility(Id);
		return A ? A->Name : FText::GetEmpty();
	};

	// Links: die Maustasten mit dem, was darauf liegt
	TSharedRef<SVerticalBox> Slots = SNew(SVerticalBox);
	Slots->AddSlot().AutoHeight().Padding(0, 0, 0, 6)[ Txt(LOCTEXT("KlickMaustasten", "Maustasten im Gruppenfenster"), 14, Gold) ];
	for (const FString& Combo : UPortalisCombatSubsystem::ClickCombos())
	{
		const FName Bound = C->GetClickBinding(Combo);
		const FSlateBrush* Icon = IconOf(Bound);
		TSharedRef<SWidget> Face = Icon
			? StaticCastSharedRef<SWidget>(SNew(SImage).Image(Icon))
			: StaticCastSharedRef<SWidget>(SNew(SBorder).BorderImage(Round(FLinearColor(0.f, 0.f, 0.f, 0.25f), 6.f, Dim, 1.f)).HAlign(HAlign_Center).VAlign(VAlign_Center)
				[ Txt(FText::FromString(Bound == TEXT("ziel") ? TEXT("◎") : TEXT("+")), 18, Dim) ]);
		Slots->AddSlot().AutoHeight().Padding(0, 3)
		[
			SNew(SPortalisSpellSlot).OnAssign(Assign(Combo))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(170.f)[ Txt(UPortalisCombatSubsystem::ClickComboName(Combo), 13, Gold) ] ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4, 0)[ SNew(SBox).WidthOverride(44.f).HeightOverride(44.f)[ Face ] ]
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(8, 0, 0, 0)
				[ Txt(Bound.IsNone() ? LOCTEXT("KlickLeerHier", "– hierher ziehen –") : NameOf(Bound), 12, Bound.IsNone() ? Dim : Light, false) ]
			]
		];
	}

	// Rechts: die Zauber zum Ziehen
	TSharedRef<SWrapBox> Palette = SNew(SWrapBox).PreferredSize(300.f);
	auto AddSource = [&Palette](FName Id, const FSlateBrush* Icon, const FText& Name, const FText& Tip, const FString& Glyph)
	{
		TSharedRef<SWidget> Face = Icon
			? StaticCastSharedRef<SWidget>(SNew(SImage).Image(Icon))
			: StaticCastSharedRef<SWidget>(SNew(SBorder).BorderImage(Round(FLinearColor(0.31f, 0.235f, 0.155f, 0.95f), 6.f, Gold, 1.5f)).HAlign(HAlign_Center).VAlign(VAlign_Center)[ Txt(FText::FromString(Glyph), 18, Light) ]);
		Palette->AddSlot().Padding(4.f)
		[
			SNew(SPortalisSpellSource).Spell(Id).Icon(Icon).Label(Name)
			[
				SNew(SBox).WidthOverride(92.f).ToolTipText(Tip)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ SNew(SBox).WidthOverride(48.f).HeightOverride(48.f)[ Face ] ]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 2, 0, 0)[ SNew(STextBlock).Font(Font(9, false)).ColorAndOpacity(Light).Text(Name).Justification(ETextJustify::Center).AutoWrapText(true) ]
				]
			]
		];
	};
	AddSource(TEXT("ziel"), nullptr, LOCTEXT("KlickZielKurz2", "Ziel wählen"), LOCTEXT("KlickZielTip", "Klick wählt das Mitglied nur als Ziel aus"), TEXT("◎"));
	for (const FName& Id : Heals)
	{
		const FPortalisAbility* A = C->FindAbility(Id);
		if (!A) { continue; }
		AddSource(Id, IconOf(Id), A->Name, A->Effects.IsEmpty() ? A->Name : FText::Format(LOCTEXT("KlickTip", "{0}\n{1}"), A->Name, A->Effects), A->Glyph);
	}
	TSharedRef<SVerticalBox> Right = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[ Txt(LOCTEXT("KlickZauberTitel", "Zauber – nach links auf eine Maustaste ziehen"), 14, Gold) ]
		+ SVerticalBox::Slot().AutoHeight()[ Palette ];
	if (Heals.Num() == 0)
	{
		Right->AddSlot().AutoHeight().Padding(0, 8, 0, 0)[ Txt(LOCTEXT("KlickNurHeiler", "Heilzauber gibt es in der Heiler-Skillung. Wechsle zu einem Heiler, um sie zu belegen."), 11, Dim, false) ];
	}

	ClickCastBody->SetContent(
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 10)
		[ Txt(LOCTEXT("KlickInfo2", "Klick im Gruppenfenster auf ein Mitglied wirkt den Zauber sofort auf es. Zieh einen Zauber von rechts auf eine Maustaste links. Rechtsklick auf eine Maustaste leert sie. Ohne Gruppe zeigt das Gruppenfenster dich selbst."), 11, Light, false) ]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(0.56f).Padding(0, 0, 14, 0)[ Slots ]
			+ SHorizontalBox::Slot().FillWidth(0.44f)[ Right ]
		]);
}

// ---------------------------------------------------------------------------------------------
// Mikroleiste
// ---------------------------------------------------------------------------------------------

TSharedRef<SWidget> UPortalisWindowsSubsystem::BuildMicroBar()
{
	TWeakObjectPtr<UPortalisWindowsSubsystem> Weak(this);
	TSharedRef<SHorizontalBox> Bar = SNew(SHorizontalBox);
	struct FEntry { FText Glyph; FText Tip; TFunction<void()> Do; TFunction<bool()> On; bool bEnabled; };
	const TArray<FEntry> Entries = {
		{ LOCTEXT("GC", "C"), LOCTEXT("TC", "Charakter (C)"), []() { bCharacterOpen = !bCharacterOpen; }, []() { return bCharacterOpen; }, true },
		{ LOCTEXT("GB", "B"), LOCTEXT("TB", "Taschen (B)"), []() { UPortalisInventorySubsystem::SetOpen(!UPortalisInventorySubsystem::IsOpen()); }, []() { return UPortalisInventorySubsystem::IsOpen(); }, true },
		{ LOCTEXT("GL", "L"), LOCTEXT("TL", "Questlog (L)"), []() { if (QuestLogToggle) { QuestLogToggle(); } }, []() { return QuestLogIsOpen && QuestLogIsOpen(); }, true },
		{ LOCTEXT("GJ", "J"), LOCTEXT("TJ", "Abenteuerführer (J)"), []() { bGuideOpen = !bGuideOpen; }, []() { return bGuideOpen; }, true },
		{ LOCTEXT("GM", "M"), LOCTEXT("TM", "Karte (M)"), []() { UPortalisHUDSubsystem::SetMapOpen(!UPortalisHUDSubsystem::IsMapOpen()); }, []() { return UPortalisHUDSubsystem::IsMapOpen(); }, true },
		{ LOCTEXT("GE", "≡"), LOCTEXT("TE", "Menü (Esc)"), [Weak]()
			{
				if (Weak.IsValid())
				{
					if (UPortalisSettingsMenuSubsystem* S = Weak->GetWorld()->GetSubsystem<UPortalisSettingsMenuSubsystem>()) { S->SetOpen(!S->IsOpen()); }
				}
			}, []() { return false; }, true },
	};
	// Symbole von PC 2 (P2-30): Content/Slate/Mikroleiste/<name>.png – fehlt eines, steht der Buchstabe
	const TCHAR* IconNames[] = { TEXT("charakter"), TEXT("taschen"), TEXT("questlog"), TEXT("fuehrer"), TEXT("karte"), TEXT("menue") };
	int32 EntryIndex = 0;
	for (const FEntry& E : Entries)
	{
		TFunction<void()> Do = E.Do;
		TFunction<bool()> On = E.On;
		// Modern (Thomas, 01.12.: „Minibutton-Menü auch moderner“): gemalte Symbole (tools/assets/mikroleiste_malen.py) füllen den Knopf,
		// beim Darüberfahren heller und etwas größer, offenes Fenster mit goldenem Schein, Taste klein in der Ecke
		constexpr float Size = 44.f;
		TSharedRef<SWidget> Face = SNew(SBorder).BorderImage(Round(FLinearColor(0.31f, 0.235f, 0.155f, 0.95f), 8.f, Gold, 1.5f))
			.HAlign(HAlign_Center).VAlign(VAlign_Center)[ SNew(STextBlock).Font(Font(17)).ColorAndOpacity(E.bEnabled ? Light : Dim).Text(E.Glyph) ];
		const FString IconFile = FPaths::ProjectContentDir() / TEXT("Slate/Mikroleiste") / (FString(IconNames[FMath::Min(EntryIndex++, 5)]) + TEXT(".png"));
		if (UTexture2D* Tex = FPaths::FileExists(IconFile) ? FImageUtils::ImportFileAsTexture2D(IconFile) : nullptr)
		{
			Images.Add(Tex);
			TSharedPtr<FSlateBrush> B = MakeShared<FSlateBrush>();
			B->SetResourceObject(Tex);
			B->ImageSize = FVector2D(Size, Size);
			Brushes.Add(B);
			Face = SNew(SImage).Image(B.Get());
		}
		const FText Key = E.Glyph.ToString() == TEXT("≡") ? LOCTEXT("KeyEsc", "Esc") : E.Glyph;
		TSharedPtr<SButton> Button;
		Bar->AddSlot().AutoWidth().Padding(3.f, 2.f)
		[
			SNew(SBox).WidthOverride(Size + 8.f).HeightOverride(Size + 8.f).ToolTipText(E.Tip)
			[
				SNew(SOverlay)
				// goldener Schein hinter dem Knopf, wenn sein Fenster offen ist
				+ SOverlay::Slot()
				[
					SNew(SBorder).Visibility_Lambda([On]() { return On() ? EVisibility::HitTestInvisible : EVisibility::Hidden; })
					.BorderImage(Round(FLinearColor(1.f, 0.82f, 0.35f, 0.55f), 12.f, FLinearColor(1.f, 0.9f, 0.55f, 1.f), 2.f))
				]
				+ SOverlay::Slot().Padding(4.f)
				[
					SAssignNew(Button, SButton).IsEnabled_Lambda([bEnabled = E.bEnabled, bQuest = E.Glyph.ToString() == TEXT("L")]() { return bQuest ? (bool)QuestLogToggle : bEnabled; })
					.ButtonStyle(FCoreStyle::Get(), "NoBorder").ContentPadding(0.f).HAlign(HAlign_Fill).VAlign(VAlign_Fill)
					.OnClicked_Lambda([Do]() { Do(); return FReply::Handled(); })
					[ Face ]
				]
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 1.f, 0.f)
				[
					SNew(SBorder).Visibility(EVisibility::HitTestInvisible).BorderImage(Round(FLinearColor(0.12f, 0.09f, 0.06f, 0.9f), 4.f, Gold, 1.f)).Padding(FMargin(4, 0))
					[ SNew(STextBlock).Font(Font(8)).ColorAndOpacity(Light).Text(Key) ]
				]
			]
		];
		// Darüberfahren: etwas größer und heller
		TWeakPtr<SButton> WeakButton = Button;
		Button->SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
		Button->SetRenderTransform(TAttribute<TOptional<FSlateRenderTransform>>::CreateLambda([WeakButton]() -> TOptional<FSlateRenderTransform>
		{
			const TSharedPtr<SButton> B = WeakButton.Pin();
			return FSlateRenderTransform(B.IsValid() && B->IsHovered() ? 1.1f : 1.f);
		}));
		Button->SetColorAndOpacity(TAttribute<FLinearColor>::CreateLambda([WeakButton]()
		{
			const TSharedPtr<SButton> B = WeakButton.Pin();
			return B.IsValid() && B->IsHovered() ? FLinearColor(1.25f, 1.2f, 1.1f) : FLinearColor::White;
		}));
	}
	return SNew(SBorder).BorderImage(Round(Fill, 12.f, Gold, 1.5f)).Padding(FMargin(6.f, 4.f))[ Bar ];
}

// ---------------------------------------------------------------------------------------------
// Charakterfenster
// ---------------------------------------------------------------------------------------------

void UPortalisWindowsSubsystem::RebuildGear()
{
	if (!GearHolder.IsValid() || !GetWorld())
	{
		return;
	}
	UGameInstance* GI = GetWorld()->GetGameInstance();
	UPortalisInventorySubsystem* Inv = GI ? GI->GetSubsystem<UPortalisInventorySubsystem>() : nullptr;
	if (!Inv)
	{
		return;
	}
	TWeakObjectPtr<UPortalisWindowsSubsystem> Weak(this);
	const int32 Level = PortalisCharacters::LevelOf(PortalisCharacters::Active().Id);
	const TArray<TPair<FName, FText>>& Places = UPortalisInventorySubsystem::EquipSlots();
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	auto Cell = [Inv, Weak, Level](const TPair<FName, FText>& P) -> TSharedRef<SWidget>
	{
		const FName Item = Inv->GetEquipped(P.Key);
		const bool bHas = !Item.IsNone();
		const FPortalisItemDef* D = bHas ? &Inv->GetItem(Item) : nullptr;
		const FName SlotKey = P.Key;
		return SNew(SBorder)
			.BorderImage(Round(FLinearColor(0.157f, 0.122f, 0.086f, 0.92f), 4.f, D ? D->QualityColor() : FLinearColor(0.667f, 0.47f, 0.235f, 1.f), D ? 1.5f : 1.f))
			.Padding(FMargin(8, 4))
			.ToolTipText(D ? D->Tooltip(Level) : FText::Format(LOCTEXT("LeerPlatz", "{0}: leer – Rechtsklick auf Ausrüstung in den Taschen legt sie an"), P.Value))
			.OnMouseButtonDown_Lambda([Weak, SlotKey](const FGeometry&, const FPointerEvent& E)
			{
				if (E.GetEffectingButton() != EKeys::RightMouseButton || !Weak.IsValid()) { return FReply::Unhandled(); }
				UGameInstance* G = Weak->GetWorld()->GetGameInstance();
				UPortalisInventorySubsystem* I = G ? G->GetSubsystem<UPortalisInventorySubsystem>() : nullptr;
				FText Error;
				if (I) { I->Unequip(SlotKey, Error); }
				return FReply::Handled();
			})
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 6, 0)
				[
					SNew(SBox).WidthOverride(30.f).HeightOverride(30.f)
					[
						D && Inv->IconBrush(*D) ? StaticCastSharedRef<SWidget>(SNew(SImage).Image(Inv->IconBrush(*D)))
							: StaticCastSharedRef<SWidget>(SNew(SBorder).BorderImage(Round(FLinearColor(0.1f, 0.09f, 0.08f, 1.f), 4.f)))
					]
				]
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ Txt(P.Value, 9, Dim, false) ]
					+ SVerticalBox::Slot().AutoHeight()[ SNew(STextBlock).AutoWrapText(true).Font(Font(11)).ColorAndOpacity(D ? D->QualityColor() : Dim).Text(D ? D->Name : LOCTEXT("Leer", "–")) ]
				]
			];
	};
	for (int32 i = 0; i + 1 < Places.Num(); i += 2)
	{
		Box->AddSlot().AutoHeight().Padding(0, 2)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0, 0, 3, 0)[ Cell(Places[i]) ]
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(3, 0, 0, 0)[ Cell(Places[i + 1]) ]
		];
	}
	// Werte der Ausrüstung (wirken, sobald das Kampfsystem sie liest – PC 2)
	const TMap<FString, int32> Stats = Inv->GetEquippedStats();
	FString Line;
	const TPair<const TCHAR*, const TCHAR*> Order[] = { {TEXT("ruestung"), TEXT("Rüstung")}, {TEXT("ausdauer"), TEXT("Ausdauer")}, {TEXT("staerke"), TEXT("Stärke")},
		{TEXT("intellekt"), TEXT("Intellekt")}, {TEXT("wucht"), TEXT("Wucht")}, {TEXT("eile"), TEXT("Eile")}, {TEXT("standfestigkeit"), TEXT("Standfestigkeit")}, {TEXT("willenskraft"), TEXT("Willenskraft")} };
	for (const auto& O : Order)
	{
		if (const int32* V = Stats.Find(O.Key)) { Line += FString::Printf(TEXT("%s%s %d"), Line.IsEmpty() ? TEXT("") : TEXT("   ·   "), O.Value, *V); }
	}
	Box->AddSlot().AutoHeight().Padding(0, 6, 0, 0)
	[ Txt(Line.IsEmpty() ? LOCTEXT("KeineWerte", "Noch keine Ausrüstung angelegt. Rechtsklick in den Taschen legt an, Rechtsklick hier legt ab.") : FText::FromString(Line), 11, Line.IsEmpty() ? Dim : Light, !Line.IsEmpty()) ];
	GearHolder->SetContent(Box);
	RebuildVendor();
}

TSharedRef<SWidget> UPortalisWindowsSubsystem::BuildCharacter()
{
	TWeakObjectPtr<UPortalisWindowsSubsystem> Weak(this);
	const FPortalisCharacterDef& C = PortalisCharacters::Active();
	auto Unit = [Weak]() -> UPortalisUnitComponent*
	{
		UPortalisCombatSubsystem* Combat = Weak.IsValid() ? Weak->GetWorld()->GetSubsystem<UPortalisCombatSubsystem>() : nullptr;
		return Combat ? Combat->GetPlayerUnit() : nullptr;
	};
	auto Row = [](const FText& Label, TAttribute<FText> Value)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(0.45f)[ Txt(Label, 12, Dim, false) ]
			+ SHorizontalBox::Slot().FillWidth(0.55f)[ SNew(STextBlock).Font(Font(12)).ColorAndOpacity(Light).Text(Value) ];
	};

	// Ausrüstung: 14 Plätze aus den Taschen (Rechtsklick dort legt an, hier legt ab), neu aufgebaut bei jeder Änderung
	SAssignNew(GearHolder, SBox);
	if (UGameInstance* GI = GetWorld()->GetGameInstance())
	{
		if (UPortalisInventorySubsystem* Inv = GI->GetSubsystem<UPortalisInventorySubsystem>())
		{
			Inv->OnChanged.Remove(InventoryHandle);
			InventoryHandle = Inv->OnChanged.AddUObject(this, &UPortalisWindowsSubsystem::RebuildGear);
		}
	}
	RebuildGear();

	// Fünf Elementarrufe (E55) – nur Kosmetik; Werte folgen mit dem Rufsystem
	struct FRep { FText Name; FLinearColor Color; };
	const FRep Reps[] = {
		{ LOCTEXT("RErde", "Erde"), FLinearColor(0.72f, 0.55f, 0.28f) }, { LOCTEXT("RFeuer", "Feuer"), FLinearColor(1.f, 0.42f, 0.1f) },
		{ LOCTEXT("RLuft", "Luft"), FLinearColor(0.62f, 0.86f, 0.9f) }, { LOCTEXT("RNatur", "Natur"), FLinearColor(0.45f, 0.85f, 0.35f) },
		{ LOCTEXT("RWasser", "Wasser"), FLinearColor(0.2f, 0.55f, 0.95f) } };
	TSharedRef<SVerticalBox> RepBox = SNew(SVerticalBox);
	for (const FRep& R : Reps)
	{
		RepBox->AddSlot().AutoHeight().Padding(0, 2)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(0.35f)[ Txt(R.Name, 11, R.Color) ]
			+ SHorizontalBox::Slot().FillWidth(0.65f)
			[
				SNew(SBorder).BorderImage(Round(FLinearColor(0.157f, 0.122f, 0.086f, 0.92f), 3.f, R.Color * 0.5f, 1.f)).Padding(FMargin(6, 1))
				[ Txt(LOCTEXT("Neutral", "Neutral  ·  0 / 3000"), 10, Dim, false) ]
			]
		];
	}

	const FText Title = C.Name;
	TSharedRef<SWidget> Body = SNew(SBox).WidthOverride(340.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ Txt(FText::Format(LOCTEXT("VolkKlasse", "{0}  ·  {1}"), C.People, C.Element), 12, C.Color) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)[ Txt(FText::Format(LOCTEXT("KlasseRolle", "{0}  ·  {1}"), C.ClassName, C.Role), 13, Light) ]
			+ SVerticalBox::Slot().AutoHeight()[ Row(LOCTEXT("Stufe", "Stufe"), TAttribute<FText>::CreateLambda([Id = C.Id]() { return FText::AsNumber(PortalisCharacters::LevelOf(Id)); })) ]
			+ SVerticalBox::Slot().AutoHeight()[ Row(LOCTEXT("Leben", "Leben"), TAttribute<FText>::CreateLambda([Unit]() { UPortalisUnitComponent* U = Unit(); return U ? FText::FromString(FString::Printf(TEXT("%.0f / %.0f"), U->Health, U->MaxHealth)) : FText::GetEmpty(); })) ]
			+ SVerticalBox::Slot().AutoHeight()[ Row(LOCTEXT("Ressource", "Ressource"), TAttribute<FText>::CreateLambda([Unit]() { UPortalisUnitComponent* U = Unit(); return U && U->MaxResource > 0.f ? FText::FromString(FString::Printf(TEXT("%s %.0f / %.0f"), *U->ResourceName.ToString(), U->Resource, U->MaxResource)) : FText::GetEmpty(); })) ]
			+ SVerticalBox::Slot().AutoHeight()[ Row(LOCTEXT("Heimat", "Heimat"), C.Home) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 4)[ Txt(LOCTEXT("Ausruestung", "Ausrüstung"), 13, Gold) ]
			+ SVerticalBox::Slot().AutoHeight()[ GearHolder.ToSharedRef() ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 4)[ Txt(LOCTEXT("Rufe", "Elementarrufe (nur Kosmetik)"), 13, Gold) ]
			+ SVerticalBox::Slot().AutoHeight()[ RepBox ]
		];
	return SNew(SBox)
		.Visibility_Lambda([]() { return bCharacterOpen ? EVisibility::Visible : EVisibility::Collapsed; })
		[ Window(Title, LOCTEXT("TasteC", "C: schließen"), []() { bCharacterOpen = false; }, Body) ];
}

// ---------------------------------------------------------------------------------------------
// Abenteuerführer
// ---------------------------------------------------------------------------------------------

void UPortalisWindowsSubsystem::LoadDungeons()
{
	Dungeons.Reset();
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(ContentDir(TEXT("dungeons")) / TEXT("*.json")), true, false);
	for (const FString& F : Files)
	{
		TSharedPtr<FJsonObject> J = LoadJson(ContentDir(TEXT("dungeons")) / F);
		if (!J) { continue; }
		FDungeonEntry D;
		D.Id = J->GetStringField(TEXT("id"));
		D.Name = J->GetStringField(TEXT("name"));
		const TSharedPtr<FJsonObject>* Group = nullptr;
		if (J->TryGetObjectField(TEXT("groupSize"), Group)) { (*Group)->TryGetNumberField(TEXT("max"), D.GroupSize); }
		J->TryGetStringArrayField(TEXT("difficulties"), D.Difficulties);
		FString Zone;
		if (J->TryGetStringField(TEXT("zone"), Zone))
		{
			if (TSharedPtr<FJsonObject> Z = LoadJson(ContentDir(TEXT("zones")) / (Zone + TEXT(".json"))))
			{
				Z->TryGetStringField(TEXT("description"), D.Description);
				const TArray<TSharedPtr<FJsonValue>>* Range = nullptr;
				if (Z->TryGetArrayField(TEXT("levelRange"), Range) && Range->Num() == 2)
				{
					D.MinLevel = (int32)(*Range)[0]->AsNumber();
					D.MaxLevel = (int32)(*Range)[1]->AsNumber();
				}
			}
		}
		const TArray<TSharedPtr<FJsonValue>>* Bosses = nullptr;
		if (J->TryGetArrayField(TEXT("bosses"), Bosses))
		{
			for (const TSharedPtr<FJsonValue>& BV : *Bosses)
			{
				const TSharedPtr<FJsonObject> B = BV->AsObject();
				if (!B) { continue; }
				FDungeonEntry::FBoss Boss;
				Boss.Name = B->GetStringField(TEXT("name"));
				B->TryGetStringField(TEXT("story"), Boss.Story);
				const TArray<TSharedPtr<FJsonValue>>* Mech = nullptr;
				if (B->TryGetArrayField(TEXT("mechanics"), Mech))
				{
					for (const TSharedPtr<FJsonValue>& MV : *Mech)
					{
						const TSharedPtr<FJsonObject> M = MV->AsObject();
						if (!M) { continue; }
						FDungeonEntry::FMechanic X;
						X.Name = M->GetStringField(TEXT("name"));
						M->TryGetStringField(TEXT("from"), X.From);
						M->TryGetStringField(TEXT("description"), X.Description);
						M->TryGetBoolField(TEXT("telegraph"), X.bTelegraph);
						Boss.Mechanics.Add(X);
					}
				}
				const TSharedPtr<FJsonObject>* Loot = nullptr;
				TArray<FString> Normal;
				if (B->TryGetObjectField(TEXT("loot"), Loot) && (*Loot)->TryGetStringArrayField(TEXT("normal"), Normal))
				{
					for (const FString& L : Normal) { Boss.Loot.Add(FName(*L)); }
				}
				D.Bosses.Add(Boss);
			}
		}
		Dungeons.Add(D);
	}
	Dungeons.Sort([](const FDungeonEntry& A, const FDungeonEntry& B) { return A.MinLevel != B.MinLevel ? A.MinLevel < B.MinLevel : A.Name < B.Name; });
	UE_LOG(LogPortalis, Display, TEXT("[Abenteuerführer] %d Dungeons geladen"), Dungeons.Num());
}

void UPortalisWindowsSubsystem::LoadChapters()
{
	// Kapitel der Geschichte (content-data/story): Name, Stufen, Zusammenfassung, Höhepunkt-Dungeon
	Chapters.Reset();
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(ContentDir(TEXT("story")) / TEXT("*.json")), true, false);
	for (const FString& F : Files)
	{
		TSharedPtr<FJsonObject> J = LoadJson(ContentDir(TEXT("story")) / F);
		if (!J) { continue; }
		FChapterEntry C;
		J->TryGetStringField(TEXT("id"), C.Id);
		J->TryGetStringField(TEXT("name"), C.Name);
		J->TryGetStringField(TEXT("summary"), C.Summary);
		J->TryGetStringField(TEXT("act"), C.Act);
		J->TryGetStringField(TEXT("climaxDungeon"), C.Dungeon);
		const TArray<TSharedPtr<FJsonValue>>* Range = nullptr;
		if (J->TryGetArrayField(TEXT("levelRange"), Range) && Range->Num() == 2)
		{
			C.MinLevel = (int32)(*Range)[0]->AsNumber();
			C.MaxLevel = (int32)(*Range)[1]->AsNumber();
		}
		Chapters.Add(C);
	}
	Chapters.Sort([](const FChapterEntry& A, const FChapterEntry& B) { return A.MinLevel != B.MinLevel ? A.MinLevel < B.MinLevel : A.Name < B.Name; });
}

TSharedRef<SWidget> UPortalisWindowsSubsystem::BuildGuide()
{
	TWeakObjectPtr<UPortalisWindowsSubsystem> Weak(this);
	SAssignNew(GuideTabBody, SBox);
	ShowTab(GuideTab);
	TSharedRef<SHorizontalBox> Tabs = SNew(SHorizontalBox);
	const FText Names[] = { LOCTEXT("TabDungeons", "Dungeons"), LOCTEXT("TabGeschichte", "Geschichte"), LOCTEXT("TabBegleiter", "Begleiter") };
	for (int32 t = 0; t < 3; ++t)
	{
		Tabs->AddSlot().AutoWidth().Padding(0, 0, 6, 8)
		[
			SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.OnClicked_Lambda([Weak, t]() { if (Weak.IsValid()) { Weak->ShowTab(t); } return FReply::Handled(); })
			[
				SNew(SBorder)
				.BorderImage_Lambda([Weak, t]() { return Weak.IsValid() && Weak->GuideTab == t ? Round(FLinearColor(0.42f, 0.30f, 0.13f, 0.95f), 5.f, Gold, 1.5f) : Round(FLinearColor(0.157f, 0.122f, 0.086f, 0.92f), 5.f, Edge, 1.f); })
				.Padding(FMargin(14, 5))
				[ Txt(Names[t], 13, Light) ]
			]
		];
	}
	TSharedRef<SWidget> Body = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[ Tabs ]
		+ SVerticalBox::Slot().FillHeight(1.f)[ GuideTabBody.ToSharedRef() ];
	return SNew(SBox)
		.Visibility_Lambda([]() { return bGuideOpen ? EVisibility::Visible : EVisibility::Collapsed; })
		.WidthOverride(1080.f).HeightOverride(680.f)
		[ Window(LOCTEXT("Fuehrer", "Abenteuerführer"), LOCTEXT("TasteJ", "J: schließen"), []() { bGuideOpen = false; }, Body) ];
}

void UPortalisWindowsSubsystem::ShowTab(int32 Tab)
{
	GuideTab = Tab;
	if (!GuideTabBody.IsValid())
	{
		return;
	}
	GuideTabBody->SetContent(Tab == 1 ? BuildStoryTab() : Tab == 2 ? BuildPetTab() : BuildDungeonTab());
}

TSharedRef<SWidget> UPortalisWindowsSubsystem::BuildDungeonTab()
{
	TWeakObjectPtr<UPortalisWindowsSubsystem> Weak(this);
	TSharedRef<SScrollBox> List = SNew(SScrollBox);
	for (int32 i = 0; i < Dungeons.Num(); ++i)
	{
		const FDungeonEntry& D = Dungeons[i];
		List->AddSlot().Padding(0, 2)
		[
			SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.OnClicked_Lambda([Weak, i]() { if (Weak.IsValid()) { Weak->ShowDungeon(i); } return FReply::Handled(); })
			[
				SNew(SBorder)
				.BorderImage_Lambda([Weak, i]() { const bool bSel = Weak.IsValid() && Weak->GuideSelected == i; return bSel ? Round(FLinearColor(0.42f, 0.30f, 0.13f, 0.95f), 5.f, Gold, 1.5f) : Round(FLinearColor(0.157f, 0.122f, 0.086f, 0.92f), 5.f, FLinearColor(0.667f, 0.47f, 0.235f, 1.f), 1.f); })
				.Padding(FMargin(10, 6))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ Txt(D.Name, 13, Light) ]
					+ SVerticalBox::Slot().AutoHeight()[ Txt(FString::Printf(TEXT("Stufe %d–%d  ·  %d Bosse"), D.MinLevel, D.MaxLevel, D.Bosses.Num()), 10, Dim, false) ]
				]
			]
		];
	}
	SAssignNew(GuidePage, SBox);
	ShowDungeon(GuideSelected);
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(280.f)[ List ] ]
		+ SHorizontalBox::Slot().FillWidth(1.f).Padding(14, 0, 0, 0)[ GuidePage.ToSharedRef() ];
}

TSharedRef<SWidget> UPortalisWindowsSubsystem::BuildStoryTab()
{
	// Geschichte: Kapitel mit Stufen; das eigene Startgebiet steht zuerst (Prolog des Volkes). Fortschritt kommt mit dem Questsystem (story_progress).
	const int32 Level = PortalisCharacters::LevelOf(PortalisCharacters::Active().Id);
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	Box->AddSlot().AutoHeight().Padding(0, 0, 0, 8)
	[ Txt(FText::Format(LOCTEXT("GeschichteKopf", "Deine Reise – Stufe {0}. Erledigte Kapitel werden markiert, sobald es das Questsystem gibt."), FText::AsNumber(Level)), 12, Dim, false) ];
	// Prolog-Kennung des eigenen Volkes (Daten: prolog-aldren, -ezhari, -rhimen, -velthari; Nerai folgt mit D-2)
	const FName People = PortalisCharacters::Active().PeopleId;
	const FString OwnPrologue = FString(TEXT("prolog-")) + (People == TEXT("mensch") ? TEXT("aldren") : *People.ToString());
	for (const FChapterEntry& C : Chapters)
	{
		const bool bPrologue = C.Id.StartsWith(TEXT("prolog-"));
		if (bPrologue && C.Id != OwnPrologue)
		{
			continue;   // Prologe anderer Völker gehören nicht zur eigenen Reise (Test T-1, PC 2)
		}
		const bool bNow = Level >= C.MinLevel && Level <= C.MaxLevel;
		const bool bLater = Level < C.MinLevel;
		Box->AddSlot().AutoHeight().Padding(0, 3)
		[
			SNew(SBorder)
			.BorderImage(Round(bNow ? FLinearColor(0.42f, 0.30f, 0.13f, 0.95f) : FLinearColor(0.157f, 0.122f, 0.086f, 0.92f), 5.f, bNow ? Gold : FLinearColor(0.667f, 0.47f, 0.235f, 1.f), bNow ? 1.5f : 1.f))
			.Padding(FMargin(12, 7))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[ Txt(FString::Printf(TEXT("%s   ·   Stufe %d–%d%s"), *C.Name, C.MinLevel, C.MaxLevel, bNow ? TEXT("   ·   jetzt") : TEXT("")), 13, bLater ? Dim : Light) ]
				+ SVerticalBox::Slot().AutoHeight()[ Txt(C.Summary, 11, Dim, false) ]
			]
		];
	}
	return SNew(SScrollBox) + SScrollBox::Slot()[ Box ];
}

TSharedRef<SWidget> UPortalisWindowsSubsystem::BuildPetTab()
{
	// Begleiter (Pets, Leitplanke 6): eigene Daten content-data/pets/, gesammelt in pet_collection – noch keine vorhanden
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[ Txt(LOCTEXT("BegleiterTitel", "Begleiter"), 18, Gold) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
		[ Txt(LOCTEXT("BegleiterText", "Hier erscheinen deine gesammelten Begleiter: ansehen, benennen, einen zum Mitlaufen auswählen. Die ersten Begleiter kommen mit den Tiermodellen und den Daten der Daten-KI (D-4)."), 12, Dim, false) ];
}

void UPortalisWindowsSubsystem::ShowDungeon(int32 Index)
{
	if (!GuidePage.IsValid() || !Dungeons.IsValidIndex(Index))
	{
		return;
	}
	GuideSelected = Index;
	const FDungeonEntry& D = Dungeons[Index];
	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	UPortalisInventorySubsystem* Inv = GI ? GI->GetSubsystem<UPortalisInventorySubsystem>() : nullptr;

	TSharedRef<SVerticalBox> Page = SNew(SVerticalBox);
	// Bild (Content/Slate/Fuehrer/<id>.jpg, z. B. Tour-Bild), falls vorhanden
	const FString ImgFile = FPaths::ProjectContentDir() / TEXT("Slate/Fuehrer") / (D.Id + TEXT(".jpg"));
	if (UTexture2D* Tex = FPaths::FileExists(ImgFile) ? FImageUtils::ImportFileAsTexture2D(ImgFile) : nullptr)
	{
		Images.Add(Tex);
		TSharedPtr<FSlateBrush> Brush = MakeShared<FSlateBrush>();
		Brush->SetResourceObject(Tex);
		Brush->ImageSize = FVector2D(Tex->GetSizeX(), Tex->GetSizeY());
		Brushes.Add(Brush);
		Page->AddSlot().AutoHeight().Padding(0, 0, 0, 8)[ SNew(SBox).HeightOverride(200.f)[ SNew(SImage).Image(Brush.Get()) ] ];
	}
	FString Diffs;
	for (const FString& Df : D.Difficulties) { Diffs += (Diffs.IsEmpty() ? TEXT("") : TEXT(", ")) + Df.Left(1).ToUpper() + Df.Mid(1); }
	Page->AddSlot().AutoHeight()[ Txt(D.Name, 22, Gold) ];
	Page->AddSlot().AutoHeight()[ Txt(FString::Printf(TEXT("Stufe %d–%d  ·  %d Spieler  ·  %s"), D.MinLevel, D.MaxLevel, D.GroupSize, *Diffs), 12, Light, false) ];
	if (!D.Description.IsEmpty()) { Page->AddSlot().AutoHeight().Padding(0, 6, 0, 4)[ Txt(D.Description, 12, Dim, false) ]; }

	for (const FDungeonEntry::FBoss& B : D.Bosses)
	{
		Page->AddSlot().AutoHeight().Padding(0, 12, 0, 2)[ Txt(B.Name, 16, Light) ];
		if (!B.Story.IsEmpty()) { Page->AddSlot().AutoHeight().Padding(0, 0, 0, 4)[ Txt(B.Story, 11, Dim, false) ]; }
		for (const FDungeonEntry::FMechanic& M : B.Mechanics)
		{
			const bool bHero = M.From != TEXT("normal") && !M.From.IsEmpty();
			const FString Head = FString::Printf(TEXT("•  %s%s%s"), *M.Name, bHero ? *FString::Printf(TEXT("  (ab %s)"), *M.From) : TEXT(""), M.bTelegraph ? TEXT("  – wird angekündigt") : TEXT(""));
			Page->AddSlot().AutoHeight().Padding(8, 1)[ Txt(Head, 11, bHero ? FLinearColor(1.f, 0.6f, 0.3f) : Light) ];
			Page->AddSlot().AutoHeight().Padding(22, 0, 0, 2)[ Txt(M.Description, 10, Dim, false) ];
		}
		if (B.Loot.Num() && Inv)
		{
			TSharedRef<SHorizontalBox> LootRow = SNew(SHorizontalBox);
			LootRow->AddSlot().AutoWidth().Padding(8, 0, 6, 0)[ Txt(LOCTEXT("Beute", "Beute:"), 11, Dim, false) ];
			for (const FName& L : B.Loot)
			{
				const FPortalisItemDef It = Inv->GetItem(L);
				LootRow->AddSlot().AutoWidth().Padding(0, 0, 10, 0)[ SNew(STextBlock).Font(Font(11)).ColorAndOpacity(It.QualityColor()).Text(It.Name).ToolTipText(It.Description) ];
			}
			Page->AddSlot().AutoHeight().Padding(0, 3, 0, 0)[ LootRow ];
		}
	}
	GuidePage->SetContent(SNew(SScrollBox) + SScrollBox::Slot()[ Page ]);
}

// ---------------------------------------------------------------------------------------------
// Händler
// ---------------------------------------------------------------------------------------------

void UPortalisWindowsSubsystem::LoadVendorData()
{
	MerchantNames.Reset();
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(ContentDir(TEXT("npcs")) / TEXT("*.json")), true, false);
	for (const FString& F : Files)
	{
		TSharedPtr<FJsonObject> J = LoadJson(ContentDir(TEXT("npcs")) / F);
		TArray<FString> Roles;
		if (J && J->TryGetStringArrayField(TEXT("roles"), Roles) && Roles.Contains(TEXT("haendler")))
		{
			MerchantNames.Add(J->GetStringField(TEXT("name")));
		}
	}
	// Grundauswahl, bis Händler eigene Warenlisten in den Daten haben (Aufgabe D-6): Proviant und einfache Ausrüstung
	VendorStock.Reset();
	const TCHAR* Food[] = { TEXT("reiseproviant"), TEXT("pilzsuppe"), TEXT("kaeferbrot"), TEXT("reifscheiben"), TEXT("gratsuppe") };
	for (const TCHAR* F : Food) { VendorStock.Add(F); }
	Files.Reset();
	IFileManager::Get().FindFiles(Files, *(ContentDir(TEXT("items")) / TEXT("*.json")), true, false);
	TArray<TPair<int32, FName>> Gear;
	for (const FString& F : Files)
	{
		TSharedPtr<FJsonObject> J = LoadJson(ContentDir(TEXT("items")) / F);
		const TSharedPtr<FJsonObject>* Eq = nullptr;
		FString Quality;
		int32 Req = 0;
		if (J && J->TryGetObjectField(TEXT("equipment"), Eq) && J->TryGetStringField(TEXT("quality"), Quality) && Quality == TEXT("normal")
			&& (*Eq)->TryGetNumberField(TEXT("requiredLevel"), Req) && Req <= 10)
		{
			Gear.Add({ Req, FName(*J->GetStringField(TEXT("id"))) });
		}
	}
	Gear.Sort([](const TPair<int32, FName>& A, const TPair<int32, FName>& B) { return A.Key != B.Key ? A.Key < B.Key : A.Value.LexicalLess(B.Value); });
	for (int32 i = 0; i < Gear.Num() && i < 11; ++i) { VendorStock.Add(Gear[i].Value); }
	UE_LOG(LogPortalis, Display, TEXT("[Händler] %d Händler in den Daten, %d Waren in der Grundauswahl"), MerchantNames.Num(), VendorStock.Num());
}

void UPortalisWindowsSubsystem::OnUnitInteract(UPortalisUnitComponent* Who, APawn* Player)
{
	if (APortalisMonster* Corpse = Who ? Cast<APortalisMonster>(Who->GetOwner()) : nullptr)
	{
		if (Corpse->HasLoot()) { OpenLoot(Corpse); }
		return;
	}
	if (!Who || Who->bHostile || !MerchantNames.Contains(Who->DisplayName.ToString()))
	{
		return;
	}
	Vendor = Who;
	VendorTab = 0;
	bVendorOpen = true;
	UPortalisInventorySubsystem::SetOpen(true);   // Taschen dazu öffnen, wie in MMOs üblich
	RebuildVendor();
	UE_LOG(LogPortalis, Display, TEXT("[Händler] %s geöffnet"), *Who->DisplayName.ToString());
}

TSharedRef<SWidget> UPortalisWindowsSubsystem::BuildVendor()
{
	TWeakObjectPtr<UPortalisWindowsSubsystem> Weak(this);
	SAssignNew(VendorBody, SBox);
	RebuildVendor();
	return SNew(SBox)
		.WidthOverride(400.f)
		.Visibility_Lambda([Weak]()
		{
			if (!bVendorOpen || !Weak.IsValid()) { return EVisibility::Collapsed; }
			// Weggehen schließt den Händler (9 m)
			const UPortalisUnitComponent* V = Weak->Vendor.Get();
			APlayerController* PC = Weak->GetWorld() ? Weak->GetWorld()->GetFirstPlayerController() : nullptr;
			if (!V || !V->GetOwner() || !PC || !PC->GetPawn() || FVector::Dist(V->GetOwner()->GetActorLocation(), PC->GetPawn()->GetActorLocation()) > 900.f)
			{
				bVendorOpen = false;
				return EVisibility::Collapsed;
			}
			return EVisibility::Visible;
		})
		[ VendorBody.ToSharedRef() ];
}

void UPortalisWindowsSubsystem::RebuildVendor()
{
	if (!VendorBody.IsValid() || !GetWorld())
	{
		return;
	}
	UGameInstance* GI = GetWorld()->GetGameInstance();
	UPortalisInventorySubsystem* Inv = GI ? GI->GetSubsystem<UPortalisInventorySubsystem>() : nullptr;
	if (!Inv)
	{
		return;
	}
	TWeakObjectPtr<UPortalisWindowsSubsystem> Weak(this);
	const int32 Level = PortalisCharacters::LevelOf(PortalisCharacters::Active().Id);
	auto Feedback = [Weak](const FText& Error)
	{
		if (Error.IsEmpty() || !Weak.IsValid()) { return; }
		UPortalisCombatSubsystem* C = Weak->GetWorld()->GetSubsystem<UPortalisCombatSubsystem>();
		UPortalisHUDSubsystem* Hud = Weak->GetWorld()->GetSubsystem<UPortalisHUDSubsystem>();
		if (C && Hud && C->GetPlayerUnit()) { Hud->AddFloatingText(C->GetPlayerUnit(), Error.ToString(), FLinearColor(1.f, 0.4f, 0.3f)); }
	};

	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	auto Row = [&](const FPortalisItemDef D, int32 Count, int64 Price, TFunction<void()> OnClick)   // Kopie: GetItem/GetMoney können die Liste umbauen (Absturz beim ersten Öffnen, PC 2)
	{
		const bool bAfford = Inv->GetMoney() >= Price;
		List->AddSlot().AutoHeight().Padding(0, 2)
		[
			SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").ToolTipText(D.Tooltip(Level))
			.OnClicked_Lambda([OnClick]() { OnClick(); return FReply::Handled(); })
			[
				SNew(SBorder).BorderImage(Round(FLinearColor(0.157f, 0.122f, 0.086f, 0.92f), 4.f, D.QualityColor() * 0.8f, 1.f)).Padding(FMargin(8, 4))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)
					[
						SNew(SBox).WidthOverride(32.f).HeightOverride(32.f)
						[ Inv->IconBrush(D) ? StaticCastSharedRef<SWidget>(SNew(SImage).Image(Inv->IconBrush(D))) : SNullWidget::NullWidget ]
					]
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[ SNew(STextBlock).Font(Font(12)).ColorAndOpacity(D.QualityColor()).Text(Count > 1 ? FText::Format(LOCTEXT("NameAnzahl", "{0} × {1}"), D.Name, FText::AsNumber(Count)) : D.Name) ]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[ Txt(UPortalisInventorySubsystem::FormatMoney(Price), 11, bAfford ? Gold : FLinearColor(1.f, 0.4f, 0.3f)) ]
				]
			]
		];
	};
	if (VendorTab == 0)
	{
		for (const FName& Id : VendorStock)
		{
			const FPortalisItemDef D = Inv->GetItem(Id);
			if (!D.bValid) { continue; }
			Row(D, 1, UPortalisInventorySubsystem::BuyPrice(D), [Weak, Id, Feedback]()
			{
				UPortalisInventorySubsystem* I = Weak.IsValid() && Weak->GetWorld()->GetGameInstance() ? Weak->GetWorld()->GetGameInstance()->GetSubsystem<UPortalisInventorySubsystem>() : nullptr;
				FText Error;
				if (I && !I->Buy(Id, Error)) { Feedback(Error); }
			});
		}
	}
	else
	{
		const auto& Back = Inv->GetBuyBack();
		if (Back.Num() == 0) { List->AddSlot().AutoHeight()[ Txt(LOCTEXT("NichtsVerkauft", "Du hast hier noch nichts verkauft."), 11, Dim, false) ]; }
		for (int32 i = 0; i < Back.Num(); ++i)
		{
			Row(Inv->GetItem(Back[i].Key.Id), Back[i].Key.Count, Back[i].Value, [Weak, i, Feedback]()
			{
				UPortalisInventorySubsystem* I = Weak.IsValid() && Weak->GetWorld()->GetGameInstance() ? Weak->GetWorld()->GetGameInstance()->GetSubsystem<UPortalisInventorySubsystem>() : nullptr;
				FText Error;
				if (I && !I->BuyBack(i, Error)) { Feedback(Error); }
			});
		}
	}

	auto Tab = [Weak](const FText& T, int32 Index, int32 Current)
	{
		return SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.OnClicked_Lambda([Weak, Index]() { if (Weak.IsValid()) { Weak->VendorTab = Index; Weak->RebuildVendor(); } return FReply::Handled(); })
			[
				SNew(SBorder).BorderImage(Current == Index ? Round(FLinearColor(0.42f, 0.30f, 0.13f, 0.95f), 5.f, Gold, 1.5f) : Round(FLinearColor(0.157f, 0.122f, 0.086f, 0.92f), 5.f, Edge, 1.f))
				.Padding(FMargin(12, 4))[ Txt(T, 12, Light) ]
			];
	};
	const UPortalisUnitComponent* V = Vendor.Get();
	const FText Title = V ? V->DisplayName : LOCTEXT("Haendler", "Händler");
	TSharedRef<SWidget> Body = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 6)[ Txt(V ? V->Title : FText::GetEmpty(), 11, Dim, false) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)[ Tab(LOCTEXT("Kaufen", "Kaufen"), 0, VendorTab) ]
			+ SHorizontalBox::Slot().AutoWidth()[ Tab(LOCTEXT("Rueckkauf", "Rückkauf"), 1, VendorTab) ]
		]
		+ SVerticalBox::Slot().AutoHeight()[ SNew(SBox).MaxDesiredHeight(460.f)[ SNew(SScrollBox) + SScrollBox::Slot()[ List ] ] ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)
		[ Txt(LOCTEXT("VerkaufHilfe", "Rechtsklick auf Gegenstände in den Taschen verkauft sie."), 10, Dim, false) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
		[ Txt(FText::Format(LOCTEXT("DeinGeld", "Dein Geld: {0}"), FText::FromString(UPortalisInventorySubsystem::FormatMoney(Inv->GetMoney()))), 13, Gold) ];
	VendorBody->SetContent(Window(Title, LOCTEXT("TasteEsc", "Esc: schließen"), []() { bVendorOpen = false; }, Body));
}

// ---------------------------------------------------------------------------------------------
// Beutefenster (Thomas 04.12.: „nicht automatisch die Beute bekommen, sondern aufheben“)
// ---------------------------------------------------------------------------------------------

void UPortalisWindowsSubsystem::OpenLoot(APortalisMonster* Corpse)
{
	LootCorpse = Corpse;
	bLootOpen = true;
	RebuildLoot();
	UE_LOG(LogPortalis, Display, TEXT("[Beute] Fenster: %s (%d Gegenstände, %lld Kupfer)"), *Corpse->Unit->DisplayName.ToString(), Corpse->Loot.Num(), Corpse->LootCopper);
}

void UPortalisWindowsSubsystem::TakeLoot(int32 Index)
{
	APortalisMonster* C = LootCorpse.Get();
	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	UPortalisInventorySubsystem* Inv = GI ? GI->GetSubsystem<UPortalisInventorySubsystem>() : nullptr;
	UPortalisCombatSubsystem* Combat = GetWorld()->GetSubsystem<UPortalisCombatSubsystem>();
	UPortalisHUDSubsystem* Hud = GetWorld()->GetSubsystem<UPortalisHUDSubsystem>();
	UPortalisUnitComponent* Me = Combat ? Combat->GetPlayerUnit() : nullptr;
	if (!C || !Inv)
	{
		return;
	}
	if (Index < 0)
	{
		if (C->LootCopper > 0)
		{
			Inv->AddMoney(C->LootCopper);
			if (Hud && Me) { Hud->AddFloatingText(Me, FString::Printf(TEXT("+ %s"), *UPortalisInventorySubsystem::FormatMoney(C->LootCopper)), FLinearColor(1.f, 0.85f, 0.35f)); }
			C->LootCopper = 0;
		}
	}
	else if (C->Loot.IsValidIndex(Index))
	{
		APortalisMonster::FLootEntry& E = C->Loot[Index];
		const FPortalisItemDef D = Inv->GetItem(E.Item);   // Kopie: Add kann die Liste umbauen
		const int32 Got = Inv->Add(E.Item, E.Count);
		if (Got > 0 && Hud && Me)
		{
			Hud->AddFloatingText(Me, Got > 1 ? FString::Printf(TEXT("+ %s × %d"), *D.Name.ToString(), Got) : FString::Printf(TEXT("+ %s"), *D.Name.ToString()), D.QualityColor());
		}
		if (Got > 0)
		{
			UE_LOG(LogPortalis, Display, TEXT("[Beute] aufgehoben: %s × %d"), *E.Item.ToString(), Got);
		}
		E.Count -= Got;
		if (E.Count > 0 && Hud && Me)
		{
			Hud->AddFloatingText(Me, LOCTEXT("TaschenVoll", "Deine Taschen sind voll.").ToString(), FLinearColor(1.f, 0.4f, 0.3f));
		}
	}
	C->LootChanged();
	if (!C->HasLoot())
	{
		bLootOpen = false;
	}
	RebuildLoot();
}

void UPortalisWindowsSubsystem::TakeAllLoot()
{
	APortalisMonster* C = LootCorpse.Get();
	if (!C)
	{
		return;
	}
	TakeLoot(-1);
	for (int32 i = C->Loot.Num() - 1; i >= 0; --i)
	{
		TakeLoot(i);
	}
}

TSharedRef<SWidget> UPortalisWindowsSubsystem::BuildLoot()
{
	TWeakObjectPtr<UPortalisWindowsSubsystem> Weak(this);
	SAssignNew(LootBody, SBox);
	return SNew(SBox)
		.WidthOverride(300.f)
		.Visibility_Lambda([Weak]()
		{
			if (!bLootOpen || !Weak.IsValid()) { return EVisibility::Collapsed; }
			const APortalisMonster* C = Weak->LootCorpse.Get();
			APlayerController* PC = Weak->GetWorld() ? Weak->GetWorld()->GetFirstPlayerController() : nullptr;
			if (!C || !C->HasLoot() || !PC || !PC->GetPawn() || FVector::Dist(C->GetActorLocation(), PC->GetPawn()->GetActorLocation()) > 600.f)
			{
				bLootOpen = false;
				return EVisibility::Collapsed;
			}
			return EVisibility::Visible;
		})
		[ LootBody.ToSharedRef() ];
}

void UPortalisWindowsSubsystem::RebuildLoot()
{
	const APortalisMonster* C = LootCorpse.Get();
	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	UPortalisInventorySubsystem* Inv = GI ? GI->GetSubsystem<UPortalisInventorySubsystem>() : nullptr;
	if (!LootBody.IsValid() || !C || !Inv)
	{
		return;
	}
	TWeakObjectPtr<UPortalisWindowsSubsystem> Weak(this);
	const int32 Level = PortalisCharacters::LevelOf(PortalisCharacters::Active().Id);
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	auto Row = [&](const FSlateBrush* Icon, const FText& Label, const FLinearColor& Color, const FText& Tip, int32 Index)
	{
		List->AddSlot().AutoHeight().Padding(0, 2)
		[
			SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").ToolTipText(Tip)
			.OnClicked_Lambda([Weak, Index]() { if (Weak.IsValid()) { Weak->TakeLoot(Index); } return FReply::Handled(); })
			[
				SNew(SBorder).BorderImage(Round(FLinearColor(0.157f, 0.122f, 0.086f, 0.92f), 4.f, Color * 0.8f, 1.f)).Padding(FMargin(8, 4))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 8, 0)
					[ SNew(SBox).WidthOverride(32.f).HeightOverride(32.f)[ Icon ? StaticCastSharedRef<SWidget>(SNew(SImage).Image(Icon)) : SNullWidget::NullWidget ] ]
					+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
					[ SNew(STextBlock).Font(Font(12)).ColorAndOpacity(Color).Text(Label) ]
				]
			]
		];
	};
	if (C->LootCopper > 0)
	{
		Row(nullptr, FText::FromString(UPortalisInventorySubsystem::FormatMoney(C->LootCopper)), Gold, FText::GetEmpty(), -1);
	}
	for (int32 i = 0; i < C->Loot.Num(); ++i)
	{
		const FPortalisItemDef D = Inv->GetItem(C->Loot[i].Item);   // Kopie (siehe Händler)
		const FText Name = D.bValid ? D.Name : FText::FromName(C->Loot[i].Item);
		Row(D.bValid ? Inv->IconBrush(D) : nullptr, C->Loot[i].Count > 1 ? FText::Format(LOCTEXT("BeuteAnzahl", "{0} × {1}"), Name, FText::AsNumber(C->Loot[i].Count)) : Name,
			D.bValid ? D.QualityColor() : Light, D.bValid ? D.Tooltip(Level) : FText::GetEmpty(), i);
	}
	TSharedRef<SWidget> Body = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[ List ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0).HAlign(HAlign_Center)
		[
			SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.OnClicked_Lambda([Weak]() { if (Weak.IsValid()) { Weak->TakeAllLoot(); } return FReply::Handled(); })
			[ SNew(SBorder).BorderImage(Round(FLinearColor(0.42f, 0.30f, 0.13f, 0.95f), 5.f, Gold, 1.5f)).Padding(FMargin(16, 5))[ Txt(LOCTEXT("AllesNehmen", "Alles nehmen (F)"), 12, Light) ] ]
		];
	LootBody->SetContent(Window(C->Unit->DisplayName, LOCTEXT("BeuteTaste", "Beute"), []() { bLootOpen = false; }, Body));
}

#undef LOCTEXT_NAMESPACE
