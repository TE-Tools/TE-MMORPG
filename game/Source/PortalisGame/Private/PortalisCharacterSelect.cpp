#include "PortalisCharacterSelect.h"
#include "PortalisCharacters.h"
#include "PortalisLog.h"
#include "PortalisMMOCamera.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "ImageUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PortalisCharacterSelect"

bool UPortalisCharacterSelectSubsystem::bOpen = false;

namespace
{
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

	FAutoConsoleCommandWithWorld CmdSelect(TEXT("portalis.Charakterwahl"), TEXT("Charakterauswahl öffnen/schließen"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (UPortalisCharacterSelectSubsystem* S = World ? World->GetSubsystem<UPortalisCharacterSelectSubsystem>() : nullptr)
			{
				if (UPortalisCharacterSelectSubsystem::IsOpen()) { S->Hide(); } else { S->Show(); }
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs CmdPlay(TEXT("portalis.Spielen"), TEXT("Test: Charakter wählen und starten (mensch | ezhari)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UPortalisCharacterSelectSubsystem* S = World ? World->GetSubsystem<UPortalisCharacterSelectSubsystem>() : nullptr)
			{
				S->Play(FName(Args.Num() > 0 ? *Args[0] : TEXT("mensch")));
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
	Hide();
	Super::Deinitialize();
}

void UPortalisCharacterSelectSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* World = GetWorld();
	if (!World || !World->HasBegunPlay() || Widget.IsValid() || PortalisCharacters::ChosenThisSession())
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

void UPortalisCharacterSelectSubsystem::Show()
{
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (!Viewport || Widget.IsValid())
	{
		return;
	}
	Widget = Build();
	Viewport->AddViewportWidgetContent(Widget.ToSharedRef(), 200);
	bOpen = true;
	APortalisMMOCamera::bSuspended = true;
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		PC->SetShowMouseCursor(true);
	}
	UE_LOG(LogPortalis, Display, TEXT("[Charakterwahl] geöffnet (aktiv: %s)"), *PortalisCharacters::Active().Id.ToString());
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
	}
	if (bOpen)
	{
		bOpen = false;
		APortalisMMOCamera::bSuspended = false;
	}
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
	UE_LOG(LogPortalis, Display, TEXT("[Charakterwahl] %s → %s"), *Def->Name.ToString(), *Def->Map);
	Hide();
	// Immer neu laden: Figur, Fähigkeiten und Fortschritt gehören zum Charakter
	UGameplayStatics::OpenLevel(GetWorld(), FName(*Def->Map));
}

TSharedRef<SWidget> UPortalisCharacterSelectSubsystem::Build()
{
	TWeakObjectPtr<UPortalisCharacterSelectSubsystem> Weak(this);
	const FLinearColor Gold(0.95f, 0.8f, 0.45f);
	const FLinearColor Text(0.92f, 0.88f, 0.8f);
	TSharedRef<SHorizontalBox> Cards = SNew(SHorizontalBox);
	Images.Reset();
	Brushes.Reset();

	for (const FPortalisCharacterDef& C : PortalisCharacters::All())
	{
		// Bild des Startgebiets (falls vorhanden), sonst Farbfläche des Elements
		TSharedPtr<FSlateBrush> Brush;
		const FString File = FPaths::ProjectContentDir() / TEXT("Slate/Portal") / (C.Image + TEXT(".jpg"));
		if (UTexture2D* Tex = FPaths::FileExists(File) ? FImageUtils::ImportFileAsTexture2D(File) : nullptr)
		{
			Images.Add(Tex);
			Brush = MakeShared<FSlateBrush>();
			Brush->SetResourceObject(Tex);
			Brush->ImageSize = FVector2D(300, 300);
			Brushes.Add(Brush);
		}
		const FName Id = C.Id;
		const int32 Level = PortalisCharacters::LevelOf(C.Id);
		const bool bActive = PortalisCharacters::Active().Id == C.Id;
		TSharedRef<SWidget> Picture = Brush.IsValid()
			? StaticCastSharedRef<SWidget>(SNew(SImage).Image(Brush.Get()).ColorAndOpacity(C.bPlayable ? FLinearColor::White : FLinearColor(0.45f, 0.45f, 0.45f)))
			: StaticCastSharedRef<SWidget>(SNew(SBorder).BorderImage(Box(C.Color * 0.35f, 6.f)));

		Cards->AddSlot().AutoWidth().Padding(8.f, 0.f)
		[
			SNew(SBox).WidthOverride(270.f)
			[
				SNew(SBorder)
				.BorderImage(Box(FLinearColor(0.05f, 0.045f, 0.04f, 0.94f), 10.f, bActive ? Gold : C.Color * 0.7f, bActive ? 3.f : 1.5f))
				.Padding(10.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SBox).HeightOverride(220.f)
						[
							SNew(SOverlay)
							+ SOverlay::Slot()[ Picture ]
							+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(8.f)
							[
								SNew(SBorder).BorderImage(Box(C.Color * 0.85f, 4.f)).Padding(FMargin(8, 2))
								[ SNew(STextBlock).Font(SelFont(11)).ColorAndOpacity(FLinearColor::Black).Text(C.Element) ]
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(2, 10, 2, 0)
					[ SNew(STextBlock).Font(SelFont(22)).ColorAndOpacity(Gold).Text(C.Name) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(2, 2)
					[ SNew(STextBlock).Font(SelFont(12, false)).ColorAndOpacity(Text).Text(C.People) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(2, 2)
					[ SNew(STextBlock).AutoWrapText(true).Font(SelFont(13)).ColorAndOpacity(C.Color).Text(FText::Format(LOCTEXT("KlasseRolle", "{0}  ·  {1}"), C.ClassName, C.Role)) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(2, 2, 2, 10)
					[
						SNew(STextBlock).Font(SelFont(11, false)).ColorAndOpacity(Text).AutoWrapText(true)
						.Text(C.bPlayable ? FText::Format(LOCTEXT("StufeOrt", "Stufe {0}  ·  Start: {1}"), FText::AsNumber(Level), FText::FromString(C.Map)) : C.NotYet)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SButton)
						.IsEnabled(C.bPlayable)
						.HAlign(HAlign_Center)
						.ContentPadding(FMargin(10, 8))
						.OnClicked_Lambda([Weak, Id]() { if (Weak.IsValid()) { Weak->Play(Id); } return FReply::Handled(); })
						[ SNew(STextBlock).Font(SelFont(14)).Text(C.bPlayable ? LOCTEXT("Spielen", "Spielen") : LOCTEXT("Bald", "Bald verfügbar")) ]
					]
				]
			]
		];
	}

	return SNew(SBorder)
		.BorderImage(Box(FLinearColor(0.f, 0.f, 0.f, 0.72f), 0.f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 6)
			[ SNew(STextBlock).Font(SelFont(34)).ColorAndOpacity(Gold).Text(LOCTEXT("Titel", "Wähle deinen Charakter")) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 24)
			[ SNew(STextBlock).Font(SelFont(13, false)).ColorAndOpacity(Text).Text(LOCTEXT("Unter", "Jedes Volk beginnt in seiner Heimat. Fortschritt und Aktionsleiste gehören zum Charakter.")) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[ Cards ]
		];
}

#undef LOCTEXT_NAMESPACE
