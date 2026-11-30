#include "PortalisLoadingScreen.h"
#include "PortalisLog.h"

#include "Brushes/SlateDynamicImageBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "MoviePlayer.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Styling/CoreStyle.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PortalisLoadingScreen"

namespace
{
	TAutoConsoleVariable<int32> CVarLoadingScreen(
		TEXT("portalis.Ladebildschirm"), 1,
		TEXT("1 = Ladebildschirm beim Kartenwechsel zeigen (E39), 0 = aus"));

	// Maße des Rahmens ladebalken_rahmen.png (1200 × 64) und seiner transparenten Innenfläche
	constexpr float FrameW = 1200.f, FrameH = 64.f;
	constexpr float InnerX0 = 22.f, InnerY0 = 16.f, InnerX1 = 1178.f, InnerY1 = 48.f;

	const FLinearColor Gold(0.91f, 0.75f, 0.38f);
	const FLinearColor GoldHell(1.f, 0.93f, 0.67f);
	const FLinearColor Dunkel(0.035f, 0.025f, 0.018f, 0.86f);

	FSlateFontInfo Font(int32 Size, const TCHAR* Style = TEXT("Regular"))
	{
		return FCoreStyle::GetDefaultFontStyle(Style, Size);
	}

	TSharedPtr<FSlateBrush> LoadBrush(const FString& Path, const FVector2D& Size)
	{
		if (!FPaths::FileExists(Path))
		{
			UE_LOG(LogPortalis, Display, TEXT("[Ladebildschirm] Bild fehlt: %s"), *Path);
			return nullptr;
		}
		// Dynamischer Pinsel: Slate lädt die Datei beim ersten Zeichnen (siehe P2-8)
		return MakeShared<FSlateDynamicImageBrush>(FName(*Path), Size);
	}

	/** Paketname der Karte, wie GetAsyncLoadPercentage ihn erwartet ("/Game/Portalis/Maps/Falkenrast"). */
	FString MapPackageName(const FString& MapName)
	{
		FString Name = MapName;
		int32 Q = INDEX_NONE;
		if (Name.FindChar(TEXT('?'), Q)) { Name.LeftInline(Q); }   // URL-Optionen abschneiden
		if (Name.EndsWith(TEXT(".umap"))) { Name.LeftChopInline(5); }
		int32 Dot = INDEX_NONE;
		if (Name.FindLastChar(TEXT('.'), Dot) && Name.StartsWith(TEXT("/"))) { Name.LeftInline(Dot); }   // "/Game/X.X" → "/Game/X"
		if (!Name.StartsWith(TEXT("/")))
		{
			Name = TEXT("/Game/Portalis/Maps/") + Name;   // "open Falkenrast"
		}
		return Name;
	}

	/** Gebiets-ID aus dem Kartennamen: "Falkenrast" → "falkenrast", "Rundgang_Falkenrast" → "falkenrast". */
	FString ZoneOf(const FString& Package)
	{
		FString Short = FPackageName::GetShortName(Package).ToLower();
		int32 Underscore = INDEX_NONE;
		if (Short.FindLastChar(TEXT('_'), Underscore)) { Short.RightChopInline(Underscore + 1); }
		return Short;
	}

	/** Zustand, den der Lade-Thread liest. */
	struct FLoadState
	{
		FString Package;
		float Shown = 0.f;          // geglätteter Fortschritt 0…1 (geht nie zurück)
		bool bHadRealValue = false; // mindestens einmal echte Werte gelesen
		int32 MaxPending = 0;       // höchste Zahl offener Pakete während des Ladens
		double Start = 0.0;
	};

	class SPortalisLoadingScreen : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SPortalisLoadingScreen) {}
			SLATE_ARGUMENT(TSharedPtr<FSlateBrush>, Image)
			SLATE_ARGUMENT(TSharedPtr<FSlateBrush>, Logo)
			SLATE_ARGUMENT(TSharedPtr<FSlateBrush>, Frame)
			SLATE_ARGUMENT(FText, Tip)
			SLATE_ARGUMENT(bool, bZitat)
			SLATE_ARGUMENT(FText, Title)
			SLATE_ARGUMENT(FString, Package)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args)
		{
			// Pinsel festhalten, solange der Bildschirm lebt (Lade-Thread)
			Image = Args._Image;
			Logo = Args._Logo;
			Frame = Args._Frame;
			State = MakeShared<FLoadState>();
			State->Package = Args._Package;
			State->Start = FPlatformTime::Seconds();
			Panel = MakeShared<FSlateRoundedBoxBrush>(Dunkel, 8.f, Gold * FLinearColor(1, 1, 1, 0.9f), 1.5f);
			Fill = MakeShared<FSlateRoundedBoxBrush>(Gold, 4.f);
			Gloss = MakeShared<FSlateRoundedBoxBrush>(FLinearColor(1.f, 1.f, 1.f, 0.25f), 4.f);
			Track = MakeShared<FSlateRoundedBoxBrush>(FLinearColor(0.02f, 0.015f, 0.01f, 0.92f), 4.f);
			Shade = MakeShared<FSlateColorBrush>(FLinearColor::White);
			const float InnerW = InnerX1 - InnerX0, InnerH = InnerY1 - InnerY0;
			TSharedRef<FLoadState> S = State.ToSharedRef();

			ChildSlot
			[
				SNew(SOverlay)
				// Schwarzer Grund (falls das Bild fehlt oder noch lädt)
				+ SOverlay::Slot()[ SNew(SImage).Image(Shade.Get()).ColorAndOpacity(FLinearColor(0.03f, 0.02f, 0.015f)) ]
				// Bild aus der Welt, füllt den Bildschirm
				+ SOverlay::Slot()
				[
					SNew(SScaleBox).Stretch(EStretch::ScaleToFill)
					[ SNew(SImage).Image(Image.IsValid() ? Image.Get() : nullptr).Visibility(Image.IsValid() ? EVisibility::HitTestInvisible : EVisibility::Collapsed) ]
				]
				// Abdunklung unten, damit Text und Balken lesbar sind
				+ SOverlay::Slot().VAlign(VAlign_Bottom)
				[
					SNew(SBox).HeightOverride(300.f)
					[ SNew(SImage).Image(Shade.Get()).ColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.55f)) ]
				]
				// Logo oben
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 40.f, 0.f, 0.f)
				[
					SNew(SBox).WidthOverride(720.f).HeightOverride(180.f).Visibility(Logo.IsValid() ? EVisibility::HitTestInvisible : EVisibility::Collapsed)
					[ SNew(SImage).Image(Logo.IsValid() ? Logo.Get() : nullptr) ]
				]
				// Unten: Tipp, Kartenname, Balken
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(40.f, 0.f, 40.f, 56.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 22.f)
					[
						SNew(SBox).MaxDesiredWidth(1100.f)
						[
							SNew(SBorder).BorderImage(Panel.Get()).Padding(FMargin(26.f, 14.f))
							[
								SNew(SVerticalBox)
								+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
								[
									SNew(STextBlock).Font(Font(13, TEXT("Bold"))).ColorAndOpacity(Gold)
									.Text(Args._bZitat ? LOCTEXT("Zitat", "AUS DER WELT") : LOCTEXT("Tipp", "TIPP"))
								]
								+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 6.f, 0.f, 0.f)
								[
									SNew(STextBlock).Font(Font(20, Args._bZitat ? TEXT("Italic") : TEXT("Regular")))
									.ColorAndOpacity(FLinearColor(0.96f, 0.92f, 0.82f))
									.AutoWrapText(true).Justification(ETextJustify::Center)
									.Text(Args._Tip)
								]
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 8.f)
					[
						SNew(STextBlock).Font(Font(15, TEXT("Bold"))).ColorAndOpacity(GoldHell)
						.Text_Lambda([S, Title = Args._Title]() { return FText::Format(LOCTEXT("Lade", "{0} wird geladen … {1} %"), Title, FText::AsNumber(FMath::RoundToInt(S->Shown * 100.f))); })
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(SBox).WidthOverride(FrameW).HeightOverride(FrameH)
						[
							SNew(SOverlay)
							// dunkle Spur und goldene Füllung in der Innenfläche
							+ SOverlay::Slot().Padding(InnerX0, InnerY0, FrameW - InnerX1, FrameH - InnerY1)
							[ SNew(SImage).Image(Track.Get()) ]
							+ SOverlay::Slot().HAlign(HAlign_Left).Padding(InnerX0, InnerY0, 0.f, FrameH - InnerY1)
							[
								SNew(SBox).HeightOverride(InnerH)
								.WidthOverride_Lambda([this, InnerW]() { return FOptionalSize(FMath::Max(0.f, InnerW * Progress())); })
								[
									SNew(SOverlay)
									+ SOverlay::Slot()[ SNew(SImage).Image(Fill.Get()) ]
									+ SOverlay::Slot().VAlign(VAlign_Top)[ SNew(SBox).HeightOverride(InnerH * 0.45f)[ SNew(SImage).Image(Gloss.Get()) ] ]
								]
							]
							// Rahmen darüber (Innenfläche ist durchsichtig)
							+ SOverlay::Slot()
							[ SNew(SImage).Image(Frame.IsValid() ? Frame.Get() : nullptr).Visibility(Frame.IsValid() ? EVisibility::HitTestInvisible : EVisibility::Collapsed) ]
						]
					]
				]
			];
		}

	private:
		/**
		 * Fortschritt, nie rückwärts:
		 *  1. GetAsyncLoadPercentage des Kartenpakets, wenn die Engine die Karte asynchron lädt;
		 *  2. sonst (normales LoadMap lädt synchron) der Anteil erledigter Pakete: 1 − offen / höchstens offen;
		 *  3. ganz am Anfang, solange noch nichts in der Warteschlange stand, eine Zeitschätzung bis 10 %.
		 */
		float Progress() const
		{
			FLoadState& S = *State;
			const float Real = GetAsyncLoadPercentage(FName(*S.Package));
			const int32 Pending = GetNumAsyncPackages();
			S.MaxPending = FMath::Max(S.MaxPending, Pending);
			float Target;
			if (Real >= 0.f)
			{
				S.bHadRealValue = true;
				Target = Real / 100.f;
			}
			else if (S.MaxPending > 0)
			{
				S.bHadRealValue = true;
				Target = 0.1f + 0.89f * (1.f - float(Pending) / float(S.MaxPending));
			}
			else
			{
				const double T = FPlatformTime::Seconds() - S.Start;
				Target = 0.1f * (1.f - FMath::Exp(-float(T) / 3.f));
			}
			S.Shown = FMath::Clamp(FMath::Max(S.Shown, FMath::Lerp(S.Shown, Target, 0.25f)), 0.f, 1.f);
			return S.Shown;
		}

		TSharedPtr<FSlateBrush> Image, Logo, Frame, Panel, Fill, Gloss, Track, Shade;
		TSharedPtr<FLoadState> State;
	};
}

void UPortalisLoadingScreenSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (IsRunningDedicatedServer() || !FApp::CanEverRender())
	{
		return;
	}
	Rng.Initialize(FPlatformTime::Cycles());
	LoadTips();
	LoadImages();
	PreLoadHandle = FCoreUObjectDelegates::PreLoadMap.AddUObject(this, &UPortalisLoadingScreenSubsystem::OnPreLoadMap);
	PostLoadHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UPortalisLoadingScreenSubsystem::OnPostLoadMap);
	UE_LOG(LogPortalis, Display, TEXT("[Ladebildschirm] bereit: %d Tipps/Zitate, %d Bilder"), Tips.Num(), Images.Num());
}

void UPortalisLoadingScreenSubsystem::Deinitialize()
{
	FCoreUObjectDelegates::PreLoadMap.Remove(PreLoadHandle);
	FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(PostLoadHandle);
	Super::Deinitialize();
}

void UPortalisLoadingScreenSubsystem::LoadTips()
{
	const FString Dir = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../content-data/loading-tips"));
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(Dir / TEXT("*.json")), true, false);
	for (const FString& F : Files)
	{
		FString Json;
		TSharedPtr<FJsonObject> Obj;
		if (!FFileHelper::LoadFileToString(Json, *(Dir / F)) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Obj) || !Obj.IsValid())
		{
			UE_LOG(LogPortalis, Warning, TEXT("[Ladebildschirm] %s nicht lesbar"), *F);
			continue;
		}
		FTip T;
		T.Id = Obj->GetStringField(TEXT("id"));
		T.Text = Obj->GetStringField(TEXT("text"));
		T.bZitat = Obj->GetStringField(TEXT("kind")) == TEXT("zitat");
		Obj->TryGetNumberField(TEXT("minLevel"), T.MinLevel);
		Obj->TryGetStringField(TEXT("zone"), T.Zone);
		Tips.Add(MoveTemp(T));
	}
}

void UPortalisLoadingScreenSubsystem::LoadImages()
{
	const FString Slate = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Slate"));
	TArray<FString> Files;
	for (const TCHAR* Ext : {TEXT("*.jpg"), TEXT("*.png")})
	{
		IFileManager::Get().FindFiles(Files, *(Slate / TEXT("Ladebild") / Ext), true, false);
	}
	Files.Sort();
	for (const FString& F : Files)
	{
		if (TSharedPtr<FSlateBrush> B = LoadBrush(Slate / TEXT("Ladebild") / F, FVector2D(1920.f, 1080.f)))
		{
			Images.Add(B);
		}
	}
	Logo = LoadBrush(Slate / TEXT("Logo/portalis_logo.png"), FVector2D(1600.f, 400.f));
	BarFrame = LoadBrush(Slate / TEXT("Logo/ladebalken_rahmen.png"), FVector2D(FrameW, FrameH));
}

const UPortalisLoadingScreenSubsystem::FTip* UPortalisLoadingScreenSubsystem::PickTip(const TArray<FTip>& All, int32 PlayerLevel, const FString& Zone, FRandomStream& R)
{
	TArray<const FTip*> ForZone, ForLevel, Any;
	for (const FTip& T : All)
	{
		Any.Add(&T);
		if (!T.Zone.IsEmpty() && T.Zone == Zone) { ForZone.Add(&T); }
		if (T.Zone.IsEmpty() && T.MinLevel <= PlayerLevel) { ForLevel.Add(&T); }
	}
	// Ein Drittel der Ladebildschirme zeigt ein Zitat des Zielgebiets, sonst einen Tipp/Zitat ohne Gebiet passend zur Stufe
	if (ForZone.Num() && (ForLevel.IsEmpty() || R.FRand() < 0.34f)) { return ForZone[R.RandHelper(ForZone.Num())]; }
	if (ForLevel.Num()) { return ForLevel[R.RandHelper(ForLevel.Num())]; }
	return Any.Num() ? Any[R.RandHelper(Any.Num())] : nullptr;
}

void UPortalisLoadingScreenSubsystem::OnPreLoadMap(const FString& MapName)
{
	if (CVarLoadingScreen.GetValueOnGameThread() == 0 || !IsMoviePlayerEnabled() || GetMoviePlayer()->IsMovieCurrentlyPlaying())
	{
		return;
	}
	int32 Level = 1;
	GConfig->GetInt(TEXT("Portalis.Spieler"), TEXT("Stufe"), Level, GGameUserSettingsIni);
	const FString Package = MapPackageName(MapName);
	const FString Zone = ZoneOf(Package);
	const FTip* Tip = PickTip(Tips, Level, Zone, Rng);
	FString Title = FPackageName::GetShortName(Package).Replace(TEXT("_"), TEXT(" "));

	FLoadingScreenAttributes A;
	A.bAutoCompleteWhenLoadingCompletes = true;
	A.bWaitForManualStop = false;
	A.MinimumLoadingScreenDisplayTime = 2.5f;   // Tipp lesbar, auch wenn die Karte schnell lädt
	A.WidgetLoadingScreen = SNew(SPortalisLoadingScreen)
		.Image(Images.Num() ? Images[Rng.RandHelper(Images.Num())] : nullptr)
		.Logo(Logo)
		.Frame(BarFrame)
		.Tip(Tip ? FText::FromString(Tip->Text) : FText::GetEmpty())
		.bZitat(Tip && Tip->bZitat)
		.Title(FText::FromString(Title))
		.Package(Package);
	// Nur einrichten: Starten (PlayMovie) und Beenden (WaitForMovieToFinish) übernimmt der MoviePlayer
	// selbst beim Laden der Karte. Beides zusätzlich von Hand aufzurufen blockiert das Spiel nach dem Laden.
	GetMoviePlayer()->SetupLoadingScreen(A);
	UE_LOG(LogPortalis, Display, TEXT("[Ladebildschirm] %s (Gebiet %s, Stufe %d, Tipp %s) eingerichtet"),
		*Package, *Zone, Level, Tip ? *Tip->Id : TEXT("-"));
}

void UPortalisLoadingScreenSubsystem::OnPostLoadMap(UWorld* World)
{
	UE_LOG(LogPortalis, Display, TEXT("[Ladebildschirm] Karte geladen, Ladebildschirm läuft noch: %s"),
		IsMoviePlayerEnabled() && GetMoviePlayer()->IsMovieCurrentlyPlaying() ? TEXT("ja") : TEXT("nein"));
}

#undef LOCTEXT_NAMESPACE
