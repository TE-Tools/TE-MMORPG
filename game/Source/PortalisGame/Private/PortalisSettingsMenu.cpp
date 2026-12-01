#include "PortalisSettingsMenu.h"
#include "PortalisQuestUi.h"
#include "PortalisLog.h"
#include "PortalisCombat.h"
#include "PortalisCharacterSelect.h"
#include "PortalisHUD.h"
#include "PortalisInventory.h"
#include "PortalisWindows.h"

#include "AudioDevice.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/ConfigCacheIni.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PortalisMenu"

namespace
{
	const TCHAR* Section = TEXT("Portalis");

	FAutoConsoleCommandWithWorldAndArgs CmdMenu(
		TEXT("portalis.Menue"), TEXT("Einstellungsmenü öffnen (1) oder schließen (0)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UPortalisSettingsMenuSubsystem* S = World ? World->GetSubsystem<UPortalisSettingsMenuSubsystem>() : nullptr)
			{
				S->SetOpen(Args.Num() == 0 ? !S->IsOpen() : Args[0] != TEXT("0"));
			}
		}));

	const FIntPoint Resolutions[] = {{1280, 720}, {1600, 900}, {1920, 1080}, {2560, 1440}, {3840, 2160}};
	const int32 FrameLimits[] = {30, 60, 120, 0};

	UGameUserSettings* Settings() { return GEngine ? GEngine->GetGameUserSettings() : nullptr; }

	FText QualityName(int32 L)
	{
		switch (L)
		{
		case 0: return LOCTEXT("Niedrig", "Niedrig");
		case 1: return LOCTEXT("Mittel", "Mittel");
		case 2: return LOCTEXT("Hoch", "Hoch");
		case 3: return LOCTEXT("Episch", "Episch");
		default: return LOCTEXT("Kino", "Kino");
		}
	}

	FText WindowName(EWindowMode::Type M)
	{
		switch (M)
		{
		case EWindowMode::Fullscreen: return LOCTEXT("Vollbild", "Vollbild");
		case EWindowMode::WindowedFullscreen: return LOCTEXT("Randlos", "Randloses Vollbild");
		default: return LOCTEXT("Fenster", "Fenster");
		}
	}
}

float FPortalisUserPrefs::MouseSensitivity()
{
	float V = 1.f;
	GConfig->GetFloat(Section, TEXT("Mausempfindlichkeit"), V, GGameUserSettingsIni);
	return FMath::Clamp(V, 0.2f, 3.f);
}

void FPortalisUserPrefs::SetMouseSensitivity(float V)
{
	GConfig->SetFloat(Section, TEXT("Mausempfindlichkeit"), FMath::Clamp(V, 0.2f, 3.f), GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

float FPortalisUserPrefs::MasterVolume()
{
	float V = 0.8f;
	GConfig->GetFloat(Section, TEXT("Lautstaerke"), V, GGameUserSettingsIni);
	return FMath::Clamp(V, 0.f, 1.f);
}

void FPortalisUserPrefs::SetMasterVolume(float V)
{
	GConfig->SetFloat(Section, TEXT("Lautstaerke"), FMath::Clamp(V, 0.f, 1.f), GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

static FAutoConsoleCommand CmdNameplates(TEXT("portalis.Namensschilder"), TEXT("Namensschilder: 0 alle, 1 nur im Kampf, 2 nur Ziel"),
	FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args) { if (Args.Num() > 0) { FPortalisUserPrefs::SetNameplates(FCString::Atoi(*Args[0])); } }));

int32 FPortalisUserPrefs::Nameplates()
{
	int32 V = 0;
	GConfig->GetInt(Section, TEXT("Namensschilder"), V, GGameUserSettingsIni);
	return FMath::Clamp(V, 0, 2);
}

void FPortalisUserPrefs::SetNameplates(int32 Mode)
{
	GConfig->SetInt(Section, TEXT("Namensschilder"), FMath::Clamp(Mode, 0, 2), GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

bool FPortalisUserPrefs::FriendlyNames()
{
	bool b = true;
	GConfig->GetBool(Section, TEXT("FreundlicheNamen"), b, GGameUserSettingsIni);
	return b;
}

void FPortalisUserPrefs::SetFriendlyNames(bool b)
{
	GConfig->SetBool(Section, TEXT("FreundlicheNamen"), b, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

void FPortalisUserPrefs::ApplyAudio(UWorld* World)
{
	if (FAudioDeviceHandle Device = World ? World->GetAudioDevice() : FAudioDeviceHandle())
	{
		Device->SetTransientPrimaryVolume(MasterVolume());
	}
}

// ---------------------------------------------------------------------------------------------

/** Eine Zeile: Beschriftung links, Bedienelement rechts. */
static TSharedRef<SWidget> Row(const FText& Label, TSharedRef<SWidget> Control)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(0.42f).VAlign(VAlign_Center).Padding(0, 6)
		[
			SNew(STextBlock).Text(Label).ColorAndOpacity(FLinearColor(0.92f, 0.86f, 0.72f))
		]
		+ SHorizontalBox::Slot().FillWidth(0.58f).VAlign(VAlign_Center).Padding(0, 6)
		[
			Control
		];
}

/** Knopf, der durch Werte schaltet und den aktuellen Wert anzeigt. */
static TSharedRef<SWidget> CycleButton(TFunction<FText()> Current, TFunction<void()> OnClick)
{
	return SNew(SButton)
		.HAlign(HAlign_Center)
		.OnClicked_Lambda([OnClick]() { OnClick(); return FReply::Handled(); })
		[
			SNew(STextBlock).Text_Lambda([Current]() { return Current(); })
		];
}

static TSharedRef<SWidget> BuildMenu(UPortalisSettingsMenuSubsystem* Owner)
{
	TWeakObjectPtr<UPortalisSettingsMenuSubsystem> Weak(Owner);

	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 14)
		[
			SNew(STextBlock).Text(LOCTEXT("Titel", "Einstellungen"))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 22))
			.ColorAndOpacity(FLinearColor(1.f, 0.82f, 0.45f))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			Row(LOCTEXT("Grafik", "Grafikstufe"), CycleButton(
				[]() { UGameUserSettings* S = Settings(); return S ? QualityName(S->GetOverallScalabilityLevel()) : FText::GetEmpty(); },
				[]() {
					if (UGameUserSettings* S = Settings())
					{
						const int32 Cur = S->GetOverallScalabilityLevel();
						S->SetOverallScalabilityLevel(Cur < 0 ? 2 : (Cur + 1) % 4);
						S->ApplySettings(false);
					}
				}))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			Row(LOCTEXT("Aufloesung", "Auflösung"), CycleButton(
				[]() { UGameUserSettings* S = Settings(); const FIntPoint R = S ? S->GetScreenResolution() : FIntPoint(); return FText::FromString(FString::Printf(TEXT("%d × %d"), R.X, R.Y)); },
				[]() {
					if (UGameUserSettings* S = Settings())
					{
						const FIntPoint Cur = S->GetScreenResolution();
						int32 Next = 0;
						for (int32 i = 0; i < UE_ARRAY_COUNT(Resolutions); ++i) { if (Resolutions[i] == Cur) { Next = (i + 1) % UE_ARRAY_COUNT(Resolutions); } }
						S->SetScreenResolution(Resolutions[Next]);
						S->ApplyResolutionSettings(false);
					}
				}))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			Row(LOCTEXT("Modus", "Anzeige"), CycleButton(
				[]() { UGameUserSettings* S = Settings(); return S ? WindowName(S->GetFullscreenMode()) : FText::GetEmpty(); },
				[]() {
					if (UGameUserSettings* S = Settings())
					{
						const EWindowMode::Type Next = S->GetFullscreenMode() == EWindowMode::Windowed ? EWindowMode::WindowedFullscreen
							: S->GetFullscreenMode() == EWindowMode::WindowedFullscreen ? EWindowMode::Fullscreen : EWindowMode::Windowed;
						S->SetFullscreenMode(Next);
						S->ApplyResolutionSettings(false);
					}
				}))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			Row(LOCTEXT("Bildrate", "Bildrate begrenzen"), CycleButton(
				[]() { UGameUserSettings* S = Settings(); const float L = S ? S->GetFrameRateLimit() : 0.f; return L > 0.f ? FText::FromString(FString::Printf(TEXT("%.0f Bilder/s"), L)) : LOCTEXT("Unbegrenzt", "Unbegrenzt"); },
				[]() {
					if (UGameUserSettings* S = Settings())
					{
						const int32 Cur = FMath::RoundToInt(S->GetFrameRateLimit());
						int32 Next = 0;
						for (int32 i = 0; i < UE_ARRAY_COUNT(FrameLimits); ++i) { if (FrameLimits[i] == Cur) { Next = (i + 1) % UE_ARRAY_COUNT(FrameLimits); } }
						S->SetFrameRateLimit((float)FrameLimits[Next]);
						S->ApplyNonResolutionSettings();
					}
				}))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			Row(LOCTEXT("Maus", "Mausempfindlichkeit"),
				SNew(SSlider)
				.MinValue(0.2f).MaxValue(3.f)
				.Value_Lambda([]() { return FPortalisUserPrefs::MouseSensitivity(); })
				.OnValueChanged_Lambda([](float V) { FPortalisUserPrefs::SetMouseSensitivity(V); }))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			Row(LOCTEXT("Ton", "Lautstärke"),
				SNew(SSlider)
				.MinValue(0.f).MaxValue(1.f)
				.Value_Lambda([]() { return FPortalisUserPrefs::MasterVolume(); })
				.OnValueChanged_Lambda([Weak](float V) { FPortalisUserPrefs::SetMasterVolume(V); if (Weak.IsValid()) { FPortalisUserPrefs::ApplyAudio(Weak->GetWorld()); } }))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			Row(LOCTEXT("Schilder", "Namensschilder (Gegner)"), CycleButton(
				[]() {
					switch (FPortalisUserPrefs::Nameplates())
					{
					case 1: return LOCTEXT("SchildKampf", "Nur im Kampf");
					case 2: return LOCTEXT("SchildZiel", "Nur das Ziel");
					default: return LOCTEXT("SchildAlle", "Alle (bis 40 m)");
					}
				},
				[]() { FPortalisUserPrefs::SetNameplates((FPortalisUserPrefs::Nameplates() + 1) % 3); }))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			Row(LOCTEXT("Freunde", "Namen freundlicher Figuren"), CycleButton(
				[]() { return FPortalisUserPrefs::FriendlyNames() ? LOCTEXT("An", "An") : LOCTEXT("Aus", "Aus"); },
				[]() { FPortalisUserPrefs::SetFriendlyNames(!FPortalisUserPrefs::FriendlyNames()); }))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 18, 0, 0)
		[
			SNew(SButton).HAlign(HAlign_Center)
			.OnClicked_Lambda([Weak]() {
				if (Weak.IsValid())
				{
					Weak->SetOpen(false);
					GEngine->Exec(Weak->GetWorld(), TEXT("portalis.Oberflaeche 1"));
				}
				return FReply::Handled(); })
			[ SNew(STextBlock).Text(LOCTEXT("Oberflaeche", "Oberfläche anpassen (Fenster verschieben, Größe, Leisten)")) ]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 8, 0, 0)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0, 0, 6, 0)
			[
				SNew(SButton).HAlign(HAlign_Center)
				.OnClicked_Lambda([Weak]() { if (Weak.IsValid()) { Weak->SetOpen(false); } return FReply::Handled(); })
				[ SNew(STextBlock).Text(LOCTEXT("Weiter", "Zurück zum Spiel")) ]
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(6, 0, 6, 0)
			[
				SNew(SButton).HAlign(HAlign_Center)
				.OnClicked_Lambda([Weak]() {
					if (Weak.IsValid()) { Weak->SetOpen(false); UPortalisWindowsSubsystem::ToggleClickCast(Weak->GetWorld()); }
					return FReply::Handled(); })
				[ SNew(STextBlock).Text(LOCTEXT("Klickzauber", "Klickzauber")) ]
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(6, 0, 6, 0)
			[
				SNew(SButton).HAlign(HAlign_Center)
				.OnClicked_Lambda([Weak]() {
					// Ausloggen: Ort speichern, zurück zur Charakterauswahl (Thomas, 01.12.)
					if (Weak.IsValid())
					{
						Weak->SetOpen(false);
						if (UPortalisCharacterSelectSubsystem* Sel = Weak->GetWorld()->GetSubsystem<UPortalisCharacterSelectSubsystem>()) { Sel->Logout(); }
					}
					return FReply::Handled(); })
				[ SNew(STextBlock).Text(LOCTEXT("Ausloggen", "Ausloggen")) ]
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(6, 0, 0, 0)
			[
				SNew(SButton).HAlign(HAlign_Center)
				.OnClicked_Lambda([Weak]() {
					if (Weak.IsValid()) { UKismetSystemLibrary::QuitGame(Weak->GetWorld(), nullptr, EQuitPreference::Quit, false); }
					return FReply::Handled(); })
				[ SNew(STextBlock).Text(LOCTEXT("Beenden", "Spiel beenden")) ]
			]
		];

	return SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(560.f)
			[
				SNew(SBorder)
				.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
				.BorderBackgroundColor(FLinearColor(0.227f, 0.173f, 0.118f, 0.92f))   // UI-STIL.md: warm statt schwarz
				.Padding(28.f)
				[ Box ]
			]
		];
}

// ---------------------------------------------------------------------------------------------

bool UPortalisSettingsMenuSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

TStatId UPortalisSettingsMenuSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UPortalisSettingsMenuSubsystem, STATGROUP_Tickables);
}

void UPortalisSettingsMenuSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	FPortalisUserPrefs::ApplyAudio(&InWorld);
}

void UPortalisSettingsMenuSubsystem::Deinitialize()
{
	SetOpen(false);
	Super::Deinitialize();
}

void UPortalisSettingsMenuSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (PC && PC->IsLocalController() && PC->WasInputKeyJustPressed(EKeys::Escape))
	{
		// Wie WoW: Esc beendet erst die Bearbeitung, wählt dann das Ziel ab, öffnet erst danach das Menü
		UPortalisHUDSubsystem* Hud = World->GetSubsystem<UPortalisHUDSubsystem>();
		UPortalisCombatSubsystem* Combat = World->GetSubsystem<UPortalisCombatSubsystem>();
		if (!IsOpen() && UPortalisHUDSubsystem::IsMapOpen())
		{
			UPortalisHUDSubsystem::SetMapOpen(false);
		}
		else if (!IsOpen() && UPortalisInventorySubsystem::IsOpen())
		{
			UPortalisInventorySubsystem::SetOpen(false);
		}
		else if (!IsOpen() && UPortalisQuestUiSubsystem::CloseAny()) {}   // Questgespräch / Questbuch (P2-19, PC 2)
		else if (!IsOpen() && UPortalisWindowsSubsystem::CloseAny())
		{
			// Abenteuerführer oder Charakterfenster geschlossen
		}
		else if (!IsOpen() && UPortalisHUDSubsystem::IsEditing() && Hud)
		{
			Hud->SetEditing(false);
		}
		else if (!IsOpen() && Combat && Combat->GetTarget())
		{
			Combat->SetTarget(nullptr);
		}
		else
		{
			SetOpen(!IsOpen());
		}
	}
}

void UPortalisSettingsMenuSubsystem::SetOpen(bool bOpen)
{
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (!Viewport || bOpen == IsOpen())
	{
		return;
	}
	if (bOpen)
	{
		Widget = BuildMenu(this);
		Viewport->AddViewportWidgetContent(Widget.ToSharedRef(), 100);
	}
	else
	{
		Viewport->RemoveViewportWidgetContent(Widget.ToSharedRef());
		Widget.Reset();
		if (UGameUserSettings* S = Settings())
		{
			S->SaveSettings();   // Grafik, Auflösung, Modus, Bildrate dauerhaft speichern
		}
	}
	UE_LOG(LogPortalis, Display, TEXT("Einstellungsmenü %s"), bOpen ? TEXT("geöffnet") : TEXT("geschlossen"));
}

#undef LOCTEXT_NAMESPACE
