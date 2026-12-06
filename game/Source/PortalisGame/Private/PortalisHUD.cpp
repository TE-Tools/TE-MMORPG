#include "PortalisHUD.h"
#include "PortalisWater.h"
#include "PortalisCharacters.h"
#include "PortalisCombat.h"
#include "PortalisInventory.h"
#include "PortalisWindows.h"
#include "PortalisLog.h"
#include "PortalisQuestUi.h"
#include "PortalisSettingsMenu.h"
#include "PortalisUnit.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Input/DragAndDrop.h"
#include "Misc/ConfigCacheIni.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "ImageUtils.h"
#include "UObject/StrongObjectPtr.h"
#include "Dom/JsonObject.h"
#include "GameFramework/Pawn.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Engine/Texture2D.h"
#include "Misc/Paths.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PortalisHUD"

bool UPortalisHUDSubsystem::bEditing = false;
bool UPortalisHUDSubsystem::bMapOpen = false;

namespace
{
	const TCHAR* LayoutSection = TEXT("Portalis.Oberflaeche");
	const FName IdActionBar(TEXT("Aktionsleiste"));
	const FName IdPlayer(TEXT("Spieler"));
	const FName IdTarget(TEXT("Ziel"));
	const FName IdXp(TEXT("Erfahrung"));
	const FName IdGroup(TEXT("Gruppe"));
	const FName IdMinimap(TEXT("Minikarte"));

	TArray<TWeakObjectPtr<UPortalisUnitComponent>> GGroup;
	int32 GGroupVersion = 0;
	bool GBuiltSolo = false;   // Gruppenfenster zeigt den Heiler allein (für Klickzauber ohne Gruppe)

	bool SoloHealerFrame(const UPortalisCombatSubsystem* C)
	{
		return GGroup.Num() == 0 && C && C->GetPlayerUnit() && PortalisCharacters::Active().ClassId == FName(TEXT("heiler"));
	}
	TWeakObjectPtr<UPortalisUnitComponent> GMouseOver;

	FAutoConsoleCommandWithWorldAndArgs CmdTestGroup(TEXT("portalis.TestGruppe"), TEXT("Test: Gruppenfenster mit Spieler und bis zu 4 freundlichen Figuren in der Nähe füllen; portalis.TestGruppe 0 leert es"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			TArray<UPortalisUnitComponent*> Members;
			UPortalisCombatSubsystem* Combat = World ? World->GetSubsystem<UPortalisCombatSubsystem>() : nullptr;
			UPortalisUnitComponent* Me = Combat ? Combat->GetPlayerUnit() : nullptr;
			if ((Args.Num() == 0 || Args[0] != TEXT("0")) && Me && Me->GetOwner())
			{
				Members.Add(Me);
				TArray<TPair<float, UPortalisUnitComponent*>> Near;
				for (TObjectIterator<UPortalisUnitComponent> It; It; ++It)
				{
					if (It->GetWorld() == World && *It != Me && !It->bHostile && It->GetOwner() && It->IsAlive())
					{
						Near.Add({ (float)FVector::Dist(It->GetOwner()->GetActorLocation(), Me->GetOwner()->GetActorLocation()), *It });
					}
				}
				Near.Sort([](const auto& A, const auto& B) { return A.Key < B.Key; });
				for (int32 i = 0; i < Near.Num() && Members.Num() < 5; ++i) { Members.Add(Near[i].Value); }
			}
			UPortalisHUDSubsystem::SetGroup(Members);
			UE_LOG(LogPortalis, Display, TEXT("[Gruppe] %d Mitglieder"), Members.Num());
		}));
	const int32 BarColumns[] = {10, 5, 2, 1};
	constexpr float ButtonSize = 54.f;

	// Farben der Oberfläche (docs/planung/UI-STIL.md, Thomas 01.12.: „bunter, heller, nicht schwarz“): warme Bronze, Gold
	const FLinearColor PanelFill(0.31f, 0.235f, 0.155f, 0.82f);
	const FLinearColor PanelEdge(0.94f, 0.77f, 0.39f, 1.f);
	const FLinearColor TextGold(1.f, 0.863f, 0.51f);
	const FLinearColor TextLight(0.96f, 0.933f, 0.87f);
	const FLinearColor HealthGreen(0.235f, 0.82f, 0.275f);
	const FLinearColor HostileRed(0.9f, 0.2f, 0.157f);

	FAutoConsoleCommandWithWorldAndArgs CmdEdit(
		TEXT("portalis.Oberflaeche"), TEXT("Oberfläche bearbeiten (1) oder fertig (0)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UPortalisHUDSubsystem* S = World ? World->GetSubsystem<UPortalisHUDSubsystem>() : nullptr)
			{
				S->SetEditing(Args.Num() == 0 ? !UPortalisHUDSubsystem::IsEditing() : Args[0] != TEXT("0"));
			}
		}));

	const FSlateBrush* Round(const FLinearColor& Fill, float Radius, const FLinearColor& Outline = FLinearColor::Transparent, float OutlineWidth = 0.f)
	{
		static TMap<FString, TUniquePtr<FSlateRoundedBoxBrush>> Cache;
		const FString Key = FString::Printf(TEXT("%s|%.1f|%s|%.1f"), *Fill.ToString(), Radius, *Outline.ToString(), OutlineWidth);
		if (TUniquePtr<FSlateRoundedBoxBrush>* Found = Cache.Find(Key))
		{
			return Found->Get();
		}
		return Cache.Add(Key, MakeUnique<FSlateRoundedBoxBrush>(Fill, Radius, Outline, OutlineWidth)).Get();
	}

	/** Bilder aus Content/Slate/Rahmen (Portalring), einmal geladen und gehalten. */
	const FSlateBrush* FrameBrush(const TCHAR* Name, float Size)
	{
		static TMap<FString, TSharedPtr<FSlateBrush>> Brushes;
		static TArray<TStrongObjectPtr<UTexture2D>> Keep;
		const FString Key = FString::Printf(TEXT("%s|%.0f"), Name, Size);
		if (TSharedPtr<FSlateBrush>* Found = Brushes.Find(Key)) { return Found->Get(); }
		TSharedPtr<FSlateBrush> B;
		const FString File = FPaths::ProjectContentDir() / TEXT("Slate/Rahmen") / (FString(Name) + TEXT(".png"));
		if (UTexture2D* Tex = FPaths::FileExists(File) ? FImageUtils::ImportFileAsTexture2D(File) : nullptr)
		{
			Keep.Add(TStrongObjectPtr<UTexture2D>(Tex));
			B = MakeShared<FSlateBrush>();
			B->SetResourceObject(Tex);
			B->ImageSize = FVector2D(Size, Size);
		}
		Brushes.Add(Key, B);
		return B.Get();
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

	FSlateFontInfo Font(int32 Size, bool bBold = true, bool bOutline = true)
	{
		FSlateFontInfo F = FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size);
		if (bOutline)
		{
			F.OutlineSettings.OutlineSize = 1;
			F.OutlineSettings.OutlineColor = FLinearColor(0, 0, 0, 0.9f);
		}
		return F;
	}

	FVector2D Measure(const FString& Text, const FSlateFontInfo& F)
	{
		return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, F);
	}

	UPortalisCombatSubsystem* Combat(const TWeakObjectPtr<UPortalisHUDSubsystem>& Hud)
	{
		return Hud.IsValid() && Hud->GetWorld() ? Hud->GetWorld()->GetSubsystem<UPortalisCombatSubsystem>() : nullptr;
	}

	UPortalisWaterSubsystem* Water(const TWeakObjectPtr<UPortalisHUDSubsystem>& Hud)
	{
		return Hud.IsValid() && Hud->GetWorld() ? Hud->GetWorld()->GetSubsystem<UPortalisWaterSubsystem>() : nullptr;
	}

	FString Number(float V) { return FString::FromInt(FMath::RoundToInt(V)); }

	// -----------------------------------------------------------------------------------------
	/** Balken mit abgerundeten Ecken, Glanzkante und Text in der Mitte (Leben, Wut). */
	class SPortalisBar : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SPortalisBar) : _Height(16.f), _Width(220.f), _FontSize(9) {}
			SLATE_ATTRIBUTE(float, Fraction)
			SLATE_ATTRIBUTE(FLinearColor, Color)
			SLATE_ATTRIBUTE(FString, Text)
			SLATE_ARGUMENT(float, Height)
			SLATE_ARGUMENT(float, Width)
			SLATE_ARGUMENT(int32, FontSize)
		SLATE_END_ARGS()

		void Construct(const FArguments& A)
		{
			Fraction = A._Fraction;
			Color = A._Color;
			Text = A._Text;
			Height = A._Height;
			Width = A._Width;
			FontSize = A._FontSize;
		}

		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(Width, Height); }

		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out,
			int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2f Size = FVector2f(G.GetLocalSize());
			FSlateDrawElement::MakeBox(Out, Layer, G.ToPaintGeometry(), Round(FLinearColor::White, 3.f, FLinearColor(0.f, 0.f, 0.f, 1.f), 1.f), ESlateDrawEffect::None, FLinearColor(0.02f, 0.02f, 0.02f, 0.8f));
			const float F = FMath::Clamp(Fraction.Get(0.f), 0.f, 1.f);
			if (F > 0.f)
			{
				const FVector2f FillSize(FMath::Max(2.f, (Size.X - 2.f) * F), Size.Y - 2.f);
				const FLinearColor C = Color.Get(HealthGreen);
				FSlateDrawElement::MakeBox(Out, Layer + 1, G.ToPaintGeometry(FillSize, FSlateLayoutTransform(FVector2f(1.f, 1.f))), Round(FLinearColor::White, 2.f), ESlateDrawEffect::None, C);
				FSlateDrawElement::MakeBox(Out, Layer + 2, G.ToPaintGeometry(FVector2f(FillSize.X, FillSize.Y * 0.45f), FSlateLayoutTransform(FVector2f(1.f, 1.f))),
					Round(FLinearColor::White, 2.f), ESlateDrawEffect::None, FLinearColor(1.f, 1.f, 1.f, 0.14f));
			}
			const FString S = Text.Get(FString());
			if (!S.IsEmpty())
			{
				const FSlateFontInfo Fnt = Font(FontSize);
				const FVector2D M = Measure(S, Fnt);
				FSlateDrawElement::MakeText(Out, Layer + 3, G.ToPaintGeometry(FVector2f(M), FSlateLayoutTransform(FVector2f((Size.X - M.X) * 0.5f, (Size.Y - M.Y) * 0.5f))), S, Fnt, ESlateDrawEffect::None, TextLight);
			}
			return Layer + 3;
		}

	private:
		TAttribute<float> Fraction;
		TAttribute<FLinearColor> Color;
		TAttribute<FString> Text;
		float Height = 16.f;
		float Width = 220.f;
		int32 FontSize = 9;
	};

	// -----------------------------------------------------------------------------------------
	/** Verschiebbares Fenster; im Bearbeitungsmodus ziehen, Mausrad = Größe, Rechtsklick = Form. */
	class SPortalisFrame : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SPortalisFrame) : _Interactive(false) {}
			SLATE_ARGUMENT(FName, Id)
			SLATE_ARGUMENT(FText, Title)
			SLATE_ARGUMENT(bool, Interactive)
			SLATE_ATTRIBUTE(bool, ShowInGame)
			SLATE_DEFAULT_SLOT(FArguments, Content)
		SLATE_END_ARGS()

		void Construct(const FArguments& A, UPortalisHUDSubsystem* InHud)
		{
			Hud = InHud;
			Id = A._Id;
			bInteractive = A._Interactive;
			ShowInGame = A._ShowInGame;
			SetVisibility(TAttribute<EVisibility>::CreateSP(this, &SPortalisFrame::FrameVisibility));
			ChildSlot
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SDPIScaler).DPIScale_Lambda([this]() { return Hud.IsValid() ? Hud->Layout(Id).Scale : 1.f; })
					[ A._Content.Widget ]
				]
				+ SOverlay::Slot()
				[
					SNew(SBorder)
					.Visibility_Lambda([]() { return UPortalisHUDSubsystem::IsEditing() ? EVisibility::Visible : EVisibility::Collapsed; })
					.BorderImage(Round(FLinearColor(1.f, 0.8f, 0.3f, 0.12f), 4.f, FLinearColor(1.f, 0.8f, 0.3f, 0.95f), 2.f))
					.HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(FMargin(4, -18, 4, 0))
					[
						SNew(STextBlock).Text(A._Title).Font(Font(10)).ColorAndOpacity(TextGold)
					]
				]
			];
		}

		virtual FReply OnMouseButtonDown(const FGeometry& G, const FPointerEvent& E) override
		{
			if (!UPortalisHUDSubsystem::IsEditing() || !Hud.IsValid())
			{
				return FReply::Unhandled();
			}
			if (E.GetEffectingButton() == EKeys::LeftMouseButton)
			{
				bDragging = true;
				LastPos = E.GetScreenSpacePosition();
				return FReply::Handled().CaptureMouse(SharedThis(this));
			}
			if (E.GetEffectingButton() == EKeys::RightMouseButton && Id == IdActionBar)
			{
				FPortalisFrameLayout& L = Hud->Layout(Id);
				L.Variant = (L.Variant + 1) % UE_ARRAY_COUNT(BarColumns);
				Hud->RebuildActionBar();
				Hud->SaveLayout(Id);
				return FReply::Handled();
			}
			return FReply::Unhandled();
		}

		virtual FReply OnMouseMove(const FGeometry& G, const FPointerEvent& E) override
		{
			if (!bDragging || !HasMouseCapture() || !Hud.IsValid())
			{
				return FReply::Unhandled();
			}
			const FVector2D Delta = (E.GetScreenSpacePosition() - LastPos) / FMath::Max(G.Scale, 0.01f);
			LastPos = E.GetScreenSpacePosition();
			FPortalisFrameLayout& L = Hud->Layout(Id);
			const FVector2D CS = Hud->CanvasSize();
			L.Center.X = FMath::Clamp(L.Center.X + Delta.X / CS.X, 0.0, 1.0);
			L.Center.Y = FMath::Clamp(L.Center.Y + Delta.Y / CS.Y, 0.0, 1.0);
			return FReply::Handled();
		}

		virtual FReply OnMouseButtonUp(const FGeometry& G, const FPointerEvent& E) override
		{
			if (bDragging)
			{
				bDragging = false;
				if (Hud.IsValid())
				{
					Hud->SaveLayout(Id);
				}
				return FReply::Handled().ReleaseMouseCapture();
			}
			return FReply::Unhandled();
		}

		virtual FReply OnMouseWheel(const FGeometry& G, const FPointerEvent& E) override
		{
			if (!UPortalisHUDSubsystem::IsEditing() || !Hud.IsValid())
			{
				return FReply::Unhandled();
			}
			FPortalisFrameLayout& L = Hud->Layout(Id);
			L.Scale = FMath::Clamp(L.Scale + 0.1f * E.GetWheelDelta(), 0.5f, 2.5f);
			Hud->SaveLayout(Id);
			return FReply::Handled();
		}

	private:
		EVisibility FrameVisibility() const
		{
			if (UPortalisHUDSubsystem::IsEditing())
			{
				return EVisibility::Visible;
			}
			if (!ShowInGame.Get(true))
			{
				return EVisibility::Collapsed;
			}
			return bInteractive ? EVisibility::SelfHitTestInvisible : EVisibility::HitTestInvisible;
		}

		TWeakObjectPtr<UPortalisHUDSubsystem> Hud;
		FName Id;
		bool bInteractive = false;
		TAttribute<bool> ShowInGame;
		bool bDragging = false;
		FVector2D LastPos;
	};

	// -----------------------------------------------------------------------------------------
	/**
	 * Kleines Portal als Questziel-Zeichen (P2-49, Thomas 04.12.: „auf der Karte ein kleines Portal sehen“):
	 * goldener Ring, violett-blaue Mitte, heller Kern; pulsiert über die Deckkraft.
	 */
	void DrawQuestPortal(FSlateWindowElementList& Out, int32 Layer, const FGeometry& G, const FVector2f& Center, float R, double Time)
	{
		// Farbe kommt über die Tönung (weiße runde Fläche), wie bei den Lebensbalken
		const float Pulse = 0.65f + 0.35f * FMath::Sin(Time * 4.0);
		auto Disc = [&](int32 L, float Rad, const FLinearColor& Col)
		{
			FSlateDrawElement::MakeBox(Out, L, G.ToPaintGeometry(FVector2f(2.f * Rad, 2.f * Rad), FSlateLayoutTransform(Center - FVector2f(Rad, Rad))),
				Round(FLinearColor::White, Rad), ESlateDrawEffect::None, Col);
		};
		Disc(Layer, R + 1.5f, FLinearColor(0.12f, 0.06f, 0.f, 0.85f));                     // dunkler Rand
		Disc(Layer + 1, R, FLinearColor(1.f, 0.8f, 0.28f));                                  // goldener Ring
		Disc(Layer + 2, R * 0.74f, FLinearColor(0.36f, 0.16f, 0.82f));                       // violettes Portal
		Disc(Layer + 3, R * 0.42f, FLinearColor(0.55f, 0.88f, 1.f, Pulse));                  // leuchtender Kern
	}

	/** Portal-Zeichen als eigenes Element (Minikarte, Gebietskarte). */
	class SPortalisQuestPortal : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SPortalisQuestPortal) : _Radius(7.f) {}
			SLATE_ARGUMENT(float, Radius)
		SLATE_END_ARGS()
		void Construct(const FArguments& A) { R = A._Radius; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(2.f * R, 2.f * R); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			DrawQuestPortal(Out, Layer, G, FVector2f(R, R), R, FPlatformTime::Seconds());
			return Layer + 4;
		}
	private:
		float R = 7.f;
	};

	// -----------------------------------------------------------------------------------------
	/** Namensschilder, Zielmarkierung und Kampfzahlen über den Figuren (direkt gezeichnet). */
	class SPortalisWorldLayer : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SPortalisWorldLayer) {}
		SLATE_END_ARGS()

		void Construct(const FArguments&, UPortalisHUDSubsystem* InHud) { Hud = InHud; }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }

		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& Out,
			int32 Layer, const FWidgetStyle&, bool) const override
		{
			UPortalisCombatSubsystem* C = Combat(Hud);
			UWorld* World = Hud.IsValid() ? Hud->GetWorld() : nullptr;
			APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
			if (!C || !PC || !PC->GetPawn())
			{
				return Layer;
			}
			const float Scale = FMath::Max(G.Scale, 0.01f);
			const FVector Eye = PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : PC->GetPawn()->GetActorLocation();
			const UPortalisUnitComponent* Target = C->GetTarget();

			// Namensschilder (Gegner bis 40 m, Ziel immer)
			for (TObjectIterator<UPortalisUnitComponent> It; It; ++It)
			{
				const UPortalisUnitComponent* U = *It;
				if (U->GetWorld() != World || U == C->GetPlayerUnit() || !U->GetOwner() || !U->IsAlive())
				{
					continue;
				}
				const bool bIsTarget = U == Target;
				// Einstellung im Esc-Menü (E54): Notwendiges bleibt – das Ziel wird immer angezeigt
				if (!bIsTarget)
				{
					const int32 Mode = FPortalisUserPrefs::Nameplates();
					if (!U->bHostile && !FPortalisUserPrefs::FriendlyNames()) { continue; }
					if (U->bHostile && (Mode == 2 || (Mode == 1 && !U->IsInCombat()))) { continue; }
				}
				const float Dist = FVector::Dist(Eye, U->GetOwner()->GetActorLocation());
				if (!bIsTarget && Dist > 4000.f)
				{
					continue;
				}
				FVector2D Px;
				if (!PC->ProjectWorldLocationToScreen(U->GetHeadLocation(), Px))
				{
					continue;
				}
				const FVector2D P = Px / Scale;
				const FSlateFontInfo NameFont = Font(bIsTarget ? 12 : 10);
				const FString Name = U->DisplayName.ToString();
				const FVector2D M = Measure(Name, NameFont);
				const FLinearColor NameColor = U->bHostile ? FLinearColor(1.f, 0.35f, 0.28f) : TextGold;
				FSlateDrawElement::MakeText(Out, Layer + 2, G.ToPaintGeometry(FVector2f(M), FSlateLayoutTransform(FVector2f(P.X - M.X * 0.5f, P.Y - M.Y - 10.f))),
					Name, NameFont, ESlateDrawEffect::None, NameColor);
				if (U->bHostile)
				{
					const float W = bIsTarget ? 96.f : 72.f;
					const FVector2f BarPos(P.X - W * 0.5f, P.Y - 6.f);
					FSlateDrawElement::MakeBox(Out, Layer + 1, G.ToPaintGeometry(FVector2f(W, 7.f), FSlateLayoutTransform(BarPos)), Round(FLinearColor::White, 2.f), ESlateDrawEffect::None, FLinearColor(0.f, 0.f, 0.f, 0.8f));
					FSlateDrawElement::MakeBox(Out, Layer + 2, G.ToPaintGeometry(FVector2f((W - 2.f) * U->Health / FMath::Max(U->MaxHealth, 1.f), 5.f), FSlateLayoutTransform(BarPos + FVector2f(1.f, 1.f))),
						Round(FLinearColor::White, 1.5f), ESlateDrawEffect::None, HostileRed);
				}
				if (bIsTarget)
				{
					// Goldener Pfeil über dem Ziel
					const FSlateFontInfo Arrow = Font(18);
					const FString A = TEXT("▼");
					const FVector2D AM = Measure(A, Arrow);
					const float Bob = 3.f * FMath::Sin(World->GetTimeSeconds() * 4.f);
					FSlateDrawElement::MakeText(Out, Layer + 3, G.ToPaintGeometry(FVector2f(AM), FSlateLayoutTransform(FVector2f(P.X - AM.X * 0.5f, P.Y - M.Y - AM.Y - 12.f + Bob))),
						A, Arrow, ESlateDrawEffect::None, TextGold);
				}
			}

			// Kampfzahlen: steigen auf und verblassen
			const double Now = World->GetTimeSeconds();
			for (const UPortalisHUDSubsystem::FCombatNumber& N : Hud->GetCombatNumbers())
			{
				const float Age = float(Now - N.Time);
				FVector2D Px;
				if (Age > 1.3f || !PC->ProjectWorldLocationToScreen(N.WorldLocation, Px))
				{
					continue;
				}
				const bool bPlayerHit = N.Unit.Get() == C->GetPlayerUnit();
				const FString S = !N.Text.IsEmpty() ? N.Text : (N.Amount > 0.f ? Number(N.Amount) : (N.Amount < 0.f ? TEXT("+") + Number(-N.Amount) : TEXT("Betäubt!")));
				const FSlateFontInfo F = Font(N.bCritical || !N.Text.IsEmpty() ? 20 : 16);
				const FVector2D M = Measure(S, F);
				const FVector2D P = Px / Scale + FVector2D(N.Drift, -70.f * Age);
				FLinearColor Col = !N.Text.IsEmpty() ? N.Color : (N.Amount < 0.f ? FLinearColor(0.35f, 1.f, 0.4f) : (bPlayerHit ? FLinearColor(1.f, 0.25f, 0.2f) : (N.bCritical ? FLinearColor(1.f, 0.6f, 0.15f) : FLinearColor(1.f, 0.95f, 0.4f))));
				Col.A = FMath::Clamp(1.f - (Age - 0.8f) / 0.5f, 0.f, 1.f);
				FSlateDrawElement::MakeText(Out, Layer + 4, G.ToPaintGeometry(FVector2f(M), FSlateLayoutTransform(FVector2f(P - M * 0.5))), S, F, ESlateDrawEffect::None, Col);
			}

			// Questziel wie in WoW (P2-49, Thomas 04.12.): Portal über dem Ziel mit Entfernung in Metern;
			// liegt das Ziel außerhalb des Bildes, steht das Portal am Rand mit einem Pfeil in seine Richtung
			const UPortalisQuestUiSubsystem* QUi = World->GetSubsystem<UPortalisQuestUiSubsystem>();
			FVector Goal;
			if (QUi && QUi->GetFocusTarget(Goal))
			{
				const float Meters = FVector::Dist2D(PC->GetPawn()->GetActorLocation(), Goal) / 100.f;
				if (Meters > 4.f)
				{
					const FVector2D Size = G.GetLocalSize();
					const FVector Above = Goal + FVector(0.f, 0.f, 250.f);
					const FRotator CamRot = PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraRotation() : PC->GetControlRotation();
					const FVector Local = CamRot.UnrotateVector(Above - Eye);
					FVector2D P = Size * 0.5;
					FVector2D Px;
					bool bOnScreen = false;
					if (Local.X > 1.f && PC->ProjectWorldLocationToScreen(Above, Px))
					{
						P = Px / Scale;
						bOnScreen = P.X > 50.0 && P.X < Size.X - 50.0 && P.Y > 50.0 && P.Y < Size.Y - 50.0;
					}
					FVector2D Dir(Local.Y, -Local.Z);
					if (Local.X <= 1.f) { Dir.Y = FMath::Abs(Dir.Y) + 1.f; }   // hinter der Kamera: nach unten zeigen
					Dir = Dir.IsNearlyZero() ? FVector2D(0.0, 1.0) : Dir.GetSafeNormal();
					if (!bOnScreen)
					{
						const FVector2D Half = Size * 0.5 - FVector2D(70.0, 80.0);
						const double T = FMath::Min(Half.X / FMath::Max(FMath::Abs(Dir.X), 1e-3), Half.Y / FMath::Max(FMath::Abs(Dir.Y), 1e-3));
						P = Size * 0.5 + Dir * T;
					}
					const float R = 13.f;
					DrawQuestPortal(Out, Layer + 5, G, FVector2f(P), R, Now);   // Ebenen 5–8
					const FString Dist = Meters >= 1000.f ? FString::Printf(TEXT("%.1f km"), Meters / 1000.f) : FString::Printf(TEXT("%d m"), FMath::RoundToInt(Meters));
					const FSlateFontInfo DF = Font(12);
					const FVector2D DM = Measure(Dist, DF);
					FSlateDrawElement::MakeText(Out, Layer + 9, G.ToPaintGeometry(FVector2f(DM), FSlateLayoutTransform(FVector2f(P.X - DM.X * 0.5f, P.Y + R + 3.f))),
						Dist, DF, ESlateDrawEffect::None, TextGold);   // über dem Portal
					if (!bOnScreen)
					{
						// Pfeil vom Portal weg in Richtung Ziel (▲ zeigt nach oben, gedreht)
						const FSlateFontInfo AF = Font(16);
						const FString A = TEXT("▲");
						const FVector2D AM = Measure(A, AF);
						const FVector2D AP = P + Dir * (R + 14.f) - AM * 0.5;
						FSlateDrawElement::MakeText(Out, Layer + 9,
							G.ToPaintGeometry(FVector2f(AM), FSlateLayoutTransform(FVector2f(AP)), FSlateRenderTransform(FQuat2D(FMath::Atan2(Dir.X, -Dir.Y))), FVector2f(0.5f, 0.5f)),
							A, AF, ESlateDrawEffect::None, TextGold);
					}
				}
			}
			return Layer + 9;
		}

	private:
		TWeakObjectPtr<UPortalisHUDSubsystem> Hud;
	};

	// -----------------------------------------------------------------------------------------
	TSharedRef<SWidget> MakeUnitFrame(TWeakObjectPtr<UPortalisHUDSubsystem> Hud, bool bTarget)
	{
		auto Unit = [Hud, bTarget]() -> UPortalisUnitComponent*
		{
			UPortalisCombatSubsystem* C = Combat(Hud);
			return C ? (bTarget ? C->GetTarget() : C->GetPlayerUnit()) : nullptr;
		};
		// Rundes Porträt mit Stufen-Abzeichen (UI-STIL.md): Element-Farbe des Volkes, Anfangsbuchstabe in Cinzel
		auto PortraitColor = [Unit, bTarget]()
		{
			const UPortalisUnitComponent* U = Unit();
			if (!U) { return FLinearColor(0.3f, 0.25f, 0.2f); }
			if (U->bHostile) { return FLinearColor(0.6f, 0.16f, 0.12f); }
			return bTarget ? FLinearColor(0.55f, 0.45f, 0.2f) : PortalisCharacters::Active().Color * 0.75f;
		};
		const FSlateBrush* Ring = FrameBrush(TEXT("portalring_portraet"), 84.f);
		TSharedRef<SWidget> Portrait = SNew(SBox).WidthOverride(84.f).HeightOverride(84.f)
			[
				SNew(SOverlay)
				+ SOverlay::Slot().Padding(10.f)
				[
					SNew(SBorder).BorderImage_Lambda([PortraitColor]() { return Round(PortraitColor(), 32.f, PanelEdge, 3.f); })
					.HAlign(HAlign_Center).VAlign(VAlign_Center)
					[
						SNew(STextBlock).Font(TitleFont(26)).ColorAndOpacity(FLinearColor::White)
						.Text_Lambda([Unit]() { const UPortalisUnitComponent* U = Unit(); return U ? FText::FromString(U->DisplayName.ToString().Left(1)) : FText::GetEmpty(); })
					]
				]
				+ SOverlay::Slot()[ Ring ? StaticCastSharedRef<SWidget>(SNew(SImage).Image(Ring)) : SNullWidget::NullWidget ]
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom)
				[
					SNew(SBox).WidthOverride(26.f).HeightOverride(26.f)
					[
						SNew(SBorder).BorderImage(Round(FLinearColor(0.227f, 0.173f, 0.118f, 1.f), 13.f, PanelEdge, 2.f))
						.HAlign(HAlign_Center).VAlign(VAlign_Center)
						[
							SNew(STextBlock).Font(Font(10)).ColorAndOpacity(TextGold)
							.Text_Lambda([Unit]() { const UPortalisUnitComponent* U = Unit(); return U ? FText::AsNumber(U->Level) : FText::GetEmpty(); })
						]
					]
				]
			];
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, -14, 0)[ Portrait ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
		SNew(SBorder)
			.BorderImage(Round(PanelFill, 6.f, PanelEdge, 1.5f))
			.Padding(FMargin(14, 7, 10, 8))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 4)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f)
					[
						SNew(STextBlock).Font(TitleFont(13))
						.Text_Lambda([Unit, bTarget]() { const UPortalisUnitComponent* U = Unit(); return U ? U->DisplayName : (bTarget ? LOCTEXT("Ziel", "Ziel") : FText::GetEmpty()); })
						.ColorAndOpacity_Lambda([Unit]() { const UPortalisUnitComponent* U = Unit(); return FSlateColor(U && U->bHostile ? FLinearColor(1.f, 0.4f, 0.32f) : TextGold); })
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(STextBlock).Font(Font(10, false)).ColorAndOpacity(TextLight)
						.Text_Lambda([Unit]() { const UPortalisUnitComponent* U = Unit(); return U ? FText::Format(LOCTEXT("Stufe", "Stufe {0}"), U->Level) : FText::GetEmpty(); })
					]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SPortalisBar).Width(230.f).Height(18.f)
					.Fraction_Lambda([Unit]() { const UPortalisUnitComponent* U = Unit(); return U ? U->Health / FMath::Max(U->MaxHealth, 1.f) : 0.f; })
					.Color_Lambda([Unit]() { const UPortalisUnitComponent* U = Unit(); return U && U->bHostile ? HostileRed : HealthGreen; })
					.Text_Lambda([Unit]() { const UPortalisUnitComponent* U = Unit(); return U ? FString::Printf(TEXT("%d %%     %s / %s"), FMath::RoundToInt(100.f * U->Health / FMath::Max(U->MaxHealth, 1.f)), *Number(U->Health), *Number(U->MaxHealth)) : FString(); })
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)
				[
					SNew(SPortalisBar).Width(230.f).Height(11.f).FontSize(7)
					.Visibility_Lambda([Unit]() { const UPortalisUnitComponent* U = Unit(); return U && U->MaxResource > 0.f ? EVisibility::Visible : EVisibility::Collapsed; })
					.Fraction_Lambda([Unit]() { const UPortalisUnitComponent* U = Unit(); return U && U->MaxResource > 0.f ? U->Resource / U->MaxResource : 0.f; })
					.Color_Lambda([Unit]() { const UPortalisUnitComponent* U = Unit(); return U ? U->ResourceColor : FLinearColor::Black; })
					.Text_Lambda([Unit]() { const UPortalisUnitComponent* U = Unit(); return U && U->MaxResource > 0.f ? FString::Printf(TEXT("%s %s"), *U->ResourceName.ToString(), *Number(U->Resource)) : FString(); })
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)
				[
					SNew(STextBlock).Font(Font(9, false)).ColorAndOpacity(FLinearColor(0.75f, 0.85f, 1.f))
					.Visibility_Lambda([Unit]() { const UPortalisUnitComponent* U = Unit(); return U && (U->IsStunned() || U->IsSlowed()) ? EVisibility::Visible : EVisibility::Collapsed; })
					.Text_Lambda([Unit]()
					{
						const UPortalisUnitComponent* U = Unit();
						if (!U) { return FText::GetEmpty(); }
						return U->IsStunned() ? LOCTEXT("Betaeubt", "Betäubt") : LOCTEXT("Verlangsamt", "Verlangsamt (−30 % Tempo)");
					})
				]
			]
			];
	}

	/** Ziehen einer Fähigkeit aus der Aktionsleiste auf einen anderen Platz (Thomas 06.12.: „anklicken, gedrückt halten,
	 *  woanders hinziehen – Anordnung wechseln“). */
	class FPortalisBarDragOp : public FDragDropOperation
	{
	public:
		DRAG_DROP_OPERATOR_TYPE(FPortalisBarDragOp, FDragDropOperation)
		int32 FromSlot = 0;
		const FSlateBrush* Icon = nullptr;
		FLinearColor Color = FLinearColor::Gray;
		FString Glyph;

		static TSharedRef<FPortalisBarDragOp> New(int32 InSlot, const FPortalisAbility& A)
		{
			TSharedRef<FPortalisBarDragOp> Op = MakeShared<FPortalisBarDragOp>();
			Op->FromSlot = InSlot;
			Op->Icon = A.Icon.IsValid() ? A.Icon.Get() : nullptr;
			Op->Color = A.Color;
			Op->Glyph = A.Glyph;
			Op->Construct();
			return Op;
		}

		virtual TSharedPtr<SWidget> GetDefaultDecorator() const override
		{
			return SNew(SBox).WidthOverride(ButtonSize).HeightOverride(ButtonSize)
				[
					SNew(SBorder).BorderImage(Round(Color, 6.f, FLinearColor(1.f, 0.82f, 0.35f), 2.f)).Padding(3.f)
					.HAlign(HAlign_Center).VAlign(VAlign_Center)
					[
						Icon ? StaticCastSharedRef<SWidget>(SNew(SImage).Image(Icon))
						     : StaticCastSharedRef<SWidget>(SNew(STextBlock).Font(Font(22)).Text(FText::FromString(Glyph)))
					]
				];
		}
	};

	/** Ein Platz der Aktionsleiste: kurzer Klick = Fähigkeit benutzen (beim Loslassen), gedrückt halten und ziehen = verschieben.
	 *  Auf einen anderen Platz fallen lassen tauscht die beiden. */
	class SPortalisActionSlot : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SPortalisActionSlot) {}
			SLATE_ARGUMENT(TWeakObjectPtr<UPortalisHUDSubsystem>, Hud)
			SLATE_ARGUMENT(int32, Slot)
			SLATE_DEFAULT_SLOT(FArguments, Content)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args)
		{
			Hud = Args._Hud;
			Slot = Args._Slot;
			ChildSlot
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[ Args._Content.Widget ]
				// goldener Rahmen, solange eine gezogene Fähigkeit über diesem Platz schwebt
				+ SOverlay::Slot()
				[
					SNew(SBorder).Visibility_Lambda([this]() { return bHover ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
					.BorderImage(Round(FLinearColor(1.f, 0.82f, 0.35f, 0.25f), 6.f, FLinearColor(1.f, 0.82f, 0.35f), 2.5f))
				]
			];
		}
		virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent& E) override
		{
			if (UPortalisHUDSubsystem::IsEditing() || E.GetEffectingButton() != EKeys::LeftMouseButton)
			{
				return FReply::Unhandled();
			}
			bPressed = true;
			return FReply::Handled().DetectDrag(SharedThis(this), EKeys::LeftMouseButton);
		}
		virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent& E) override
		{
			if (!bPressed || E.GetEffectingButton() != EKeys::LeftMouseButton)
			{
				return FReply::Unhandled();
			}
			bPressed = false;   // ohne Ziehen losgelassen: ganz normal benutzen
			if (UPortalisCombatSubsystem* C = Combat(Hud))
			{
				C->UseSlot(Slot);
			}
			return FReply::Handled().ReleaseMouseCapture();
		}
		virtual FReply OnDragDetected(const FGeometry&, const FPointerEvent&) override
		{
			bPressed = false;
			UPortalisCombatSubsystem* C = Combat(Hud);
			const FPortalisAbility* A = C ? C->GetSlotAbility(Slot) : nullptr;
			if (!A)
			{
				return FReply::Unhandled();   // leerer Platz: nichts zu ziehen
			}
			return FReply::Handled().BeginDragDrop(FPortalisBarDragOp::New(Slot, *A));
		}
		virtual void OnDragEnter(const FGeometry&, const FDragDropEvent& E) override { bHover = E.GetOperationAs<FPortalisBarDragOp>().IsValid(); }
		virtual void OnDragLeave(const FDragDropEvent&) override { bHover = false; }
		virtual FReply OnDrop(const FGeometry&, const FDragDropEvent& E) override
		{
			bHover = false;
			if (TSharedPtr<FPortalisBarDragOp> Op = E.GetOperationAs<FPortalisBarDragOp>())
			{
				if (UPortalisCombatSubsystem* C = Combat(Hud))
				{
					C->SwapSlots(Op->FromSlot, Slot);
				}
				return FReply::Handled();
			}
			return FReply::Unhandled();
		}

	private:
		TWeakObjectPtr<UPortalisHUDSubsystem> Hud;
		int32 Slot = 0;
		bool bPressed = false;
		bool bHover = false;
	};

	TSharedRef<SWidget> MakeActionButton(TWeakObjectPtr<UPortalisHUDSubsystem> Hud, int32 Slot)
	{
		auto Ability = [Hud, Slot]() -> const FPortalisAbility*
		{
			UPortalisCombatSubsystem* C = Combat(Hud);
			return C ? C->GetSlotAbility(Slot) : nullptr;
		};
		return SNew(SBox).WidthOverride(ButtonSize).HeightOverride(ButtonSize)
			[
				SNew(SPortalisActionSlot).Hud(Hud).Slot(Slot)
				[
				SNew(SBorder)
				.BorderImage(Round(FLinearColor(0.f, 0.f, 0.f, 0.7f), 6.f, PanelEdge, 1.5f))
				.Padding(3.f)
				.ToolTipText_Lambda([Ability, Slot]()
				{
					const FPortalisAbility* A = Ability();
					if (!A)
					{
						return FText::Format(LOCTEXT("Leer", "Leerer Platz (Taste {0})"), UPortalisCombatSubsystem::GetSlotKeyLabel(Slot));
					}
					const FText Cost = A->Cost > 0.f ? FText::Format(LOCTEXT("Kosten", "{0} Wut"), FText::AsNumber(FMath::RoundToInt(A->Cost))) : LOCTEXT("Frei", "Keine Kosten");
					const FText Cd = A->Cooldown > 0.f ? FText::Format(LOCTEXT("CD", "Abklingzeit {0} s"), FText::AsNumber(FMath::RoundToInt(A->Cooldown))) : LOCTEXT("Sofort", "Sofort");
					return FText::Format(LOCTEXT("Tip", "{0}   (Taste {1})\n{2} · {3}\n\n{4}\n\n{5}"), A->Name, UPortalisCombatSubsystem::GetSlotKeyLabel(Slot), Cost, Cd, A->Effects, A->Description);
				})
				[
					SNew(SOverlay)
					// Symbolfläche in Elementfarbe
					+ SOverlay::Slot()
					[
						SNew(SBorder)
						.BorderImage(Round(FLinearColor::White, 4.f))
						.BorderBackgroundColor_Lambda([Ability, Hud, Slot]()
						{
							const FPortalisAbility* A = Ability();
							if (!A) { return FSlateColor(FLinearColor(0.06f, 0.05f, 0.045f)); }
							UPortalisCombatSubsystem* C = Combat(Hud);
							const bool bUsable = C && C->IsSlotUsable(Slot);
							return FSlateColor(bUsable ? A->Color : A->Color * FLinearColor(0.3f, 0.3f, 0.45f, 1.f));
						})
						.HAlign(HAlign_Center).VAlign(VAlign_Center)
						[
							SNew(STextBlock).Font(Font(22)).ColorAndOpacity(FLinearColor(1.f, 0.96f, 0.85f))
							.Text_Lambda([Ability]() { const FPortalisAbility* A = Ability(); return A && !A->Icon.IsValid() ? FText::FromString(A->Glyph) : FText::GetEmpty(); })
						]
					]
					// Symbolbild (P2-8) über der Farbfläche; nicht nutzbar = abgedunkelt
					+ SOverlay::Slot()
					[
						SNew(SImage)
						.Image_Lambda([Ability]() -> const FSlateBrush* { const FPortalisAbility* A = Ability(); return A && A->Icon.IsValid() ? A->Icon.Get() : nullptr; })
						.ColorAndOpacity_Lambda([Hud, Slot]()
						{
							UPortalisCombatSubsystem* C = Combat(Hud);
							return FSlateColor(C && C->IsSlotUsable(Slot) ? FLinearColor::White : FLinearColor(0.38f, 0.38f, 0.45f, 1.f));
						})
						.Visibility_Lambda([Ability]() { const FPortalisAbility* A = Ability(); return A && A->Icon.IsValid() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
					]
					// Glanz oben
					+ SOverlay::Slot().VAlign(VAlign_Top)
					[
						SNew(SBox).HeightOverride(ButtonSize * 0.4f)
						[ SNew(SBorder).BorderImage(Round(FLinearColor(1.f, 1.f, 1.f, 0.1f), 4.f)) ]
					]
					// Abklingzeit: dunkle Fläche schrumpft von oben nach unten, Sekunden in der Mitte
					+ SOverlay::Slot().VAlign(VAlign_Bottom)
					[
						SNew(SBox)
						.HeightOverride_Lambda([Hud, Slot]() { UPortalisCombatSubsystem* C = Combat(Hud); return (ButtonSize - 6.f) * (C ? C->GetCooldownFraction(Slot) : 0.f); })
						[ SNew(SBorder).BorderImage(Round(FLinearColor(0.f, 0.f, 0.f, 0.72f), 3.f)) ]
					]
					+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
					[
						SNew(STextBlock).Font(Font(16)).ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f))
						.Text_Lambda([Hud, Slot]()
						{
							UPortalisCombatSubsystem* C = Combat(Hud);
							const float R = C ? C->GetCooldownRemaining(Slot) : 0.f;
							return R > 1.2f ? FText::AsNumber(FMath::CeilToInt(R)) : FText::GetEmpty();
						})
					]
					// Tastenbeschriftung
					+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0, 0, 2, 0)
					[
						SNew(STextBlock).Font(Font(10)).ColorAndOpacity(FLinearColor(0.95f, 0.95f, 0.95f))
						.Text(UPortalisCombatSubsystem::GetSlotKeyLabel(Slot))
					]
				]
				]
			];
	}
}

// ---------------------------------------------------------------------------------------------

bool UPortalisHUDSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && !PortalisCharacters::IsMenuWorld(World) && Super::ShouldCreateSubsystem(Outer);
}

TStatId UPortalisHUDSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UPortalisHUDSubsystem, STATGROUP_Tickables);
}

void UPortalisHUDSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	bEditing = false;
	DamageHandle = UPortalisUnitComponent::OnDamage.AddUObject(this, &UPortalisHUDSubsystem::OnDamage);
}

void UPortalisHUDSubsystem::Deinitialize()
{
	UPortalisUnitComponent::OnDamage.Remove(DamageHandle);
	if (UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
	{
		if (UPortalisInventorySubsystem* Inv = GI->GetSubsystem<UPortalisInventorySubsystem>()) { Inv->OnChanged.Remove(BagHandle); }
	}
	if (Root.IsValid() && GetWorld() && GetWorld()->GetGameViewport())
	{
		GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Root.ToSharedRef());
	}
	Root.Reset();
	bEditing = false;
	Super::Deinitialize();
}

FPortalisFrameLayout& UPortalisHUDSubsystem::Layout(FName Id)
{
	if (FPortalisFrameLayout* L = Layouts.Find(Id))
	{
		return *L;
	}
	FPortalisFrameLayout L;
	if (Id == IdActionBar) { L.Center = FVector2D(0.5, 0.93); }
	else if (Id == IdPlayer) { L.Center = FVector2D(0.13, 0.08); }
	else if (Id == IdTarget) { L.Center = FVector2D(0.3, 0.08); }
	else if (Id == IdXp) { L.Center = FVector2D(0.5, 0.878); }
	else if (Id == IdGroup) { L.Center = FVector2D(0.07, 0.36); }
	else if (Id == IdMinimap) { L.Center = FVector2D(0.93, 0.14); }
	FString Saved;
	if (GConfig->GetString(LayoutSection, *Id.ToString(), Saved, GGameUserSettingsIni))
	{
		TArray<FString> P;
		Saved.ParseIntoArray(P, TEXT(","));
		if (P.Num() >= 4)
		{
			L.Center = FVector2D(FCString::Atod(*P[0]), FCString::Atod(*P[1]));
			L.Scale = FCString::Atof(*P[2]);
			L.Variant = FCString::Atoi(*P[3]);
		}
	}
	return Layouts.Add(Id, L);
}

void UPortalisHUDSubsystem::SaveLayout(FName Id)
{
	const FPortalisFrameLayout& L = Layout(Id);
	GConfig->SetString(LayoutSection, *Id.ToString(),
		*FString::Printf(TEXT("%.4f,%.4f,%.2f,%d"), L.Center.X, L.Center.Y, L.Scale, L.Variant), GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

void UPortalisHUDSubsystem::ResetLayout()
{
	Layouts.Empty();
	GConfig->EmptySection(LayoutSection, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
	RebuildActionBar();
}

FVector2D UPortalisHUDSubsystem::CanvasSize() const
{
	const FVector2D S = Canvas.IsValid() ? FVector2D(Canvas->GetCachedGeometry().GetLocalSize()) : FVector2D::ZeroVector;
	return S.X > 10.0 && S.Y > 10.0 ? S : FVector2D(1920.0, 1080.0);
}

void UPortalisHUDSubsystem::SetEditing(bool bOn)
{
	bEditing = bOn;
	UE_LOG(LogPortalis, Display, TEXT("Oberfläche bearbeiten: %s"), bOn ? TEXT("an") : TEXT("aus"));
}

void UPortalisHUDSubsystem::OnDamage(UPortalisUnitComponent* Unit, float Amount, bool bCritical)
{
	if (!Unit || Unit->GetWorld() != GetWorld())
	{
		return;
	}
	FCombatNumber N;
	N.Unit = Unit;
	N.WorldLocation = Unit->GetHeadLocation() + FVector(0, 0, 20);
	N.Amount = Amount;
	N.bCritical = bCritical;
	N.Time = GetWorld()->GetTimeSeconds();
	N.Drift = FMath::FRandRange(-25.f, 25.f);
	if (Amount == 0.f && !Unit->IsStunned())
	{
		return; // nur Betäubung ohne Schaden zeigen
	}
	CombatNumbers.Add(N);
}

void UPortalisHUDSubsystem::AddFloatingText(UPortalisUnitComponent* Unit, const FString& Text, const FLinearColor& Color)
{
	if (!Unit)
	{
		return;
	}
	FCombatNumber N;
	N.Unit = Unit;
	N.WorldLocation = Unit->GetHeadLocation() + FVector(0, 0, 50);
	N.Time = GetWorld()->GetTimeSeconds();
	N.Text = Text;
	N.Color = Color;
	CombatNumbers.Add(N);
}

void UPortalisHUDSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer || !World->HasBegunPlay())
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	CombatNumbers.RemoveAll([Now](const FCombatNumber& N) { return Now - N.Time > 1.4; });
	if (!Root.IsValid() && World->GetGameViewport() && World->GetFirstPlayerController())
	{
		Build();
	}
	if (GroupBuilt != GGroupVersion || GBuiltSolo != SoloHealerFrame(World->GetSubsystem<UPortalisCombatSubsystem>()))
	{
		RebuildGroup();
	}
}

void UPortalisHUDSubsystem::RebuildActionBar()
{
	if (!ActionBarHolder.IsValid())
	{
		return;
	}
	const int32 Columns = BarColumns[FMath::Clamp(Layout(IdActionBar).Variant, 0, int32(UE_ARRAY_COUNT(BarColumns)) - 1)];
	TSharedRef<SUniformGridPanel> Grid = SNew(SUniformGridPanel).SlotPadding(FMargin(3.f));
	for (int32 i = 0; i < UPortalisCombatSubsystem::NumSlots; ++i)
	{
		Grid->AddSlot(i % Columns, i / Columns)[MakeActionButton(this, i)];
	}
	ActionBarHolder->SetContent(
		SNew(SBorder)
		.BorderImage(Round(PanelFill, 8.f, PanelEdge, 1.5f))
		.Padding(5.f)
		[ Grid ]);
}

// Karte (Taste M): Gebietskarte des aktuellen Gebiets (P2-16, Spielerpunkt live) oder Weltkarte Vaelmar (P2-13, „Du bist hier“)
namespace
{
	struct FPortalisZoneInfo
	{
		const TCHAR* MapSuffix;   // Kartenname endet auf …
		const TCHAR* File;        // Content/Slate/Karte/<File>.png/.json
		FVector2D World;          // Lage auf der Weltkarte (docs/bilder/weltkarte_orte.json, xRel/yRel)
		const TCHAR* Title;
	};

	const FPortalisZoneInfo* FindZone(const FString& Map)
	{
		static const FPortalisZoneInfo Zones[] = {
			{ TEXT("Falkenrast"), TEXT("falkenrast"), FVector2D(0.225, 0.585), TEXT("Falkenrast") },
			{ TEXT("Glutkessel"), TEXT("glutkessel"), FVector2D(0.525, 0.82), TEXT("Der Glutkessel – Asharra") },
			{ TEXT("Frostkamm"), TEXT("frostkamm"), FVector2D(0.69, 0.31), TEXT("Der Windkamm – Velmhir") },
			{ TEXT("Gruenschleier"), TEXT("gruenschleier"), FVector2D(0.515, 0.175), TEXT("Der Grünschleier – Lethwyn") },
			{ TEXT("Gezeitenbucht"), TEXT("gezeitenbucht"), FVector2D(0.115, 0.81), TEXT("Die Gezeitenbucht – Maelis") },   // Südwestküste am Westmeer (Weltkarte: Maelis)
			{ TEXT("KalteKammer"), nullptr, FVector2D(0.69, 0.31), TEXT("Die Kalte Kammer") },
		};
		for (const FPortalisZoneInfo& Z : Zones)
		{
			if (Map.EndsWith(Z.MapSuffix)) { return &Z; }
		}
		return nullptr;
	}
}

FVector2D UPortalisHUDSubsystem::ZoneMarker() const
{
	const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!Pawn)
	{
		return FVector2D(0.5, 0.5);
	}
	return ZoneUV(Pawn->GetActorLocation());
}

FVector2D UPortalisHUDSubsystem::ZoneUV(const FVector& L) const
{
	// u = Mitte − x·K, v = Mitte − y·K (x, y in Metern ab mitteWeltCm; gespiegelt wie im Spiel, Norden oben)
	const double X = (L.X - ZoneCenterCm.X) / 100.0;
	const double Y = (L.Y - ZoneCenterCm.Y) / 100.0;
	const double Half = ZoneImageSize * 0.5;
	return FVector2D(FMath::Clamp((Half - X * ZonePixelsPerMeter) / ZoneImageSize, 0.0, 1.0),
		FMath::Clamp((Half - Y * ZonePixelsPerMeter) / ZoneImageSize, 0.0, 1.0));
}

TSharedRef<SWidget> UPortalisHUDSubsystem::MakeMapWindow()
{
	TWeakObjectPtr<UPortalisHUDSubsystem> Weak(this);
	auto LoadBrush = [this](const FString& File, TObjectPtr<UTexture2D>& Tex, TSharedPtr<FSlateBrush>& Brush)
	{
		Tex = FPaths::FileExists(File) ? FImageUtils::ImportFileAsTexture2D(File) : nullptr;
		Brush = MakeShared<FSlateBrush>();
		if (Tex)
		{
			Brush->SetResourceObject(Tex);
			Brush->ImageSize = FVector2D(Tex->GetSizeX(), Tex->GetSizeY());
		}
		else
		{
			UE_LOG(LogPortalis, Warning, TEXT("Karte nicht gefunden: %s"), *File);
		}
	};
	LoadBrush(FPaths::ProjectContentDir() / TEXT("Slate/Karte/weltkarte.png"), MapTexture, MapBrush);

	const FPortalisZoneInfo* Zone = FindZone(GetWorld()->GetMapName());
	const FVector2D Here = Zone ? Zone->World : FVector2D(0.225, 0.585);
	const FText ZoneName = Zone ? FText::FromString(Zone->Title) : LOCTEXT("ZoneFalk", "Falkenrast");

	// Gebietskarte und Umrechnung laden
	ZoneTexture = nullptr;
	ZoneBrush.Reset();
	if (Zone && Zone->File)
	{
		const FString Base = FPaths::ProjectContentDir() / TEXT("Slate/Karte") / Zone->File;
		LoadBrush(Base + TEXT(".png"), ZoneTexture, ZoneBrush);
		FString Json;
		TSharedPtr<FJsonObject> Obj;
		if (FFileHelper::LoadFileToString(Json, *(Base + TEXT(".json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Obj) && Obj.IsValid())
		{
			ZonePixelsPerMeter = Obj->GetNumberField(TEXT("bildpunkteJeMeter"));
			ZoneImageSize = Obj->GetNumberField(TEXT("groesseBild"));
			const TArray<TSharedPtr<FJsonValue>>* Center = nullptr;
			if (Obj->TryGetArrayField(TEXT("mitteWeltCm"), Center) && Center->Num() == 2)
			{
				ZoneCenterCm = FVector2D((*Center)[0]->AsNumber(), (*Center)[1]->AsNumber());
			}
		}
	}
	const bool bHasZone = ZoneTexture != nullptr;
	bMapShowZone = bHasZone;

	auto WorldSize = [Weak]() { const float W = Weak.IsValid() ? FMath::Min(Weak->CanvasSize().X * 0.78f, Weak->CanvasSize().Y * 0.8f * 16.f / 9.f) : 1280.f; return FVector2D(W, W * 9.f / 16.f); };
	auto ZoneSize = [WorldSize]() { const float H = WorldSize().Y; return FVector2D(H, H); };
	auto ShowZone = [Weak]() { return Weak.IsValid() && Weak->bMapShowZone; };

	// Pulsierender Punkt mit Beschriftung
	auto Marker = [](const FText& Label)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(22.f).HeightOverride(22.f)
				[
					SNew(SBorder)
					.BorderImage(Round(FLinearColor(1.f, 0.85f, 0.2f), 11.f, FLinearColor(0.1f, 0.05f, 0.f), 2.f))
					.ColorAndOpacity_Lambda([]() { const float P = 0.6f + 0.4f * FMath::Sin(FPlatformTime::Seconds() * 5.0); return FLinearColor(1, 1, 1, P); })
					.BorderBackgroundColor_Lambda([]() { const float P = 0.6f + 0.4f * FMath::Sin(FPlatformTime::Seconds() * 5.0); return FLinearColor(1, 1, 1, P); })
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6, 0, 0, 0)
			[
				SNew(SBorder).BorderImage(Round(PanelFill, 4.f, PanelEdge, 1.f)).Padding(FMargin(6, 2))
				[ SNew(STextBlock).Font(Font(12)).ColorAndOpacity(FLinearColor(1.f, 0.9f, 0.5f)).Text(Label) ]
			];
	};

	auto TabButton = [Weak, ShowZone](const FText& Label, bool bZoneTab)
	{
		return SNew(SButton)
			.ButtonColorAndOpacity_Lambda([ShowZone, bZoneTab]() { return ShowZone() == bZoneTab ? FLinearColor(0.75f, 0.55f, 0.2f) : FLinearColor(0.2f, 0.18f, 0.15f); })
			.ContentPadding(FMargin(10, 3))
			.OnClicked_Lambda([Weak, bZoneTab]() { if (Weak.IsValid() && (Weak->ZoneTexture || !bZoneTab)) { Weak->bMapShowZone = bZoneTab; } return FReply::Handled(); })
			[ SNew(STextBlock).Font(Font(12)).ColorAndOpacity(FLinearColor::White).Text(Label) ];
	};

	return SNew(SBorder)
		.Visibility_Lambda([]() { return bMapOpen ? EVisibility::Visible : EVisibility::Collapsed; })
		.BorderImage(Round(PanelFill, 10.f, PanelEdge, 2.f))
		.Padding(8.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(6, 2, 6, 8)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[ SNew(STextBlock).Font(Font(16)).ColorAndOpacity(TextLight).Text(FText::Format(LOCTEXT("KarteTitel", "Vaelmar  ·  {0}"), ZoneName)) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 6, 0)
				[ SNew(SBox).Visibility(bHasZone ? EVisibility::Visible : EVisibility::Collapsed)[ TabButton(LOCTEXT("TabGebiet", "Gebiet"), true) ] ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 14, 0)
				[ TabButton(LOCTEXT("TabWelt", "Welt"), false) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[ SNew(STextBlock).Font(Font(11, false)).ColorAndOpacity(TextLight).Text(LOCTEXT("KarteHilfe", "M oder Esc: schließen")) ]
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBox)
				.WidthOverride_Lambda([WorldSize]() { return WorldSize().X; })
				.HeightOverride_Lambda([WorldSize]() { return WorldSize().Y; })
				[
					SNew(SOverlay)
					// --- Weltkarte ---
					+ SOverlay::Slot()
					[
						SNew(SOverlay)
						.Visibility_Lambda([ShowZone]() { return ShowZone() ? EVisibility::Collapsed : EVisibility::Visible; })
						+ SOverlay::Slot()[ SNew(SImage).Image(MapBrush.Get()) ]
						+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)
						.Padding(TAttribute<FMargin>::CreateLambda([WorldSize, Here]() { const FVector2D S = WorldSize(); return FMargin(S.X * Here.X - 11.f, S.Y * Here.Y - 11.f, 0, 0); }))
						[ Marker(LOCTEXT("DuBistHier", "Du bist hier")) ]
					]
					// --- Gebietskarte (quadratisch, mittig) ---
					+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Fill)
					[
						SNew(SBox)
						.Visibility_Lambda([ShowZone]() { return ShowZone() ? EVisibility::Visible : EVisibility::Collapsed; })
						.WidthOverride_Lambda([ZoneSize]() { return ZoneSize().X; })
						.HeightOverride_Lambda([ZoneSize]() { return ZoneSize().Y; })
						[
							SNew(SOverlay)
							+ SOverlay::Slot()[ SNew(SImage).Image(ZoneBrush.IsValid() ? ZoneBrush.Get() : MapBrush.Get()) ]
							+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)
							.Padding(TAttribute<FMargin>::CreateLambda([Weak, ZoneSize]()
							{
								const FVector2D S = ZoneSize();
								const FVector2D M = Weak.IsValid() ? Weak->ZoneMarker() : FVector2D(0.5, 0.5);
								return FMargin(S.X * M.X - 11.f, S.Y * M.Y - 11.f, 0, 0);
							}))
							[ Marker(LOCTEXT("Du", "Du")) ]
							// Questziel als Portal auf der Gebietskarte (P2-49)
							+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top)
							.Padding(TAttribute<FMargin>::CreateLambda([Weak, ZoneSize]()
							{
								const FVector2D S = ZoneSize();
								FVector Goal;
								const UPortalisQuestUiSubsystem* Q = Weak.IsValid() && Weak->GetWorld() ? Weak->GetWorld()->GetSubsystem<UPortalisQuestUiSubsystem>() : nullptr;
								const FVector2D M = Q && Q->GetFocusTarget(Goal) ? Weak->ZoneUV(Goal) : FVector2D(0.5, 0.5);
								return FMargin(S.X * M.X - 10.f, S.Y * M.Y - 10.f, 0, 0);
							}))
							[
								SNew(SBox)
								.Visibility_Lambda([Weak]() { FVector G; const UPortalisQuestUiSubsystem* Q = Weak.IsValid() && Weak->GetWorld() ? Weak->GetWorld()->GetSubsystem<UPortalisQuestUiSubsystem>() : nullptr; return Q && Q->GetFocusTarget(G) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
								[ SNew(SPortalisQuestPortal).Radius(10.f) ]
							]
						]
					]
				]
			]
		];
}

// Taschen (Taste B oder I): 4 × 4 Plätze, Rahmen in der Farbe der Qualität, Anzahl unten rechts, Tooltip mit Beschreibung
TSharedRef<SWidget> UPortalisHUDSubsystem::MakeBagWindow()
{
	SAssignNew(BagGrid, SUniformGridPanel).SlotPadding(FMargin(3.f));
	if (UGameInstance* GI = GetWorld()->GetGameInstance())
	{
		if (UPortalisInventorySubsystem* Inv = GI->GetSubsystem<UPortalisInventorySubsystem>())
		{
			Inv->OnChanged.Remove(BagHandle);
			BagHandle = Inv->OnChanged.AddUObject(this, &UPortalisHUDSubsystem::RebuildBag);
		}
	}
	RebuildBag();
	return SNew(SBorder)
		.Visibility_Lambda([]() { return UPortalisInventorySubsystem::IsOpen() ? EVisibility::Visible : EVisibility::Collapsed; })
		.BorderImage(Round(PanelFill, 8.f, PanelEdge, 2.f))
		.Padding(10.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(2, 0, 2, 8)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[ SNew(STextBlock).Font(Font(14)).ColorAndOpacity(TextGold).Text(LOCTEXT("Taschen", "Taschen")) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[ SNew(STextBlock).Font(Font(10, false)).ColorAndOpacity(TextLight).Text(LOCTEXT("TaschenHilfe", "B: schließen")) ]
			]
			+ SVerticalBox::Slot().AutoHeight()[ BagGrid.ToSharedRef() ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0, 8, 2, 0)
			[
				SNew(STextBlock).Font(Font(12)).ColorAndOpacity(TextGold)
				.Text_Lambda([Weak = TWeakObjectPtr<UPortalisHUDSubsystem>(this)]()
				{
					UGameInstance* G = Weak.IsValid() && Weak->GetWorld() ? Weak->GetWorld()->GetGameInstance() : nullptr;
					UPortalisInventorySubsystem* I = G ? G->GetSubsystem<UPortalisInventorySubsystem>() : nullptr;
					return I ? FText::FromString(UPortalisInventorySubsystem::FormatMoney(I->GetMoney())) : FText::GetEmpty();
				})
			]
		];
}

void UPortalisHUDSubsystem::RebuildBag()
{
	if (!BagGrid.IsValid())
	{
		return;
	}
	BagGrid->ClearChildren();
	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	UPortalisInventorySubsystem* Inv = GI ? GI->GetSubsystem<UPortalisInventorySubsystem>() : nullptr;
	if (!Inv)
	{
		return;
	}
	const TArray<FPortalisItemStack>& Slots = Inv->GetSlots();
	for (int32 i = 0; i < Slots.Num(); ++i)
	{
		const FPortalisItemStack& S = Slots[i];
		TSharedRef<SWidget> Content = SNullWidget::NullWidget;
		FLinearColor Edge(0.3f, 0.26f, 0.2f, 0.9f);
		FText Tip;
		if (!S.Id.IsNone())
		{
			const FPortalisItemDef& D = Inv->GetItem(S.Id);
			Edge = D.QualityColor();
			// Kurzname: Anfangsbuchstaben der ersten zwei Wörter (bis es Symbole für Gegenstände gibt)
			TArray<FString> Words;
			D.Name.ToString().ParseIntoArray(Words, TEXT(" "));
			Words.RemoveAll([](const FString& W) { return W.IsEmpty() || !FChar::IsAlpha(W[0]); });   // „(Splitter)“ usw. überspringen
			FString Short;
			for (int32 w = 0; w < Words.Num() && Short.Len() < 2; ++w) { Short += Words[w].Left(Words.Num() == 1 ? 2 : 1); }
			Tip = D.Tooltip(PortalisCharacters::LevelOf(PortalisCharacters::Active().Id));
			const FSlateBrush* Icon = Inv->IconBrush(D);
			Content = SNew(SOverlay)
				+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Fill)
				[
					Icon ? StaticCastSharedRef<SWidget>(SNew(SImage).Image(Icon))
						: StaticCastSharedRef<SWidget>(SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)[ SNew(STextBlock).Font(Font(15)).ColorAndOpacity(Edge).Text(FText::FromString(Short)) ])
				]
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 3, 1)
				[ SNew(STextBlock).Font(Font(11)).ColorAndOpacity(TextLight).Text(S.Count > 1 ? FText::AsNumber(S.Count) : FText::GetEmpty()) ];
		}
		BagGrid->AddSlot(i % 4, i / 4)
		[
			SNew(SBox).WidthOverride(52.f).HeightOverride(52.f).ToolTipText(Tip)
			[
				SNew(SBorder).BorderImage(Round(FLinearColor(0.157f, 0.122f, 0.086f, 0.92f), 5.f, Edge, S.Id.IsNone() ? 1.f : 2.f)).Padding(2.f)
				.OnMouseButtonDown_Lambda([Weak = TWeakObjectPtr<UPortalisHUDSubsystem>(this), i](const FGeometry&, const FPointerEvent& E)
				{
					// Rechtsklick: Ausrüstung anlegen (wie in MMOs üblich)
					if (E.GetEffectingButton() != EKeys::RightMouseButton || !Weak.IsValid()) { return FReply::Unhandled(); }
					UGameInstance* G = Weak->GetWorld() ? Weak->GetWorld()->GetGameInstance() : nullptr;
					UPortalisInventorySubsystem* I = G ? G->GetSubsystem<UPortalisInventorySubsystem>() : nullptr;
					FText Error;
					if (I && UPortalisWindowsSubsystem::IsVendorOpen())
					{
						I->SellFromBag(i, Error);   // beim Händler: verkaufen statt anlegen
					}
					else if (I && !I->EquipFromBag(i, Error)) {}
					if (!Error.IsEmpty())
					{
						UPortalisCombatSubsystem* C = Combat(Weak);
						if (C && C->GetPlayerUnit()) { Weak->AddFloatingText(C->GetPlayerUnit(), Error.ToString(), FLinearColor(1.f, 0.4f, 0.3f)); }
					}
					return FReply::Handled();
				})
				[ Content ]
			]
		];
	}
}

void UPortalisHUDSubsystem::SetGroup(const TArray<UPortalisUnitComponent*>& Members)
{
	GGroup.Reset();
	for (UPortalisUnitComponent* M : Members) { GGroup.Add(M); }
	++GGroupVersion;
}

const TArray<TWeakObjectPtr<UPortalisUnitComponent>>& UPortalisHUDSubsystem::GetGroup()
{
	return GGroup;
}

UPortalisUnitComponent* UPortalisHUDSubsystem::GetMouseOverUnit()
{
	return GMouseOver.Get();
}

void UPortalisHUDSubsystem::RebuildGroup()
{
	if (!GroupHolder.IsValid())
	{
		return;
	}
	GroupBuilt = GGroupVersion;
	TWeakObjectPtr<UPortalisHUDSubsystem> Weak(this);
	UPortalisCombatSubsystem* Cmb = GetWorld() ? GetWorld()->GetSubsystem<UPortalisCombatSubsystem>() : nullptr;
	GBuiltSolo = SoloHealerFrame(Cmb);
	TArray<TWeakObjectPtr<UPortalisUnitComponent>> Members = GGroup;
	if (GBuiltSolo) { Members.Add(Cmb->GetPlayerUnit()); }   // Heiler ohne Gruppe: sich selbst per Klickzauber heilen
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	for (const TWeakObjectPtr<UPortalisUnitComponent>& WU : Members)
	{
		TSharedPtr<SBorder> RowPtr;
		Box->AddSlot().AutoHeight().Padding(0, 2)
		[
			// Klickzauber (Thomas, 01.12.): Mausknopf + Umschalt/Strg wirkt den zugewiesenen Zauber auf dieses Mitglied,
			// Linksklick ohne Zuweisung wählt es als Ziel. Zuweisen im Fenster „Klickzauber“ (Esc-Menü, portalis.Klickzauber).
			SAssignNew(RowPtr, SBorder).BorderImage(FCoreStyle::Get().GetBrush("NoBorder")).Padding(0.f)
			.OnMouseButtonDown_Lambda([Weak, WU](const FGeometry&, const FPointerEvent& E)
			{
				if (UPortalisCombatSubsystem* C = Combat(Weak); C && WU.IsValid())
				{
					C->HandleUnitClick(WU.Get(), E.GetEffectingButton(), E.IsShiftDown(), E.IsControlDown());
				}
				return FReply::Handled();
			})
			.OnMouseMove_Lambda([WU](const FGeometry&, const FPointerEvent&) { GMouseOver = WU; return FReply::Unhandled(); })
			[
				SNew(SBorder)
				.BorderImage_Lambda([Weak, WU]()
				{
					UPortalisCombatSubsystem* C = Combat(Weak);
					const bool bTarget = C && WU.IsValid() && C->GetTarget() == WU.Get();
					return Round(PanelFill, 5.f, bTarget ? TextGold : (GMouseOver == WU ? FLinearColor(0.8f, 0.8f, 0.8f) : PanelEdge), bTarget ? 2.f : 1.f);
				})
				.Padding(4.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SPortalisBar).Width(170.f).Height(18.f).FontSize(9)
						.Fraction_Lambda([WU]() { return WU.IsValid() ? WU->Health / FMath::Max(WU->MaxHealth, 1.f) : 0.f; })
						.Color_Lambda([WU]() { return WU.IsValid() && WU->IsAlive() ? HealthGreen : FLinearColor(0.3f, 0.3f, 0.3f); })
						.Text_Lambda([WU]()
						{
							if (!WU.IsValid()) { return FString(); }
							const float Missing = WU->MaxHealth - WU->Health;
							// Heilungsanzeige: fehlendes Leben statt Vollwert, wie bei Heilern üblich
							return Missing >= 1.f ? FString::Printf(TEXT("%s   -%.0f"), *WU->DisplayName.ToString(), Missing) : WU->DisplayName.ToString();
						})
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0, 1, 0, 0)
					[
						SNew(SPortalisBar).Width(170.f).Height(5.f).FontSize(1)
						.Fraction_Lambda([WU]() { return WU.IsValid() && WU->MaxResource > 0.f ? WU->Resource / WU->MaxResource : 0.f; })
						.Color(FLinearColor(0.2f, 0.4f, 0.95f))
						.Text_Lambda([]() { return FString(); })
					]
				]
			]
		];
		RowPtr->SetOnMouseLeave(FSimpleNoReplyPointerEventHandler::CreateLambda([WU](const FPointerEvent&) { if (GMouseOver == WU) { GMouseOver = nullptr; } }));
	}
	GroupHolder->SetContent(Box);
}

bool UPortalisHUDSubsystem::QuestOffset(FVector2D& OutMeters, bool& bOutEdge) const
{
	UWorld* World = GetWorld();
	const UPortalisQuestUiSubsystem* Ui = World ? World->GetSubsystem<UPortalisQuestUiSubsystem>() : nullptr;
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	const APawn* P = PC ? PC->GetPawn() : nullptr;
	FVector Target;
	if (!Ui || !P || !Ui->GetFocusTarget(Target))
	{
		return false;
	}
	// Karte: Norden oben, +X nach links, +Y nach oben (wie ZoneMarker) → Bildschirm: (−dX, −dY)
	const FVector D = (Target - P->GetActorLocation()) / 100.0;
	OutMeters = FVector2D(-D.X, -D.Y);
	bOutEdge = OutMeters.Size() > 130.f;
	return true;
}

TSharedRef<SWidget> UPortalisHUDSubsystem::MakeMinimap()
{
	TWeakObjectPtr<UPortalisHUDSubsystem> Weak(this);
	constexpr float Size = 210.f;
	constexpr float MetersShown = 260.f;   // Ausschnitt um die Figur
	const FSlateBrush* Ring = FrameBrush(TEXT("portalring_minikarte"), Size);
	// Der Ring lässt innen einen Kreis frei (Radius 405/1024 der Bildbreite); die Karte liegt als Quadrat dahinter, die Platte verdeckt die Ecken
	const float Inner = Size * 2.f * 405.f / 1024.f;
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox).WidthOverride(Size).HeightOverride(Size)
			[
				SNew(SOverlay)
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(Inner).HeightOverride(Inner)
					[
						SNew(SImage).Image_Lambda([Weak, MetersShown]() -> const FSlateBrush*
						{
							if (!Weak.IsValid() || !Weak->ZoneTexture) { return nullptr; }
							if (!Weak->MiniBrush.IsValid())
							{
								Weak->MiniBrush = MakeShared<FSlateBrush>();
								Weak->MiniBrush->SetResourceObject(Weak->ZoneTexture);
								Weak->MiniBrush->ImageSize = FVector2D(256, 256);
							}
							const FVector2D M = Weak->ZoneMarker();
							const float Half = 0.5f * MetersShown * Weak->ZonePixelsPerMeter / FMath::Max(Weak->ZoneImageSize, 1.0);
							Weak->MiniBrush->SetUVRegion(FBox2f(FVector2f(M.X - Half, M.Y - Half), FVector2f(M.X + Half, M.Y + Half)));
							return Weak->MiniBrush.Get();
						})
					]
				]
				// Pfeil der Figur in der Mitte, gedreht nach der Blickrichtung (Karte: Norden oben, +X nach links)
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(STextBlock).Font(Font(16)).ColorAndOpacity(FLinearColor(1.f, 0.9f, 0.3f)).Text(FText::FromString(TEXT("▲")))
					.RenderTransformPivot(FVector2D(0.5f, 0.5f))
					.RenderTransform_Lambda([Weak]() -> TOptional<FSlateRenderTransform>
					{
						const APlayerController* PC = Weak.IsValid() && Weak->GetWorld() ? Weak->GetWorld()->GetFirstPlayerController() : nullptr;
						const APawn* P = PC ? PC->GetPawn() : nullptr;
						const float Yaw = FMath::DegreesToRadians(P ? P->GetActorRotation().Yaw : 90.f);
						return FSlateRenderTransform(FQuat2D(FMath::Atan2(-FMath::Cos(Yaw), FMath::Sin(Yaw))));
					})
				]
				// Ziel der aktiven Quest (Thomas, 01.12.): Raute auf der Karte bzw. am Rand, dazu ein kleiner Pfeil am Charakter
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(14.f).HeightOverride(14.f)
					.Visibility_Lambda([Weak]() { FVector2D O; bool bEdge; return Weak.IsValid() && Weak->QuestOffset(O, bEdge) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
					.RenderTransform_Lambda([Weak, Inner, MetersShown]() -> TOptional<FSlateRenderTransform>
					{
						FVector2D O; bool bEdge = false;
						if (!Weak.IsValid() || !Weak->QuestOffset(O, bEdge)) { return TOptional<FSlateRenderTransform>(); }
						FVector2D Px = O * (Inner / MetersShown);
						const float Max = Inner * 0.5f - 9.f;
						if (Px.Size() > Max) { Px = Px.GetSafeNormal() * Max; }
						return FSlateRenderTransform(Px);
					})
					[
						SNew(SPortalisQuestPortal).Radius(7.f)   // P2-49: kleines Portal statt Raute
					]
				]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(STextBlock).Font(Font(10)).ColorAndOpacity(FLinearColor(1.f, 0.82f, 0.2f)).Text(FText::FromString(TEXT("▲")))
					.Visibility_Lambda([Weak]() { FVector2D O; bool bEdge; return Weak.IsValid() && Weak->QuestOffset(O, bEdge) && O.Size() > 12.f ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
					.RenderTransformPivot(FVector2D(0.5f, 0.5f))
					.RenderTransform_Lambda([Weak]() -> TOptional<FSlateRenderTransform>
					{
						FVector2D O; bool bEdge = false;
						if (!Weak.IsValid() || !Weak->QuestOffset(O, bEdge)) { return TOptional<FSlateRenderTransform>(); }
						const FVector2D Dir = O.GetSafeNormal();
						// ▲ zeigt nach oben; im Uhrzeigersinn drehen bis zur Richtung des Ziels, 22 px vom Charakter weg
						return FSlateRenderTransform(FQuat2D(FMath::Atan2(Dir.X, -Dir.Y)), Dir * 22.f);
					})
				]
				+ SOverlay::Slot()[ Ring ? StaticCastSharedRef<SWidget>(SNew(SImage).Image(Ring)) : SNullWidget::NullWidget ]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 2, 0, 0)
		[
			SNew(STextBlock).Font(TitleFont(13)).ColorAndOpacity(TextGold)
			.Text_Lambda([Weak]()
			{
				const FString Map = Weak.IsValid() && Weak->GetWorld() ? Weak->GetWorld()->GetMapName() : FString();
				const FPortalisZoneInfo* Z = FindZone(Map);
				return Z ? FText::FromString(Z->Title) : FText::GetEmpty();
			})
		];
}

void UPortalisHUDSubsystem::Build()
{
	TWeakObjectPtr<UPortalisHUDSubsystem> Weak(this);
	SAssignNew(Canvas, SCanvas);
	SAssignNew(ActionBarHolder, SBox);
	RebuildActionBar();

	auto AddFrame = [this, Weak](FName Id, const FText& Title, bool bInteractive, TAttribute<bool> ShowInGame, TSharedRef<SWidget> Content)
	{
		TSharedRef<SPortalisFrame> Frame = SNew(SPortalisFrame, this).Id(Id).Title(Title).Interactive(bInteractive).ShowInGame(ShowInGame)[Content];
		TWeakPtr<SPortalisFrame> WF = Frame;
		Canvas->AddSlot()
			.Position(TAttribute<FVector2D>::CreateLambda([Weak, Id, WF]()
			{
				if (!Weak.IsValid() || !WF.IsValid())
				{
					return FVector2D::ZeroVector;
				}
				const FVector2D Size = WF.Pin()->GetDesiredSize();
				return Weak->Layout(Id).Center * Weak->CanvasSize() - Size * 0.5;
			}))
			.Size(TAttribute<FVector2D>::CreateLambda([WF]() { return WF.IsValid() ? WF.Pin()->GetDesiredSize() : FVector2D::ZeroVector; }))
			[ Frame ];
	};
	AddFrame(IdActionBar, LOCTEXT("TitelLeiste", "Aktionsleiste – Rechtsklick: Form"), true, true, ActionBarHolder.ToSharedRef());
	AddFrame(IdPlayer, LOCTEXT("TitelSpieler", "Spieler"), false, true, MakeUnitFrame(Weak, false));
	AddFrame(IdXp, LOCTEXT("TitelEP", "Erfahrung"), false, true,
		SNew(SBorder)
		.BorderImage(Round(PanelFill, 5.f, PanelEdge, 1.f))
		.Padding(3.f)
		[
			SNew(SPortalisBar).Width(588.f).Height(13.f).FontSize(8)
			.Fraction_Lambda([Weak]() { UPortalisCombatSubsystem* C = Combat(Weak); return C && C->GetXpToNext() > 0 ? float(C->GetXp()) / C->GetXpToNext() : 1.f; })
			.Color(FLinearColor(0.45f, 0.2f, 0.75f))
			.Text_Lambda([Weak]()
			{
				UPortalisCombatSubsystem* C = Combat(Weak);
				if (!C) { return FString(); }
				return C->GetXpToNext() > 0
					? FString::Printf(TEXT("Stufe %d  ·  %d / %d EP"), C->GetPlayerLevel(), C->GetXp(), C->GetXpToNext())
					: FString::Printf(TEXT("Stufe %d  ·  Höchststufe"), C->GetPlayerLevel());
			})
		]);
	AddFrame(IdTarget, LOCTEXT("TitelZiel", "Ziel"), false,
		TAttribute<bool>::CreateLambda([Weak]() { UPortalisCombatSubsystem* C = Combat(Weak); return C && C->GetTarget() != nullptr; }),
		MakeUnitFrame(Weak, true));
	SAssignNew(GroupHolder, SBox);
	RebuildGroup();
	AddFrame(IdMinimap, LOCTEXT("TitelMinikarte", "Minikarte"), false, true, MakeMinimap());
	AddFrame(IdGroup, LOCTEXT("TitelGruppe", "Gruppe"), true,
		TAttribute<bool>::CreateLambda([]() { return GGroup.Num() > 0 || GBuiltSolo; }),
		GroupHolder.ToSharedRef());

	Root = SNew(SOverlay)
		.Visibility(EVisibility::SelfHitTestInvisible)
		+ SOverlay::Slot()
		[ SNew(SPortalisWorldLayer, this).Visibility(EVisibility::HitTestInvisible) ]
		+ SOverlay::Slot()
		[ Canvas.ToSharedRef() ]
		// Große Einblendung (Stufenaufstieg, Tod)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 230, 0, 0)
		[
			SNew(STextBlock).Font(Font(34)).Visibility(EVisibility::HitTestInvisible)
			.Text_Lambda([Weak]() { UPortalisCombatSubsystem* C = Combat(Weak); return C ? C->GetBannerText() : FText::GetEmpty(); })
			.ColorAndOpacity_Lambda([Weak]()
			{
				UPortalisCombatSubsystem* C = Combat(Weak);
				return FSlateColor(FLinearColor(1.f, 0.85f, 0.4f, C ? C->GetBannerAlpha() : 0.f));
			})
		]
		// Fehlermeldungen oben in der Mitte
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 140, 0, 0)
		[
			SNew(STextBlock).Font(Font(18)).Visibility(EVisibility::HitTestInvisible)
			.Text_Lambda([Weak]() { UPortalisCombatSubsystem* C = Combat(Weak); return C ? C->GetErrorText() : FText::GetEmpty(); })
			.ColorAndOpacity_Lambda([Weak]()
			{
				UPortalisCombatSubsystem* C = Combat(Weak);
				return FSlateColor(FLinearColor(1.f, 0.22f, 0.15f, C ? C->GetErrorAlpha() : 0.f));
			})
		]
		// Zauberleiste (Glutrufer): über der Aktionsleiste, nur während eines Zaubers
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0, 0, 0, 215)
		[
			SNew(SBorder)
			.Visibility_Lambda([Weak]() { UPortalisCombatSubsystem* C = Combat(Weak); return C && C->GetCastProgress() >= 0.f ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			.BorderImage(Round(PanelFill, 6.f, PanelEdge, 1.5f))
			.Padding(4.f)
			[
				SNew(SPortalisBar).Width(320.f).Height(20.f).FontSize(10)
				.Fraction_Lambda([Weak]() { UPortalisCombatSubsystem* C = Combat(Weak); return C ? FMath::Max(0.f, C->GetCastProgress()) : 0.f; })
				.Color(FLinearColor(1.f, 0.5f, 0.1f))
				.Text_Lambda([Weak]() { UPortalisCombatSubsystem* C = Combat(Weak); return C ? C->GetCastName().ToString() : FString(); })
			]
		]
		// Atemluft unter Wasser (Thomas 05.12.): oben in der Mitte, nur solange die Luft nicht voll ist
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 190, 0, 0)
		[
			SNew(SBorder)
			.Visibility_Lambda([Weak]() { UPortalisWaterSubsystem* W = Water(Weak); return W && W->GetBreath() < 0.999f ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			.BorderImage(Round(PanelFill, 6.f, PanelEdge, 1.5f))
			.Padding(4.f)
			[
				SNew(SPortalisBar).Width(300.f).Height(18.f).FontSize(10)
				.Fraction_Lambda([Weak]() { UPortalisWaterSubsystem* W = Water(Weak); return W ? W->GetBreath() : 1.f; })
				.Color(FLinearColor(0.2f, 0.6f, 1.f))
				.Text_Lambda([Weak]()
				{
					UPortalisWaterSubsystem* W = Water(Weak);
					if (W && W->IsDrowning())
					{
						return LOCTEXT("Ertrinken", "Du ertrinkst! Schnell nach oben!").ToString();
					}
					const int32 Sec = W ? FMath::CeilToInt(W->GetBreath() * UPortalisWaterSubsystem::BreathSeconds) : 0;
					return FText::Format(LOCTEXT("Atem", "Atem: {0} s"), FText::AsNumber(Sec)).ToString();
				})
			]
		]
		// Weltkarte (M)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[ MakeMapWindow() ]
		// Taschen (B)
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0, 0, 40, 150)
		[ MakeBagWindow() ]
		// Leiste für den Bearbeitungsmodus
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 24, 0, 0)
		[
			SNew(SBorder)
			.Visibility_Lambda([]() { return UPortalisHUDSubsystem::IsEditing() ? EVisibility::Visible : EVisibility::Collapsed; })
			.BorderImage(Round(PanelFill, 8.f, PanelEdge, 2.f))
			.Padding(FMargin(16, 10))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 16, 0)
				[
					SNew(STextBlock).Font(Font(12, false)).ColorAndOpacity(TextLight)
					.Text(LOCTEXT("Hilfe", "Oberfläche anpassen:  Fenster ziehen = verschieben  ·  Mausrad = Größe  ·  Rechtsklick auf die Leiste = Form (1×10, 2×5, 5×2, 10×1)"))
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(4, 0)
				[
					SNew(SButton).OnClicked_Lambda([Weak]() { if (Weak.IsValid()) { Weak->ResetLayout(); } return FReply::Handled(); })
					[ SNew(STextBlock).Text(LOCTEXT("Zuruecksetzen", "Zurücksetzen")) ]
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(4, 0)
				[
					SNew(SButton).OnClicked_Lambda([Weak]() { if (Weak.IsValid()) { Weak->SetEditing(false); } return FReply::Handled(); })
					[ SNew(STextBlock).Text(LOCTEXT("Fertig", "Fertig")) ]
				]
			]
		];
	GetWorld()->GetGameViewport()->AddViewportWidgetContent(Root.ToSharedRef(), 10);
	UE_LOG(LogPortalis, Display, TEXT("Spieloberfläche aufgebaut"));
}

#undef LOCTEXT_NAMESPACE
