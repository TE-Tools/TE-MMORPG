#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PortalisInventory.generated.h"

/** Ein Gegenstand aus content-data/items/<id>.json (nur, was der Prototyp braucht). */
struct FPortalisItemDef
{
	FName Id;
	FText Name;
	FText Description;
	FString Quality;      // normal | gut | selten | episch
	FString Kind;         // material | quest | nahrung | ausruestung | sonstiges …
	int32 Stack = 1;
	int32 VendorPrice = 0;
	bool bValid = false;

	// Ausrüstung (Feld `equipment` in den Daten)
	FName Slot;           // kopf, hals, schultern, ruecken, brust, handgelenke, haende, taille, beine, fuesse, ring, haupthand, nebenhand, zweihand
	int32 ItemLevel = 0;
	int32 RequiredLevel = 0;
	int32 Armor = 0;
	TArray<TPair<FString, int32>> Stats;   // ausdauer, staerke, intellekt, wucht, eile, standfestigkeit, willenskraft
	FString WeaponKind;   // einhand, zweihand, stab, schild
	float DamageMin = 0.f, DamageMax = 0.f, Speed = 0.f;
	FText EffectText;
	bool IsEquipment() const { return !Slot.IsNone(); }

	FLinearColor QualityColor() const;
	FText QualityName() const;
	/** Ausführlicher Tooltip wie in MMOs: Name, Qualität, Platz, Rüstung, Schaden, Werte, Effekt, Stufe, Beschreibung, Preis. */
	FText Tooltip(int32 PlayerLevel) const;
};

/** Ein belegter Taschenplatz (Id = NAME_None: leer). */
struct FPortalisItemStack
{
	FName Id;
	int32 Count = 0;
};

/**
 * Taschen und Ausrüstung des aktiven Charakters (Prototyp ohne Server, wie Stufe/EP – Backend-Gegenstück: P2-10 `item_instances`).
 * 16 Plätze, gespeichert je Charakter in GameUserSettings.ini [Portalis.Char.<id>] Inventar=id:anzahl,…
 * Ausrüstung: 14 Plätze, gespeichert als Ausruestung=platz:id,… (Rechtsklick in den Taschen legt an, Rechtsklick am Platz legt ab).
 * Beute: Gegner würfeln beim Tod ihre `loot`-Einträge aus content-data/creatures/<art>.json (ein Wurf je Eintrag),
 * die Beute bleibt am toten Gegner liegen und wird im Beutefenster aufgehoben (PortalisWindows, Thomas 04.12.).
 * Questbeute (Feld `quest`) nur, wenn IsQuestActive sie erlaubt – das Questsystem (P2-19, PC 2) setzt die Funktion.
 * Die Werte der Ausrüstung liefert GetEquippedStats(); wirken im Kampf, sobald das Kampfsystem sie liest (PC 2).
 */
UCLASS()
class PORTALISGAME_API UPortalisInventorySubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr int32 BaseSlots = 16;

	const FPortalisItemDef& GetItem(FName Id);
	const TArray<FPortalisItemStack>& GetSlots();
	/** Legt bis zu Count Stück ab (erst auf vorhandene Stapel, dann freie Plätze); Rückgabe: wie viele hineinpassten. */
	int32 Add(FName Id, int32 Count);
	int32 CountOf(FName Id);
	bool Remove(FName Id, int32 Count);
	int32 FreeSlots();
	/** Beute einer Gegnerart würfeln und einpacken; OutGot = was tatsächlich in die Taschen kam. */
	void RollLoot(FName CreatureId, TArray<FPortalisItemStack>& OutGot, bool& bOutBagsFull);
	/** P2-48: Gegenstände aus content-data beim nächsten Zugriff neu einlesen (Spiel bleibt offen). */
	void ReloadContent() { Items.Reset(); }   // Symbole bleiben (offene Fenster zeigen darauf)
	/** Nur würfeln, nicht einpacken – die Beute bleibt am toten Gegner liegen, bis man sie aufhebt (Thomas 04.12.). */
	void RollLootList(FName CreatureId, TArray<FPortalisItemStack>& Out) const;
	/** Persönliche Beute in Dungeons und Raids: Chance, dass ein Boss überhaupt einen Gegenstand gibt (Thomas 04.12.: 30 %). */
	static constexpr float BossItemChance = 0.3f;

	// --- Ausrüstung ---
	/** Die 14 Ausrüstungsplätze in Anzeige-Reihenfolge (Kennung, Anzeigename). */
	static const TArray<TPair<FName, FText>>& EquipSlots();
	FName GetEquipped(FName EquipSlot);
	/** Gegenstand aus dem Taschenplatz anlegen; false + Grund, wenn es nicht geht. */
	bool EquipFromBag(int32 BagIndex, FText& OutError);
	/** Gegenstand (aus den Taschen) per Kennung anlegen – für Tests. */
	bool EquipItem(FName ItemId, FText& OutError);
	/** Platz leeren, Gegenstand zurück in die Taschen. */
	bool Unequip(FName EquipSlot, FText& OutError);
	/** Summe aller Werte der angelegten Ausrüstung (inkl. „ruestung“). */
	TMap<FString, int32> GetEquippedStats();

	// --- Geld (Kupfer; 100 Kupfer = 1 Silber, 100 Silber = 1 Gold) und Händler ---
	int64 GetMoney();
	void AddMoney(int64 Copper);
	bool SpendMoney(int64 Copper);
	static FString FormatMoney(int64 Copper);   // „1 G 23 S 45 K“
	/** Kaufpreis beim Händler (vierfacher Verkaufswert, mindestens 1 Kupfer). */
	static int64 BuyPrice(const FPortalisItemDef& D) { return FMath::Max<int64>(1, (int64)D.VendorPrice * 4); }

	/** Sinnbild des Gegenstands (Content/Slate/Gegenstaende/<art>.png, gezeichnet von tools/assets/gegenstand_symbole_zeichnen.py). */
	static FName IconOf(const FPortalisItemDef& D);
	const struct FSlateBrush* IconBrush(const FPortalisItemDef& D);
	/** Ganzen Stapel aus dem Taschenplatz verkaufen; Rückgabe Erlös (0 = unverkäuflich). Landet im Rückkauf. */
	int64 SellFromBag(int32 BagIndex, FText& OutError);
	bool Buy(FName ItemId, FText& OutError);
	bool BuyBack(int32 Index, FText& OutError);
	const TArray<TPair<FPortalisItemStack, int64>>& GetBuyBack() const { return BuyBackList; }

	/** Darf Questbeute für diese Quest fallen? Ohne Questsystem: nie. */
	TFunction<bool(FName QuestId)> IsQuestActive;

	FSimpleMulticastDelegate OnChanged;

	static bool IsOpen() { return bOpen; }
	static void SetOpen(bool bInOpen) { bOpen = bInOpen; }

private:
	void EnsureLoaded();
	/** Startausrüstung Stufe 1 je Skillung, einmal je Charakter (Kopf, Brust, Beine, Füße, Waffe; Tank mit Schild). */
	void GiveStarterGear();
	void Save();

	static bool bOpen;
	TMap<FName, FPortalisItemDef> Items;
	TArray<FPortalisItemStack> Slots;
	TMap<FName, FName> Equipped;   // Platz → Gegenstand
	int64 Money = 0;
	TMap<FName, TSharedPtr<struct FSlateBrush>> IconBrushes;
	UPROPERTY() TArray<TObjectPtr<class UTexture2D>> IconTextures;
	TArray<TPair<FPortalisItemStack, int64>> BuyBackList;   // zuletzt verkauft (höchstens 8, nur bis zum Neustart)
	FName LoadedFor;
};
