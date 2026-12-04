#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PortalisHUD.generated.h"

class SWidget;
class SCanvas;
class SBox;
class UPortalisUnitComponent;

/** Lage eines verschiebbaren Fensters: Mitte in Bildschirmanteilen (0–1), Größe, Form (z. B. Leiste 1×10 / 2×5). */
struct FPortalisFrameLayout
{
	FVector2D Center = FVector2D(0.5, 0.5);
	float Scale = 1.f;
	int32 Variant = 0;
};

/**
 * Spieloberfläche (Slate):
 *  - Aktionsleiste mit Tasten 1–0 (Abklingzeit, Kosten, Tooltip)
 *  - Spielerfenster und Zielfenster (Name, Stufe, Leben, Wut)
 *  - Namensschilder, Zielmarkierung und schwebende Kampfzahlen
 *  - Bearbeitungsmodus (Esc-Menü „Oberfläche anpassen“ oder portalis.Oberflaeche):
 *      Fenster ziehen = verschieben, Mausrad = Größe, Rechtsklick = Form der Leiste,
 *      alles wird gespeichert (GameUserSettings.ini, Abschnitt [Portalis.Oberflaeche]).
 */
UCLASS()
class PORTALISGAME_API UPortalisHUDSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	static bool IsEditing() { return bEditing; }
	// Weltkarte (Taste M, Esc schließt)
	static bool IsMapOpen() { return bMapOpen; }
	static void SetMapOpen(bool bOpen) { bMapOpen = bOpen; }
	void SetEditing(bool bOn);
	void ResetLayout();

	FPortalisFrameLayout& Layout(FName Id);
	void SaveLayout(FName Id);
	FVector2D CanvasSize() const;
	void RebuildActionBar();

	struct FCombatNumber
	{
		TWeakObjectPtr<UPortalisUnitComponent> Unit;
		FVector WorldLocation;
		float Amount = 0.f;
		bool bCritical = false;
		double Time = 0.0;
		float Drift = 0.f;
		FString Text;                 // statt Zahl (z. B. „+50 EP“)
		FLinearColor Color = FLinearColor::White;
	};
	void AddFloatingText(UPortalisUnitComponent* Unit, const FString& Text, const FLinearColor& Color);

	/**
	 * Gruppenfenster (E54, E61, Leitplanke 12): Mitglieder setzt später das Gruppensystem (Server);
	 * zum Testen: portalis.TestGruppe (Spieler + freundliche Figuren in der Nähe).
	 * Klick auf ein Mitglied = als Ziel wählen (Klickheilung), Maus darüber = Mouseover-Ziel für Heilungen.
	 */
	static void SetGroup(const TArray<UPortalisUnitComponent*>& Members);
	static const TArray<TWeakObjectPtr<UPortalisUnitComponent>>& GetGroup();
	/** Gruppenmitglied unter der Maus (Gruppenfenster) – für Mouseover-Heilung; sonst nullptr. */
	static UPortalisUnitComponent* GetMouseOverUnit();
	const TArray<FCombatNumber>& GetCombatNumbers() const { return CombatNumbers; }

private:
	void Build();
	void OnDamage(UPortalisUnitComponent* Unit, float Amount, bool bCritical);

	static bool bEditing;
	static bool bMapOpen;
	TSharedRef<SWidget> MakeMapWindow();
	// Taschen (Taste B): 16 Plätze aus UPortalisInventorySubsystem, neu aufgebaut bei jeder Änderung
	TSharedRef<SWidget> MakeBagWindow();
	void RebuildBag();
	TSharedPtr<class SUniformGridPanel> BagGrid;
	FDelegateHandle BagHandle;
	TSharedPtr<struct FSlateBrush> MapBrush;
	UPROPERTY() TObjectPtr<class UTexture2D> MapTexture;
	// Gebietskarte (P2-16): Content/Slate/Karte/<gebiet>.png + .json; Spielerpunkt live aus der Figur
	TSharedPtr<struct FSlateBrush> ZoneBrush;
	UPROPERTY() TObjectPtr<class UTexture2D> ZoneTexture;
	FVector2D ZoneCenterCm = FVector2D::ZeroVector;   // mitteWeltCm
	double ZonePixelsPerMeter = 1.0;                  // bildpunkteJeMeter
	double ZoneImageSize = 2048.0;                    // groesseBild
	bool bMapShowZone = true;                         // Gebiet (true) oder Welt
	FVector2D ZoneMarker() const;                     // Lage der Figur auf der Gebietskarte, 0..1
public:
	FVector2D ZoneUV(const FVector& WorldCm) const;   // beliebiger Weltpunkt auf der Gebietskarte, 0..1 (Questziel, P2-49)
private:
	// Minikarte im Portalring (Thomas, 01.12.: „Portale bitte mit ins UI nehmen“)
	TSharedRef<SWidget> MakeMinimap();
	/** Abstand zum Ziel der aktiven Quest in Metern, schon in Kartenrichtung (x rechts, y unten); false = kein Ziel. */
	bool QuestOffset(FVector2D& OutMeters, bool& bOutEdge) const;
	TSharedPtr<struct FSlateBrush> MiniBrush;
	TSharedPtr<SWidget> Root;
	TSharedPtr<SCanvas> Canvas;
	TSharedPtr<SBox> ActionBarHolder;
	TSharedPtr<SBox> GroupHolder;
	int32 GroupBuilt = -1;
	void RebuildGroup();
	TMap<FName, FPortalisFrameLayout> Layouts;
	TArray<FCombatNumber> CombatNumbers;
	FDelegateHandle DamageHandle;
};
