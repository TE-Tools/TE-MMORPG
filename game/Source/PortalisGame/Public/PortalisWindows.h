#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PortalisWindows.generated.h"

class SWidget;
class SBox;
class UTexture2D;

/**
 * Fenster-Bausteine aus der Planung vom 01.12. (E54, Leitplanke 5):
 *  - Mikroleiste unten rechts: öffnet nur Fenster (Charakter C, Taschen B, Questlog L, Abenteuerführer J, Karte M, Menü Esc)
 *  - Charakterfenster (C): Volk, Klasse, Stufe, Leben/Ressource, Ausrüstungsplätze, fünf Elementarrufe (E55)
 *  - Abenteuerführer (J): Dungeons aus content-data/dungeons mit Stufen, Bossen, Mechaniken und Beute (Leitplanke 6)
 * Esc schließt zuerst diese Fenster (PortalisSettingsMenu.cpp).
 */
UCLASS()
class PORTALISGAME_API UPortalisWindowsSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	static bool IsCharacterOpen() { return bCharacterOpen; }
	static void SetCharacterOpen(bool b) { bCharacterOpen = b; }
	static bool IsGuideOpen() { return bGuideOpen; }
	/** Klickzauber-Fenster (Thomas, 01.12.: „Klickzauber pflegen“): Maustaste → Heilzauber fürs Gruppenfenster. */
	static bool IsClickCastOpen() { return bClickCastOpen; }
	static void ToggleClickCast(UWorld* World);
	static void SetGuideOpen(bool b) { bGuideOpen = b; }
	/** Schließt das oberste offene Fenster dieser Gruppe; true, wenn eines zu war. */
	static bool CloseAny();
	/**
	 * Händlerfenster: öffnet sich beim Ansprechen (Rechtsklick) einer Figur mit der Rolle „haendler“ (content-data/npcs).
	 * Kaufen per Klick, Verkaufen per Rechtsklick in den Taschen, Rückkauf. Schließt sich ab 9 m Abstand und mit Esc.
	 * Warenliste: bis die Daten Warenlisten haben (D-6), eine Grundauswahl (Proviant + einfache Ausrüstung bis Stufe 10).
	 */
	static bool IsVendorOpen() { return bVendorOpen; }
	static void CloseVendor() { bVendorOpen = false; }

	/**
	 * Beutefenster (Thomas 04.12.: „Beute aufheben statt automatisch“): öffnet sich per Rechtsklick oder F an einem
	 * goldglänzenden toten Gegner. Klick auf eine Zeile nimmt sie, „Alles nehmen“ nimmt alles. Schließt ab 6 m oder leer.
	 */
	static bool IsLootOpen() { return bLootOpen; }
	void OpenLoot(class APortalisMonster* Corpse);
	/** Alles nehmen (Taste F bei offenem Fenster, Test). */
	void TakeAllLoot();

	/** Reiter im Führer wählen (0 Dungeons, 1 Geschichte, 2 Begleiter). */
	void OpenTab(int32 Tab) { ShowTab(Tab); }

	/**
	 * Anschluss für das Questlog (P2-19, PC 2): Das Questsystem setzt diese beiden Funktionen,
	 * dann wird der L-Knopf der Mikroleiste aktiv. Taste L selbst behandelt das Questsystem.
	 *   UPortalisWindowsSubsystem::QuestLogToggle = [](){ … };  QuestLogIsOpen = [](){ return …; };
	 */
	static TFunction<void()> QuestLogToggle;
	static TFunction<bool()> QuestLogIsOpen;

	struct FChapterEntry
	{
		FString Id, Name, Summary, Act, Dungeon;
		int32 MinLevel = 0, MaxLevel = 0;
	};

	struct FDungeonEntry
	{
		FString Id;
		FString Name;
		FString Description;
		int32 MinLevel = 0, MaxLevel = 0;
		int32 GroupSize = 5;
		TArray<FString> Difficulties;
		struct FMechanic { FString Name, From, Description; bool bTelegraph = false; };
		struct FBoss { FString Name, Story; TArray<FMechanic> Mechanics; TArray<FName> Loot; };
		TArray<FBoss> Bosses;
	};

private:
	TSharedRef<SWidget> BuildMicroBar();
	TSharedRef<SWidget> BuildCharacter();
	TSharedRef<SWidget> BuildGuide();
	void LoadDungeons();
	void LoadChapters();
	void ShowDungeon(int32 Index);
	void ShowTab(int32 Tab);
	TSharedRef<SWidget> BuildDungeonTab();
	TSharedRef<SWidget> BuildStoryTab();
	TSharedRef<SWidget> BuildPetTab();

	static bool bCharacterOpen;
	static bool bVendorOpen;
	static bool bLootOpen;
	TSharedRef<SWidget> BuildLoot();
	void RebuildLoot();
	void TakeLoot(int32 Index);   // -1 = Geld
	TSharedPtr<SBox> LootBody;
	TWeakObjectPtr<class APortalisMonster> LootCorpse;
	TSharedRef<SWidget> BuildVendor();
	void RebuildVendor();
	void OnUnitInteract(class UPortalisUnitComponent* Who, class APawn* Player);
	void LoadVendorData();
	TSharedPtr<SBox> VendorBody;
	TWeakObjectPtr<class UPortalisUnitComponent> Vendor;
	int32 VendorTab = 0;
	TSet<FString> MerchantNames;          // Anzeigenamen der Figuren mit Rolle „haendler“
	TArray<FName> VendorStock;
	FDelegateHandle InteractHandle;
	static bool bGuideOpen;
	static bool bClickCastOpen;
	TSharedRef<SWidget> BuildClickCast();
	void RebuildClickCast();
	TSharedPtr<SBox> ClickCastBody;
	TSharedPtr<SWidget> Root;
	TSharedPtr<SBox> GearHolder;
	FDelegateHandle InventoryHandle;
	void RebuildGear();
	TSharedPtr<SBox> GuidePage;
	TSharedPtr<SBox> GuideTabBody;
	int32 GuideTab = 0;
	TArray<FChapterEntry> Chapters;
	TArray<FDungeonEntry> Dungeons;
	int32 GuideSelected = 0;
	UPROPERTY() TArray<TObjectPtr<UTexture2D>> Images;
	TArray<TSharedPtr<struct FSlateBrush>> Brushes;
};
