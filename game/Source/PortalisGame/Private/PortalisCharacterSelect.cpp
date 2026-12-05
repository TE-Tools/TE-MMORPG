#include "PortalisCharacterSelect.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "PortalisCharacters.h"
#include "PortalisOnline.h"
#include "PortalisLog.h"
#include "PortalisMMOCamera.h"
#include "GameFramework/Pawn.h"
#include "Misc/PackageName.h"
#include "DefaultMovementSet/InstantMovementEffects/BasicInstantMovementEffects.h"
#include "MoverComponent.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "ImageUtils.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PortalisCharacterSelect"

bool UPortalisCharacterSelectSubsystem::bOpen = false;
bool UPortalisCharacterSelectSubsystem::bRestorePending = false;
FTransform UPortalisCharacterSelectSubsystem::RestoreAt;

namespace
{
	// Karten, in denen nicht gespeichert wird (Instanzen): man kommt beim nächsten Einloggen am letzten Ort draußen heraus
	bool IsInstanceMap(const FString& Map) { return Map.Equals(TEXT("KalteKammer"), ESearchCase::IgnoreCase); }

	bool ParseLocation(const FString& Saved, FString& OutMap, FTransform& OutXf)
	{
		TArray<FString> P;
		Saved.ParseIntoArray(P, TEXT("|"));
		if (P.Num() < 5 || P[0].IsEmpty()) { return false; }
		OutMap = P[0];
		OutXf = FTransform(FRotator(0.f, FCString::Atof(*P[4]), 0.f), FVector(FCString::Atod(*P[1]), FCString::Atod(*P[2]), FCString::Atod(*P[3])));
		return true;
	}
}

namespace
{
	const FLinearColor Gold(0.95f, 0.8f, 0.45f);
	const FLinearColor TextCol(0.92f, 0.88f, 0.8f);
	const FLinearColor Dim(0.784f, 0.725f, 0.627f);
	const FLinearColor PanelCol(0.31f, 0.235f, 0.155f, 0.9f);   // UI-STIL.md

	// Gestalten je Geschlecht (Figuren des Game Animation Sample, portalis.Figur-Namen)
	const TCHAR* FemaleLooks[] = { TEXT("Echo"), TEXT("Quinn") };
	const TCHAR* MaleLooks[] = { TEXT("Twinblast"), TEXT("Kellan") };

	/** Titelschrift Cinzel (OFL, Content/Slate/Schrift/Cinzel.ttf, UI-STIL.md); ohne Datei die Standardschrift. */
	FSlateFontInfo TitleFont(int32 Size)
	{
		static const FString Path = FPaths::ProjectContentDir() / TEXT("Slate/Schrift/Cinzel.ttf");
		FSlateFontInfo F = FPaths::FileExists(Path) ? FSlateFontInfo(Path, Size) : FCoreStyle::GetDefaultFontStyle("Bold", Size);
		F.OutlineSettings.OutlineSize = 1;
		F.OutlineSettings.OutlineColor = FLinearColor(0.f, 0.f, 0.f, 0.85f);
		return F;
	}

	FSlateFontInfo SelFont(int32 Size, bool bBold = true)
	{
		FSlateFontInfo F = FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size);
		F.OutlineSettings.OutlineSize = 1;
		F.OutlineSettings.OutlineColor = FLinearColor(0, 0, 0, 0.8f);
		return F;
	}

	const FSlateBrush* Box(const FLinearColor& Fill, float Radius, const FLinearColor& Edge = FLinearColor::Transparent, float EdgeW = 0.f)
	{
		static TArray<TSharedPtr<FSlateRoundedBoxBrush>> Keep;
		Keep.Add(MakeShared<FSlateRoundedBoxBrush>(Fill, Radius, Edge, EdgeW));
		return Keep.Last().Get();
	}

	TSharedRef<SWidget> Label(const FText& Text, int32 Size, const FLinearColor& Color, bool bBold = true)
	{
		return SNew(STextBlock).Font(SelFont(Size, bBold)).ColorAndOpacity(Color).Text(Text).AutoWrapText(true);
	}

	UPortalisCharacterSelectSubsystem* Menu(UWorld* World)
	{
		return World ? World->GetSubsystem<UPortalisCharacterSelectSubsystem>() : nullptr;
	}

	FAutoConsoleCommandWithWorldAndArgs CmdSelect(TEXT("portalis.Charakterwahl"), TEXT("Charaktermenü öffnen/schließen; „portalis.Charakterwahl erstellen“ öffnet gleich das Erstellen"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UPortalisCharacterSelectSubsystem* S = Menu(World))
			{
				const bool bCreate = Args.Num() > 0 && Args[0].Equals(TEXT("erstellen"), ESearchCase::IgnoreCase);
				if (UPortalisCharacterSelectSubsystem::IsOpen() && !bCreate) { S->Hide(); } else { S->Hide(); S->Show(bCreate); }
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs CmdNew(TEXT("portalis.NeuerCharakter"), TEXT("Test: Charakter anlegen – portalis.NeuerCharakter Vorname Nachname volk klasse [Frau|Mann]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld*)
		{
			if (Args.Num() < 4) { return; }
			const bool bFemale = Args.Num() < 5 || !Args[4].Equals(TEXT("Mann"), ESearchCase::IgnoreCase);
			const FString First = Args[0], Last = Args[1];
			if (PortalisOnline::IsOnline())
			{
				PortalisOnline::Create(First, Last, FName(*Args[2]), FName(*Args[3]), bFemale ? TEXT("Quinn") : TEXT("Twinblast"), bFemale, [First, Last](FName Id, const FText& Error)
				{
					UE_LOG(LogPortalis, Display, TEXT("[Charaktermenü] Test-Anlage online %s %s: %s"), *First, *Last, Id.IsNone() ? *Error.ToString() : *Id.ToString());
				});
				return;
			}
			FText Error;
			const FName Id = PortalisCharacters::Create(First, Last, FName(*Args[2]), FName(*Args[3]), bFemale ? TEXT("Quinn") : TEXT("Twinblast"), bFemale, Error);
			UE_LOG(LogPortalis, Display, TEXT("[Charaktermenü] Test-Anlage %s %s: %s"), *First, *Last, Id.IsNone() ? *Error.ToString() : *Id.ToString());
		}));

	FAutoConsoleCommandWithWorldAndArgs CmdDelete(TEXT("portalis.CharakterLoeschen"), TEXT("Test: Charakter löschen – portalis.CharakterLoeschen Vorname Nachname (online über den Server)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld*)
		{
			if (Args.Num() < 2) { return; }
			const FString Full = Args[0] + TEXT(" ") + Args[1];
			const FPortalisCharacterDef* C = PortalisCharacters::All().FindByPredicate([&Full](const FPortalisCharacterDef& D) { return D.Name.ToString().Equals(Full, ESearchCase::IgnoreCase); });
			if (!C) { UE_LOG(LogPortalis, Warning, TEXT("[Charaktermenü] Test-Löschen: %s nicht gefunden"), *Full); return; }
			const FName Id = C->Id;
			if (PortalisOnline::IsOnline())
			{
				PortalisOnline::Delete(Id, [Full](const FText& Error)
				{
					UE_LOG(LogPortalis, Display, TEXT("[Charaktermenü] Test-Löschen online %s: %s"), *Full, Error.IsEmpty() ? TEXT("ok") : *Error.ToString());
				});
				return;
			}
			PortalisCharacters::Delete(Id);
			UE_LOG(LogPortalis, Display, TEXT("[Charaktermenü] Test-Löschen %s: ok"), *Full);
		}));

	FAutoConsoleCommandWithWorldAndArgs CmdPlay(TEXT("portalis.Spielen"), TEXT("Test: Charakter wählen und starten (Kennung, z. B. mensch)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			const FName Id(Args.Num() > 0 ? *Args[0] : TEXT("mensch"));
			if (PortalisOnline::IsOnline() && !PortalisOnline::IsSynced())
			{
				// Online erst die Liste vom Server holen (Startbefehl -ExecCmds kommt vor dem Charaktermenü)
				TWeakObjectPtr<UWorld> Weak(World);
				PortalisOnline::Sync([Weak, Id](bool)
				{
					if (UPortalisCharacterSelectSubsystem* S = Menu(Weak.Get())) { S->Play(Id); }
				});
				return;
			}
			if (UPortalisCharacterSelectSubsystem* S = Menu(World))
			{
				S->Play(Id);
			}
		}));
}

bool UPortalisCharacterSelectSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

TStatId UPortalisCharacterSelectSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UPortalisCharacterSelectSubsystem, STATGROUP_Tickables);
}

void UPortalisCharacterSelectSubsystem::Deinitialize()
{
	SaveLocation();   // Kartenwechsel oder Beenden: letzten Ort festhalten
	Hide();
	Super::Deinitialize();
}

void UPortalisCharacterSelectSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* World = GetWorld();
	if (!World || !World->HasBegunPlay())
	{
		return;
	}
	APlayerController* PC = World->GetFirstPlayerController();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	const double Now = World->GetTimeSeconds();
	if (Pawn && PawnSeenAt < 0.0) { PawnSeenAt = Now; }
	// Nach dem Einloggen an den gespeicherten Ort stellen – erst nach 1,5 s, damit die Gebietsfiguren am Kartenstart stehen
	if (bRestorePending && Pawn && Now - PawnSeenAt > 1.5)
	{
		bRestorePending = false;
		if (UMoverComponent* Mover = Pawn->FindComponentByClass<UMoverComponent>())
		{
			TSharedPtr<FTeleportEffect> T = MakeShared<FTeleportEffect>();
			T->TargetLocation = RestoreAt.GetLocation();
			T->bUseActorRotation = false;
			T->TargetRotation = RestoreAt.Rotator();
			Mover->QueueInstantMovementEffect(T);
		}
		else
		{
			Pawn->SetActorLocationAndRotation(RestoreAt.GetLocation(), RestoreAt.Rotator());
		}
		UE_LOG(LogPortalis, Display, TEXT("[Charaktermenü] weitergespielt am letzten Ort %s"), *RestoreAt.GetLocation().ToCompactString());
	}
	// Regelmäßig speichern, solange gespielt wird
	if (PortalisCharacters::ChosenThisSession() && !Widget.IsValid() && !bRestorePending && Now >= NextSave)
	{
		NextSave = Now + 5.0;
		SaveLocation();
	}
	if (Widget.IsValid() || PortalisCharacters::ChosenThisSession())
	{
		return;
	}
	const TCHAR* Cmd = FCommandLine::Get();
	if (FParse::Param(Cmd, TEXT("PortalisTour")) || FParse::Param(Cmd, TEXT("PortalisFilm")) || FParse::Param(Cmd, TEXT("PortalisOhneAuswahl")))
	{
		PortalisCharacters::ChosenThisSession() = true;
		return;
	}
	if (World->GetGameViewport() && World->GetFirstPlayerController())
	{
		Show();
	}
}

void UPortalisCharacterSelectSubsystem::Show(bool bCreatePage)
{
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (!Viewport || Widget.IsValid())
	{
		return;
	}
	bConfirmDelete = false;
	Selected = PortalisCharacters::Active().Id;
	Current = EPage::Select;
	bAutoCreate = false;
	if (bCreatePage || PortalisCharacters::All().Num() == 0)
	{
		StartCreate();
		bAutoCreate = !bCreatePage;   // nur geöffnet, weil die Liste leer war (online evtl. noch nicht geladen)
	}
	SAssignNew(Page, SBox);
	// Spielname mit Symbol über dem Menü (E64)
	TSharedRef<SWidget> Icon = SNullWidget::NullWidget;
	const FString IconFile = FPaths::ProjectContentDir() / TEXT("Slate/Logo/portalis_icon.png");
	if (UTexture2D* Tex = FPaths::FileExists(IconFile) ? FImageUtils::ImportFileAsTexture2D(IconFile) : nullptr)
	{
		Images.Add(Tex);
		TSharedPtr<FSlateBrush> B = MakeShared<FSlateBrush>();
		B->SetResourceObject(Tex);
		B->ImageSize = FVector2D(56, 56);
		Brushes.Add(TEXT("__icon"), B);
		Icon = SNew(SBox).WidthOverride(56.f).HeightOverride(56.f)[ SNew(SImage).Image(B.Get()) ];
	}
	TSharedRef<SWidget> Menu = SNew(SBorder)
		.BorderImage(Box(FLinearColor(0.12f, 0.085f, 0.05f, PortalisCharacters::IsMenuWorld(GetWorld()) ? 0.f : 0.55f), 0.f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 14)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 12, 0)[ Icon ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[ SNew(STextBlock).Font(TitleFont(24)).ColorAndOpacity(Gold).Text(LOCTEXT("Spielname", "Portalis – Way of Elements")) ]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Page.ToSharedRef() ]
		];
	// In der leeren Menü-Welt: gemaltes Portal als Hintergrund (tools/assets/ladebild_portal_malen.py)
	const FString Bg = FPaths::ProjectContentDir() / TEXT("Slate/Hintergrund/charakterwahl.jpg");
	if (PortalisCharacters::IsMenuWorld(GetWorld()) && FPaths::FileExists(Bg))
	{
		TSharedPtr<FSlateBrush> B = MakeShared<FSlateDynamicImageBrush>(FName(*FPaths::ConvertRelativePathToFull(Bg)), FVector2D(1920.f, 1080.f));
		Brushes.Add(TEXT("__hintergrund"), B);
		Widget = SNew(SOverlay)
			+ SOverlay::Slot()[ SNew(SScaleBox).Stretch(EStretch::ScaleToFill)[ SNew(SImage).Image(B.Get()) ] ]
			+ SOverlay::Slot()[ Menu ];
	}
	else
	{
		Widget = Menu;
	}
	Rebuild();
	Viewport->AddViewportWidgetContent(Widget.ToSharedRef(), 200);
	bOpen = true;
	APortalisMMOCamera::bSuspended = true;
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		PC->SetShowMouseCursor(true);
	}
	UE_LOG(LogPortalis, Display, TEXT("[Charaktermenü] geöffnet (%d Charaktere, aktiv: %s)"), PortalisCharacters::All().Num(), *PortalisCharacters::Active().Id.ToString());

	// Online (Launcher): Liste einmal vom Server holen, danach neu aufbauen
	if (PortalisOnline::IsOnline() && !PortalisOnline::IsSynced())
	{
		TWeakObjectPtr<UPortalisCharacterSelectSubsystem> Weak(this);
		PortalisOnline::Sync([Weak](bool bOk)
		{
			if (!Weak.IsValid() || !Weak->Widget.IsValid()) { return; }
			if (bOk)
			{
				if (PortalisCharacters::All().Num() == 0) { Weak->StartCreate(); }
				else if (Weak->Current == EPage::Create && Weak->bAutoCreate)
				{
					Weak->Current = EPage::Select;   // Erstellen war nur geöffnet, weil die Liste noch leer war
				}
				Weak->Selected = PortalisCharacters::Active().Id;
			}
			Weak->Rebuild();
		});
	}
}

void UPortalisCharacterSelectSubsystem::Hide()
{
	if (Widget.IsValid())
	{
		if (UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr)
		{
			Viewport->RemoveViewportWidgetContent(Widget.ToSharedRef());
		}
		Widget.Reset();
		Page.Reset();
		ListScroll.Reset();
	}
	if (bOpen)
	{
		bOpen = false;
		APortalisMMOCamera::bSuspended = false;
	}
}

void UPortalisCharacterSelectSubsystem::SaveLocation()
{
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!Pawn || !PortalisCharacters::ChosenThisSession() || bRestorePending || FParse::Param(FCommandLine::Get(), TEXT("PortalisTour")))
	{
		return;
	}
	const FString Map = UGameplayStatics::GetCurrentLevelName(World, true);
	if (Map.IsEmpty() || IsInstanceMap(Map))
	{
		return;
	}
	const FVector L = Pawn->GetActorLocation();
	const FString Value = FString::Printf(TEXT("%s|%.0f|%.0f|%.0f|%.0f"), *Map, L.X, L.Y, L.Z + 20.f, Pawn->GetActorRotation().Yaw);
	GConfig->SetString(*PortalisCharacters::Section(), TEXT("Ort"), *Value, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

void UPortalisCharacterSelectSubsystem::Logout()
{
	SaveLocation();
	UE_LOG(LogPortalis, Display, TEXT("[Charaktermenü] ausgeloggt: %s"), *PortalisCharacters::Active().Name.ToString());
	PortalisCharacters::ChosenThisSession() = false;
	Hide();
	// Zurück in die leere Menü-Welt (lädt sofort); dort öffnet sich die Auswahl von selbst
	UGameplayStatics::OpenLevel(GetWorld(), FName(PortalisCharacters::MenuMap()));
}

FString UPortalisCharacterSelectSubsystem::LastMap(FName CharId)
{
	FString Saved, Map;
	FTransform Xf;
	GConfig->GetString(*PortalisCharacters::SectionOf(CharId), TEXT("Ort"), Saved, GGameUserSettingsIni);
	return ParseLocation(Saved, Map, Xf) ? Map : FString();
}

void UPortalisCharacterSelectSubsystem::Play(FName Id)
{
	const FPortalisCharacterDef* Def = PortalisCharacters::All().FindByPredicate([Id](const FPortalisCharacterDef& C) { return C.Id == Id; });
	if (!Def || !Def->bPlayable)
	{
		return;
	}
	PortalisCharacters::SetActive(Id);
	PortalisCharacters::ChosenThisSession() = true;
	GConfig->SetString(TEXT("Portalis.Reise"), TEXT("Ankunft"), TEXT(""), GGameUserSettingsIni);
	// Weiterspielen, wo man ausgeloggt hat – sonst in der Heimat beginnen
	FString Map = Def->Map, Saved;
	FTransform Xf;
	GConfig->GetString(*PortalisCharacters::SectionOf(Id), TEXT("Ort"), Saved, GGameUserSettingsIni);
	FString SavedMap;
	if (ParseLocation(Saved, SavedMap, Xf) && !IsInstanceMap(SavedMap) && FPackageName::DoesPackageExist(TEXT("/Game/Portalis/Maps/") + SavedMap))
	{
		Map = SavedMap;
		RestoreAt = Xf;
		bRestorePending = true;
	}
	else
	{
		bRestorePending = false;
	}
	UE_LOG(LogPortalis, Display, TEXT("[Charaktermenü] spielen: %s → %s%s"), *Def->Name.ToString(), *Map, bRestorePending ? TEXT(" (letzter Ort)") : TEXT(" (Heimat)"));
	Hide();
	// Online (Launcher): über den Zonenserver mit den anderen Spielern (E69). Den Ort setzt dann der Server.
	// Läuft für das Gebiet kein Server, lädt PortalisOnline::Travel die Karte wie bisher allein (dann gilt der letzte Ort).
	if (PortalisOnline::Travel(GetWorld(), Map))
	{
		return;
	}
	// Immer neu laden: Figur, Fähigkeiten und Fortschritt gehören zum Charakter
	UGameplayStatics::OpenLevel(GetWorld(), FName(*Map));
}

void UPortalisCharacterSelectSubsystem::Rebuild()
{
	if (Page.IsValid())
	{
		Page->SetContent(Current == EPage::Select ? BuildSelect() : BuildCreate());
	}
}

const FSlateBrush* UPortalisCharacterSelectSubsystem::ImageBrush(const FString& Image)
{
	if (TSharedPtr<FSlateBrush>* Found = Brushes.Find(Image))
	{
		return Found->IsValid() ? Found->Get() : nullptr;
	}
	TSharedPtr<FSlateBrush> Brush;
	const FString File = FPaths::ProjectContentDir() / TEXT("Slate/Portal") / (Image + TEXT(".jpg"));
	if (UTexture2D* Tex = FPaths::FileExists(File) ? FImageUtils::ImportFileAsTexture2D(File) : nullptr)
	{
		Images.Add(Tex);
		Brush = MakeShared<FSlateBrush>();
		Brush->SetResourceObject(Tex);
		Brush->ImageSize = FVector2D(Tex->GetSizeX(), Tex->GetSizeY());
	}
	Brushes.Add(Image, Brush);
	return Brush.Get();
}

// ---------------------------------------------------------------------------------------------
// Charakterauswahl
// ---------------------------------------------------------------------------------------------

TSharedRef<SWidget> UPortalisCharacterSelectSubsystem::BuildSelect()
{
	TWeakObjectPtr<UPortalisCharacterSelectSubsystem> Weak(this);
	const TArray<FPortalisCharacterDef>& Chars = PortalisCharacters::All();
	const FPortalisCharacterDef* Sel = Chars.FindByPredicate([this](const FPortalisCharacterDef& C) { return C.Id == Selected; });
	if (!Sel && Chars.Num() > 0)
	{
		Sel = &Chars[0];
		Selected = Sel->Id;
	}

	// --- Liste links ---
	// Ein Klick wählt den Charakter und zeigt rechts die Vorschau; Doppelklick (oder „Beitreten“ unten) startet das Spiel.
	// Die Scrollposition bleibt beim Neuaufbau erhalten, damit die Liste bei einem Klick nicht nach oben springt.
	const float OldScroll = ListScroll.IsValid() ? ListScroll->GetScrollOffset() : 0.f;
	TSharedRef<SScrollBox> List = SNew(SScrollBox);
	ListScroll = List;
	TSharedPtr<SWidget> SelEntry;
	for (const FPortalisCharacterDef& C : Chars)
	{
		const FName Id = C.Id;
		const bool bSel = Sel && Sel->Id == Id;
		TSharedRef<SWidget> Entry =
			SNew(SBorder)
			.BorderImage(Box(bSel ? FLinearColor(0.42f, 0.30f, 0.13f, 0.95f) : FLinearColor(0.157f, 0.122f, 0.086f, 0.92f), 6.f, bSel ? Gold : C.Color * 0.6f, bSel ? 2.f : 1.f))
			.Padding(FMargin(12, 8))
			.ToolTipText(LOCTEXT("EintragTipp", "Klick: Vorschau  ·  Doppelklick: Beitreten"))
			.OnMouseButtonDown_Lambda([Weak, Id](const FGeometry&, const FPointerEvent& E)
			{
				if (E.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); }
				// Einfacher Klick: nur auswählen und Vorschau zeigen – nicht starten
				if (Weak.IsValid() && Weak->Selected != Id && !Weak->bBusy)
				{
					Weak->Selected = Id;
					Weak->bConfirmDelete = false;
					Weak->Rebuild();
				}
				return FReply::Handled();
			})
			.OnMouseDoubleClick_Lambda([Weak, Id](const FGeometry&, const FPointerEvent& E)
			{
				if (E.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); }
				// Doppelklick: einloggen (Play bleibt der einzige Weg ins Spiel)
				if (Weak.IsValid() && !Weak->bBusy && !Weak->bConfirmDelete)
				{
					Weak->Selected = Id;
					Weak->Play(Id);
				}
				return FReply::Handled();
			})
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 10, 0)
				[ SNew(SBox).WidthOverride(6.f)[ SNew(SBorder).BorderImage(Box(C.Color, 3.f)) ] ]
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ Label(C.Name, 18, bSel ? Gold : TextCol) ]
					+ SVerticalBox::Slot().AutoHeight()
					[ Label(FText::Format(LOCTEXT("Zeile", "Stufe {0}  ·  {1}  ·  {2}"), FText::AsNumber(PortalisCharacters::LevelOf(Id)), C.ClassName, C.People), 11, C.Color, false) ]
					+ SVerticalBox::Slot().AutoHeight()
					[ Label(!C.bPlayable ? C.NotYet : (LastMap(C.Id).IsEmpty() ? C.Home : FText::Format(LOCTEXT("ZuletztIn", "Zuletzt in: {0}"), FText::FromString(LastMap(C.Id)))), 10, Dim, false) ]
				]
			];
		if (bSel) { SelEntry = Entry; }
		List->AddSlot().Padding(0, 3)[ Entry ];
	}
	List->SetScrollOffset(OldScroll);
	if (SelEntry.IsValid())
	{
		List->ScrollDescendantIntoView(SelEntry, false);   // vorgewählter (zuletzt gespielter) Charakter sichtbar
	}
	const bool bRoom = Chars.Num() < PortalisCharacters::MaxCharacters;

	TSharedRef<SVerticalBox> Left = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
		[ Label(FText::Format(LOCTEXT("Liste", "Deine Charaktere  ({0}/{1})"), FText::AsNumber(Chars.Num()), FText::AsNumber(PortalisCharacters::MaxCharacters)), 15, Gold) ]
		// Online (Launcher): mit welchem Konto/Server, oder was schiefging
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
		[
			PortalisOnline::IsOnline()
			? Label(!PortalisOnline::LastError().IsEmpty() ? PortalisOnline::LastError()
				: !PortalisOnline::IsSynced() ? LOCTEXT("OnlineLaedt", "Verbinde mit dem Server …")
				: FText::Format(LOCTEXT("OnlineKonto", "Online als {0}"), FText::FromString(PortalisOnline::Account())),
				11, !PortalisOnline::LastError().IsEmpty() ? FLinearColor(0.95f, 0.45f, 0.35f) : TextCol, false)
			: SNullWidget::NullWidget
		]
		+ SVerticalBox::Slot().FillHeight(1.f)[ List ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)
		[
			SNew(SButton).IsEnabled(bRoom).HAlign(HAlign_Center).ContentPadding(FMargin(10, 10))
			.ButtonColorAndOpacity(FLinearColor(1.f, 0.78f, 0.3f))
			.OnClicked_Lambda([Weak]() { if (Weak.IsValid()) { Weak->StartCreate(); Weak->Rebuild(); } return FReply::Handled(); })
			[ Label(bRoom ? LOCTEXT("Neu", "+  Neuen Charakter erstellen") : LOCTEXT("Voll", "Höchstens 10 Charaktere"), 14, FLinearColor::White) ]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
		[
			SNew(SButton).HAlign(HAlign_Center).ContentPadding(FMargin(10, 6))
			.OnClicked_Lambda([Weak]() { if (Weak.IsValid()) { UKismetSystemLibrary::QuitGame(Weak.Get(), Weak->GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, false); } return FReply::Handled(); })
			[ Label(LOCTEXT("Beenden", "Spiel beenden"), 12, TextCol, false) ]
		];

	// --- Ansicht rechts ---
	TSharedRef<SWidget> Right = SNullWidget::NullWidget;
	if (Sel)
	{
		const FName Id = Sel->Id;
		const FSlateBrush* Img = ImageBrush(Sel->Image);
		const FPortalisPeopleDef* P = PortalisCharacters::FindPeople(Sel->PeopleId);
		const FPortalisClassDef* Cl = PortalisCharacters::FindClass(Sel->ClassId);
		TSharedRef<SWidget> Picture = Img
			? StaticCastSharedRef<SWidget>(SNew(SImage).Image(Img))
			: StaticCastSharedRef<SWidget>(SNew(SBorder).BorderImage(Box(Sel->Color * 0.35f, 6.f)));
		const FText Name = Sel->Name;
		Right = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBox).WidthOverride(700.f).HeightOverride(394.f)
				[
					SNew(SOverlay)
					+ SOverlay::Slot()[ Picture ]
					+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(10.f)
					[ SNew(SBorder).BorderImage(Box(Sel->Color * 0.85f, 4.f)).Padding(FMargin(10, 3))[ Label(Sel->Element, 13, FLinearColor::Black) ] ]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 0)[ Label(Sel->Name, 32, Gold) ]
			// Vorschau: Volk, Skillung (Beiname je Volk, E65) und Stufe
			+ SVerticalBox::Slot().AutoHeight()
			[ Label(FText::Format(LOCTEXT("VolkSkillung", "{0}  ·  Skillung: {1} ({2})  ·  Stufe {3}"), Sel->People, PortalisCharacters::SpecName(Sel->PeopleId, Sel->ClassId), Sel->Role, FText::AsNumber(PortalisCharacters::LevelOf(Id))), 15, Sel->Color) ]
			// Heimat und – falls schon gespielt – der letzte Ort
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0)
			[
				Label(LastMap(Id).IsEmpty()
					? FText::Format(LOCTEXT("HeimatNeu", "Heimat: {0}  ·  noch nicht gespielt"), Sel->Home)
					: FText::Format(LOCTEXT("HeimatZuletzt", "Heimat: {0}  ·  Zuletzt in: {1}"), Sel->Home, FText::FromString(LastMap(Id))),
					12, TextCol, false)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
			[ Label(P ? P->Description : FText::GetEmpty(), 12, Dim, false) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 0)
			[ Label(Cl ? Cl->Description : FText::GetEmpty(), 12, Dim, false) ]
			+ SVerticalBox::Slot().FillHeight(1.f)[ SNullWidget::NullWidget ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[ Label(Sel->bPlayable ? LOCTEXT("Hinweis", "Doppelklick auf den Charakter oder unten „Beitreten“ startet das Spiel.") : Sel->NotYet, 11, Dim, false) ]
				+ SHorizontalBox::Slot().AutoWidth().Padding(12, 0, 0, 0)
				[
					SNew(SButton).HAlign(HAlign_Center).VAlign(VAlign_Center).ContentPadding(FMargin(16, 12))
					.ButtonColorAndOpacity(FLinearColor(0.35f, 0.1f, 0.08f))
					.OnClicked_Lambda([Weak]() { if (Weak.IsValid()) { Weak->bConfirmDelete = true; Weak->Rebuild(); } return FReply::Handled(); })
					[ Label(LOCTEXT("Loeschen", "Löschen"), 13, FLinearColor::White, false) ]
				]
			];
		if (bConfirmDelete)
		{
			Right = SNew(SOverlay)
				+ SOverlay::Slot()[ Right ]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(SBorder).BorderImage(Box(FLinearColor(0.08f, 0.03f, 0.02f, 0.97f), 10.f, FLinearColor(0.8f, 0.2f, 0.15f), 2.f)).Padding(24.f)
					[
						SNew(SBox).WidthOverride(460.f)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()[ Label(FText::Format(LOCTEXT("FrageLoeschen", "{0} wirklich löschen?"), Name), 22, Gold) ]
							+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 16)
							[ Label(LOCTEXT("FrageText", "Stufe, Erfahrung, Aktionsleiste und Taschen gehen verloren. Das lässt sich nicht rückgängig machen."), 13, TextCol, false) ]
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(SHorizontalBox)
								+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0, 0, 6, 0)
								[
									SNew(SButton).HAlign(HAlign_Center).ContentPadding(FMargin(10, 10)).ButtonColorAndOpacity(FLinearColor(0.6f, 0.12f, 0.08f))
									.OnClicked_Lambda([Weak, Id]()
									{
										if (Weak.IsValid() && PortalisOnline::IsOnline())
										{
											// Online: erst auf dem Server löschen, dann lokal
											if (Weak->bBusy) { return FReply::Handled(); }
											Weak->bBusy = true;
											PortalisOnline::Delete(Id, [Weak, Id](const FText& Error)
											{
												if (!Weak.IsValid()) { return; }
												Weak->bBusy = false;
												Weak->bConfirmDelete = false;
												if (Error.IsEmpty())
												{
													UE_LOG(LogPortalis, Display, TEXT("[Charaktermenü] online gelöscht: %s"), *Id.ToString());
													Weak->Selected = NAME_None;
													if (PortalisCharacters::All().Num() == 0) { Weak->StartCreate(); }
												}
												else
												{
													UE_LOG(LogPortalis, Warning, TEXT("[Charaktermenü] Löschen abgelehnt: %s"), *Error.ToString());
												}
												if (Weak->Widget.IsValid()) { Weak->Rebuild(); }
											});
										}
										else if (Weak.IsValid())
										{
											UE_LOG(LogPortalis, Display, TEXT("[Charaktermenü] gelöscht: %s"), *Id.ToString());
											PortalisCharacters::Delete(Id);
											Weak->bConfirmDelete = false;
											Weak->Selected = NAME_None;
											if (PortalisCharacters::All().Num() == 0) { Weak->StartCreate(); }
											Weak->Rebuild();
										}
										return FReply::Handled();
									})
									[ Label(LOCTEXT("JaLoeschen", "Ja, löschen"), 14, FLinearColor::White) ]
								]
								+ SHorizontalBox::Slot().FillWidth(1.f).Padding(6, 0, 0, 0)
								[
									SNew(SButton).HAlign(HAlign_Center).ContentPadding(FMargin(10, 10))
									.OnClicked_Lambda([Weak]() { if (Weak.IsValid()) { Weak->bConfirmDelete = false; Weak->Rebuild(); } return FReply::Handled(); })
									[ Label(LOCTEXT("Abbrechen", "Abbrechen"), 14, TextCol) ]
								]
							]
						]
					]
				];
		}
	}

	const bool bCanEnter = Sel && Sel->bPlayable && !bConfirmDelete && !bBusy;
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 20)
		[ SNew(STextBlock).Font(TitleFont(34)).ColorAndOpacity(Gold).Text(LOCTEXT("TitelAuswahl", "Charakterauswahl")) ]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBorder).BorderImage(Box(PanelCol, 10.f, Gold, 1.5f)).Padding(14.f)
				[ SNew(SBox).WidthOverride(380.f).HeightOverride(640.f)[ Left ] ]
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(20, 0, 0, 0)
			[
				SNew(SBorder).BorderImage(Box(PanelCol, 10.f, Gold, 1.5f)).Padding(14.f)
				[ SNew(SBox).WidthOverride(700.f).HeightOverride(640.f)[ Right ] ]
			]
		]
		// „Beitreten“ unten: startet den gewählten Charakter (gesperrt ohne Auswahl, bei „bald spielbar“ und während der Löschfrage)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 16, 0, 0)
		[
			SNew(SBox).WidthOverride(380.f)
			[
				SNew(SButton).IsEnabled(bCanEnter).HAlign(HAlign_Center).ContentPadding(FMargin(10, 12))
				.ButtonColorAndOpacity(FLinearColor(1.5f, 1.1f, 0.35f))
				.OnClicked_Lambda([Weak]()
				{
					if (Weak.IsValid() && !Weak->bBusy && !Weak->Selected.IsNone()) { Weak->Play(Weak->Selected); }
					return FReply::Handled();
				})
				[ SNew(STextBlock).Font(TitleFont(20)).ColorAndOpacity(FLinearColor::White).Text(Sel && !Sel->bPlayable ? Sel->NotYet : LOCTEXT("Beitreten", "Beitreten")) ]
			]
		];
}

// ---------------------------------------------------------------------------------------------
// Charakter erstellen
// ---------------------------------------------------------------------------------------------

void UPortalisCharacterSelectSubsystem::StartCreate()
{
	Current = EPage::Create;
	bConfirmDelete = false;
	CreateError = FText::GetEmpty();
	ChoosePeople(PortalisCharacters::Peoples()[0].Id);
}

void UPortalisCharacterSelectSubsystem::ChoosePeople(FName People)
{
	NewPeople = People;
	NewAppearance = FPortalisLook();
	const FPortalisPeopleDef* P = PortalisCharacters::FindPeople(People);
	NewClass = P && P->Classes.Num() ? P->Classes[0] : FName(TEXT("nahkampf"));
	RandomizeName();
}

void UPortalisCharacterSelectSubsystem::RandomizeName()
{
	// Zufälligen freien Namen aus Vor- und Nachnamen des Volkes wählen (einige Versuche gegen Doppelte)
	for (int32 i = 0; i < 20; ++i)
	{
		NewFirst = PortalisCharacters::RandomFirstName(NewPeople, bNewFemale);
		NewLast = PortalisCharacters::RandomSurname(NewPeople);
		if (PortalisCharacters::ValidateName(NewFirst, NewLast).IsEmpty()) { break; }
	}
	CreateError = FText::GetEmpty();
}

void UPortalisCharacterSelectSubsystem::DoCreate()
{
	const FString Look = bNewFemale ? FemaleLooks[NewLook % 2] : MaleLooks[NewLook % 2];
	if (PortalisOnline::IsOnline())
	{
		// Online: der Server vergibt die Kennung und prüft, ob der Name auf dem ganzen Server frei ist
		if (bBusy) { return; }
		bBusy = true;
		CreateError = LOCTEXT("WirdAngelegt", "Wird auf dem Server angelegt …");
		Rebuild();
		TWeakObjectPtr<UPortalisCharacterSelectSubsystem> Weak(this);
		const FString First = NewFirst.TrimStartAndEnd(), Last = NewLast.TrimStartAndEnd();
		PortalisOnline::Create(First, Last, NewPeople, NewClass, Look, bNewFemale, [Weak, First, Last, Look](FName Id, const FText& Error)
		{
			if (!Weak.IsValid()) { return; }
			Weak->bBusy = false;
			Weak->CreateError = Error;
			if (!Id.IsNone())
			{
				PortalisCharacters::SetLook(Id, Weak->NewAppearance);
				UE_LOG(LogPortalis, Display, TEXT("[Charaktermenü] online erstellt: %s %s (%s, %s, %s) → %s"), *First, *Last,
					*Weak->NewPeople.ToString(), *Weak->NewClass.ToString(), *Look, *Id.ToString());
				Weak->Selected = Id;
				Weak->Current = EPage::Select;
				Weak->bAutoCreate = false;
			}
			if (Weak->Widget.IsValid()) { Weak->Rebuild(); }
		});
		return;
	}
	const FName Id = PortalisCharacters::Create(NewFirst.TrimStartAndEnd(), NewLast.TrimStartAndEnd(), NewPeople, NewClass, Look, bNewFemale, CreateError);
	if (Id.IsNone())
	{
		Rebuild();
		return;
	}
	PortalisCharacters::SetLook(Id, NewAppearance);
	UE_LOG(LogPortalis, Display, TEXT("[Charaktermenü] erstellt: %s %s (%s, %s, %s, Haut %d, Leuchten %d/%d, Größe %d)"), *NewFirst, *NewLast, *NewPeople.ToString(), *NewClass.ToString(), *Look,
		NewAppearance.Skin, NewAppearance.Glow, NewAppearance.Strength, NewAppearance.Height);
	Selected = Id;
	Current = EPage::Select;
	Rebuild();
}

TSharedRef<SWidget> UPortalisCharacterSelectSubsystem::BuildCreate()
{
	TWeakObjectPtr<UPortalisCharacterSelectSubsystem> Weak(this);
	const FPortalisPeopleDef* P = PortalisCharacters::FindPeople(NewPeople);
	const FPortalisClassDef* Cl = PortalisCharacters::FindClass(NewClass);

	auto Heading = [](const FText& T) { return SNew(SBox).Padding(FMargin(0, 14, 0, 6))[ Label(T, 15, Gold) ]; };

	// 1. Volk
	TSharedRef<SHorizontalBox> PeopleRow = SNew(SHorizontalBox);
	for (const FPortalisPeopleDef& Q : PortalisCharacters::Peoples())
	{
		const FName Id = Q.Id;
		const bool bSel = Id == NewPeople;
		const FSlateBrush* Img = ImageBrush(Q.Image);
		TSharedRef<SWidget> Picture = Img
			? StaticCastSharedRef<SWidget>(SNew(SImage).Image(Img).ColorAndOpacity(Q.bPlayable ? FLinearColor::White : FLinearColor(0.4f, 0.4f, 0.4f)))
			: StaticCastSharedRef<SWidget>(SNew(SBorder).BorderImage(Box(Q.Color * 0.3f, 4.f)));
		PeopleRow->AddSlot().AutoWidth().Padding(0, 0, 10, 0)
		[
			SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.OnClicked_Lambda([Weak, Id]() { if (Weak.IsValid()) { Weak->ChoosePeople(Id); Weak->Rebuild(); } return FReply::Handled(); })
			[
				SNew(SBorder).BorderImage(Box(FLinearColor(0.157f, 0.122f, 0.086f, 0.92f), 8.f, bSel ? Gold : Q.Color * 0.6f, bSel ? 3.f : 1.f)).Padding(6.f)
				[
					SNew(SBox).WidthOverride(196.f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SBox).HeightOverride(110.f)
							[
								SNew(SOverlay)
								+ SOverlay::Slot()[ Picture ]
								+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(5.f)
								[ SNew(SBorder).BorderImage(Box(Q.Color * 0.85f, 4.f)).Padding(FMargin(7, 1))[ Label(Q.Element, 11, FLinearColor::Black) ] ]
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(2, 6, 2, 0)[ Label(Q.Name, 15, bSel ? Gold : TextCol) ]
						+ SVerticalBox::Slot().AutoHeight().Padding(2, 0, 2, 2)[ Label(Q.bPlayable ? Q.Home : LOCTEXT("BaldVolk", "bald spielbar"), 10, Dim, false) ]
					]
				]
			]
		];
	}

	// 2. Klasse
	TSharedRef<SVerticalBox> ClassList = SNew(SVerticalBox);
	if (P)
	{
		for (const FName& CId : P->Classes)
		{
			const FPortalisClassDef* C = PortalisCharacters::FindClass(CId);
			if (!C) { continue; }
			const bool bSel = CId == NewClass;
			ClassList->AddSlot().AutoHeight().Padding(0, 3)
			[
				SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder")
				.OnClicked_Lambda([Weak, CId]() { if (Weak.IsValid()) { Weak->NewClass = CId; Weak->CreateError = FText::GetEmpty(); Weak->Rebuild(); } return FReply::Handled(); })
				[
					SNew(SBorder).BorderImage(Box(bSel ? FLinearColor(0.42f, 0.30f, 0.13f, 0.95f) : FLinearColor(0.157f, 0.122f, 0.086f, 0.92f), 6.f, bSel ? Gold : FLinearColor(0.667f, 0.47f, 0.235f, 1.f), bSel ? 2.f : 1.f))
					.Padding(FMargin(12, 7))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[ Label(FText::Format(LOCTEXT("KlasseRolle", "{0}  ·  {1}"), PortalisCharacters::SpecName(NewPeople, CId), C->Role), 14, bSel ? Gold : TextCol) ]
						+ SVerticalBox::Slot().AutoHeight()[ Label(C->bPlayable ? C->Description : LOCTEXT("KlasseNochNicht", "Noch in Arbeit"), 10, Dim, false) ]
					]
				]
			];
		}
	}

	// 3. Gestalt
	auto Toggle = [Weak](const FText& T, bool bOn, TFunction<void(UPortalisCharacterSelectSubsystem*)> Do)
	{
		return SNew(SButton).HAlign(HAlign_Center).ContentPadding(FMargin(14, 7))
			.ButtonColorAndOpacity(bOn ? FLinearColor(1.7f, 1.25f, 0.45f) : FLinearColor(0.35f, 0.32f, 0.28f))
			.OnClicked_Lambda([Weak, Do]() { if (Weak.IsValid()) { Do(Weak.Get()); Weak->Rebuild(); } return FReply::Handled(); })
			[ Label(T, 13, FLinearColor::White) ];
	};
	TSharedRef<SWidget> Looks = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)
			[ Toggle(LOCTEXT("Frau", "Frau"), bNewFemale, [](UPortalisCharacterSelectSubsystem* S) { if (!S->bNewFemale) { S->bNewFemale = true; S->RandomizeName(); } }) ]
			+ SHorizontalBox::Slot().AutoWidth()
			[ Toggle(LOCTEXT("Mann", "Mann"), !bNewFemale, [](UPortalisCharacterSelectSubsystem* S) { if (S->bNewFemale) { S->bNewFemale = false; S->RandomizeName(); } }) ]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 6, 0)
			[ Toggle(LOCTEXT("Gestalt1", "Gestalt 1"), NewLook == 0, [](UPortalisCharacterSelectSubsystem* S) { S->NewLook = 0; }) ]
			+ SHorizontalBox::Slot().AutoWidth()
			[ Toggle(LOCTEXT("Gestalt2", "Gestalt 2"), NewLook == 1, [](UPortalisCharacterSelectSubsystem* S) { S->NewLook = 1; }) ]
		];

	// Aussehen (Thomas, 01.12.: „Feuer mehr wie Feuer, Wasser mehr Wasser … mehr Details in der Charaktererstellung“)
	const FPortalisLookOptions& Opt = PortalisCharacters::LookOptions(NewPeople);
	const FPortalisLook& A = NewAppearance;
	auto Swatches = [Weak](const TArray<TPair<FText, FLinearColor>>& List, int32 Current, bool bGlow)
	{
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		for (int32 i = 0; i < List.Num(); ++i)
		{
			const bool bSel = i == Current;
			const FLinearColor Col = List[i].Value;
			Row->AddSlot().AutoWidth().Padding(0, 0, 6, 0)
			[
				SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").ToolTipText(List[i].Key)
				.OnClicked_Lambda([Weak, i, bGlow]() { if (Weak.IsValid()) { (bGlow ? Weak->NewAppearance.Glow : Weak->NewAppearance.Skin) = i; Weak->Rebuild(); } return FReply::Handled(); })
				[
					SNew(SBox).WidthOverride(34.f).HeightOverride(34.f)
					[ SNew(SBorder).BorderImage(Box(Col, 17.f, bSel ? Gold : FLinearColor(0.1f, 0.07f, 0.04f), bSel ? 3.f : 1.5f)) ]
				]
			];
		}
		return Row;
	};
	auto Steps = [Weak, &Toggle](const FText& A0, const FText& A1, const FText& A2, int32 Current, bool bHeight)
	{
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		const FText Names[] = { A0, A1, A2 };
		for (int32 i = 0; i < 3; ++i)
		{
			Row->AddSlot().AutoWidth().Padding(0, 0, 5, 0)
			[ Toggle(Names[i], i == Current, [i, bHeight](UPortalisCharacterSelectSubsystem* S) { (bHeight ? S->NewAppearance.Height : S->NewAppearance.Strength) = i; }) ];
		}
		return Row;
	};
	const FLinearColor SkinCol = Opt.Skins.Num() ? Opt.Skins[FMath::Clamp(A.Skin, 0, Opt.Skins.Num() - 1)].Value : FLinearColor(0.75f, 0.58f, 0.45f);
	const FLinearColor GlowCol = Opt.Glows.Num() ? Opt.Glows[FMath::Clamp(A.Glow, 0, Opt.Glows.Num() - 1)].Value : Gold;
	const FText SkinName = Opt.Skins.Num() ? Opt.Skins[FMath::Clamp(A.Skin, 0, Opt.Skins.Num() - 1)].Key : FText::GetEmpty();
	const FText GlowName = Opt.Glows.Num() ? Opt.Glows[FMath::Clamp(A.Glow, 0, Opt.Glows.Num() - 1)].Key : FText::GetEmpty();
	// Vorschau: Kreis in der Hautfarbe, Ring und Schein in der Leuchtfarbe (Stärke = Breite und Schein), Größe = Kreisgröße
	const float PreviewSize = 78.f * PortalisCharacters::HeightScale(A.Height) * PortalisCharacters::HeightScale(A.Height);
	const float GlowAlpha = A.bEffects ? 0.18f + 0.14f * A.Strength : 0.f;
	TSharedRef<SWidget> Preview = SNew(SBox).WidthOverride(120.f).HeightOverride(120.f)
		[
			SNew(SOverlay)
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[ SNew(SBox).WidthOverride(PreviewSize + 34.f).HeightOverride(PreviewSize + 34.f)[ SNew(SBorder).BorderImage(Box(GlowCol.CopyWithNewOpacity(GlowAlpha), (PreviewSize + 34.f) * 0.5f)) ] ]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[ SNew(SBox).WidthOverride(PreviewSize).HeightOverride(PreviewSize)[ SNew(SBorder).BorderImage(Box(Opt.bSkinMaterial ? SkinCol : FLinearColor(0.75f, 0.58f, 0.45f), PreviewSize * 0.5f, GlowCol, Opt.bSkinMaterial ? 2.f + 2.f * A.Strength : 2.f)) ] ]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[ Opt.bSkinMaterial ? SNullWidget::NullWidget : StaticCastSharedRef<SWidget>(SNew(SBox).WidthOverride(16.f).HeightOverride(16.f)[ SNew(SBorder).BorderImage(Box(GlowCol, 8.f, FLinearColor::White, 1.f)) ]) ]
		];
	TSharedRef<SVerticalBox> Appearance = SNew(SVerticalBox);
	Appearance->AddSlot().AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)[ Preview ]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(10, 0, 0, 0)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ Label(Opt.bSkinMaterial ? FText::Format(LOCTEXT("VorschauHaut", "Haut: {0}"), SkinName) : LOCTEXT("VorschauMensch", "Haut wie bei Menschen"), 12, TextCol) ]
			+ SVerticalBox::Slot().AutoHeight()[ Label(FText::Format(LOCTEXT("VorschauLeuchten", "{0}: {1}"), Opt.GlowLabel, GlowName), 12, GlowCol) ]
		]
	];
	if (Opt.bSkinMaterial)
	{
		Appearance->AddSlot().AutoHeight().Padding(0, 6, 0, 2)[ Label(LOCTEXT("Hautton", "Hautton"), 12, Dim, false) ];
		Appearance->AddSlot().AutoHeight()[ Swatches(Opt.Skins, A.Skin, false) ];
	}
	Appearance->AddSlot().AutoHeight().Padding(0, 8, 0, 2)[ Label(FText::Format(LOCTEXT("LeuchtFarbe", "Farbe: {0}"), Opt.GlowLabel), 12, Dim, false) ];
	Appearance->AddSlot().AutoHeight()[ Swatches(Opt.Glows, A.Glow, true) ];
	Appearance->AddSlot().AutoHeight().Padding(0, 8, 0, 2)[ Label(LOCTEXT("Staerke", "Leuchtstärke"), 12, Dim, false) ];
	Appearance->AddSlot().AutoHeight()[ Steps(LOCTEXT("Schwach", "Schwach"), LOCTEXT("Mittel", "Mittel"), LOCTEXT("Stark", "Stark"), A.Strength, false) ];
	Appearance->AddSlot().AutoHeight().Padding(0, 8, 0, 2)[ Label(LOCTEXT("Groesse", "Größe"), 12, Dim, false) ];
	Appearance->AddSlot().AutoHeight()[ Steps(LOCTEXT("Klein", "Klein"), LOCTEXT("MittelG", "Mittel"), LOCTEXT("Gross", "Groß"), A.Height, true) ];
	Appearance->AddSlot().AutoHeight().Padding(0, 8, 0, 0)
	[ Toggle(FText::Format(LOCTEXT("Effekte", "{0}: {1}"), Opt.EffectsLabel, A.bEffects ? LOCTEXT("An", "an") : LOCTEXT("Aus", "aus")), A.bEffects,
		[](UPortalisCharacterSelectSubsystem* S) { S->NewAppearance.bEffects = !S->NewAppearance.bEffects; }) ];

	// Merkmale des Volkes (VOELKER-AUSSEHEN.md) als vier Kärtchen
	TSharedRef<SHorizontalBox> Traits = SNew(SHorizontalBox);
	for (const TPair<FText, FText>& T : Opt.Traits)
	{
		Traits->AddSlot().FillWidth(1.f).Padding(0, 0, 8, 0)
		[
			SNew(SBorder).BorderImage(Box(FLinearColor(0.157f, 0.122f, 0.086f, 0.92f), 6.f, P ? P->Color * 0.7f : Gold, 1.f)).Padding(FMargin(10, 6))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Label(T.Key, 12, P ? P->Color : Gold) ]
				+ SVerticalBox::Slot().AutoHeight()[ Label(T.Value, 10, TextCol, false) ]
			]
		];
	}

	// 4. Name
	const bool bCanCreate = P && P->bPlayable && Cl && Cl->bPlayable;
	TSharedRef<SWidget> NameRow = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(190.f)
				[
					SNew(SEditableTextBox)
					.Font(SelFont(16, false))
					.Text(FText::FromString(NewFirst))
					.HintText(LOCTEXT("VornameHinweis", "Vorname"))
					.OnTextChanged_Lambda([Weak](const FText& T) { if (Weak.IsValid()) { Weak->NewFirst = T.ToString(); Weak->CreateError = FText::GetEmpty(); } })
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(6, 0, 0, 0)
			[
				SNew(SBox).WidthOverride(210.f)
				[
					SNew(SEditableTextBox)
					.Font(SelFont(16, false))
					.Text(FText::FromString(NewLast))
					.HintText(LOCTEXT("NachnameHinweis", "Nachname"))
					.OnTextChanged_Lambda([Weak](const FText& T) { if (Weak.IsValid()) { Weak->NewLast = T.ToString(); Weak->CreateError = FText::GetEmpty(); } })
					.OnTextCommitted_Lambda([Weak](const FText& T, ETextCommit::Type How) { if (Weak.IsValid() && How == ETextCommit::OnEnter) { Weak->NewLast = T.ToString(); Weak->DoCreate(); } })
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
		[ Toggle(LOCTEXT("Zufall", "Zufälliger Name"), false, [](UPortalisCharacterSelectSubsystem* S) { S->RandomizeName(); }) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
		[
			SNew(STextBlock).Font(SelFont(12, false)).AutoWrapText(true)
			.ColorAndOpacity(FLinearColor(1.f, 0.45f, 0.35f))
			.Text_Lambda([Weak]()
			{
				if (!Weak.IsValid()) { return FText::GetEmpty(); }
				if (!Weak->CreateError.IsEmpty()) { return Weak->CreateError; }
				return Weak->NewFirst.IsEmpty() && Weak->NewLast.IsEmpty() ? FText::GetEmpty()
					: PortalisCharacters::ValidateName(Weak->NewFirst.TrimStartAndEnd(), Weak->NewLast.TrimStartAndEnd());
			})
		];

	const bool bHasChars = PortalisCharacters::All().Num() > 0;
	return SNew(SBorder).BorderImage(Box(PanelCol, 10.f, Gold, 1.5f)).Padding(22.f)
		[
			SNew(SBox).WidthOverride(1240.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[ SNew(STextBlock).Font(TitleFont(30)).ColorAndOpacity(Gold).Text(LOCTEXT("TitelNeu", "Neuen Charakter erstellen")) ]
				+ SVerticalBox::Slot().AutoHeight()[ Heading(LOCTEXT("Schritt1", "1.  Volk und Element")) ]
				+ SVerticalBox::Slot().AutoHeight()[ PeopleRow ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
				[ Label(P ? (P->bPlayable ? P->Description : P->NotYet) : FText::GetEmpty(), 12, P ? P->Color : TextCol, false) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)[ Traits ]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0, 0, 20, 0)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[ Heading(LOCTEXT("Schritt2", "2.  Erste Skillung  (die anderen spielst du beim Lehrer frei – wechseln jederzeit)")) ]
						+ SVerticalBox::Slot().AutoHeight()[ ClassList ]
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 20, 0)
					[
						SNew(SBox).WidthOverride(300.f)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()[ Heading(LOCTEXT("SchrittAussehen", "3.  Aussehen")) ]
							+ SVerticalBox::Slot().AutoHeight()[ Appearance ]
						]
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[ Heading(LOCTEXT("Schritt3", "4.  Gestalt")) ]
						+ SVerticalBox::Slot().AutoHeight()[ Looks ]
						+ SVerticalBox::Slot().AutoHeight()[ Heading(LOCTEXT("Schritt4", "5.  Name")) ]
						+ SVerticalBox::Slot().AutoHeight()[ NameRow ]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 22, 0, 0)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SButton).IsEnabled(bHasChars).HAlign(HAlign_Center).ContentPadding(FMargin(20, 10))
						.OnClicked_Lambda([Weak]() { if (Weak.IsValid()) { Weak->Current = EPage::Select; Weak->Rebuild(); } return FReply::Handled(); })
						[ Label(LOCTEXT("Zurueck", "Zurück zur Auswahl"), 14, TextCol) ]
					]
					+ SHorizontalBox::Slot().FillWidth(1.f)
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(SButton).IsEnabled(bCanCreate).HAlign(HAlign_Center).ContentPadding(FMargin(40, 12))
						.ButtonColorAndOpacity(FLinearColor(1.5f, 1.1f, 0.35f))
						.OnClicked_Lambda([Weak]() { if (Weak.IsValid()) { Weak->DoCreate(); } return FReply::Handled(); })
						[ Label(LOCTEXT("Erstellen", "Charakter erstellen"), 17, FLinearColor::White) ]
					]
				]
			]
		];
}

#undef LOCTEXT_NAMESPACE
