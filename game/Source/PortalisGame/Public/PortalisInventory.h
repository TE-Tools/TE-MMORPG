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
	FLinearColor QualityColor() const;
	FText QualityName() const;
};

/** Ein belegter Taschenplatz (Id = NAME_None: leer). */
struct FPortalisItemStack
{
	FName Id;
	int32 Count = 0;
};

/**
 * Taschen des aktiven Charakters (Prototyp ohne Server, wie Stufe/EP – Backend-Gegenstück: P2-10 `item_instances`).
 * 16 Plätze, gespeichert je Charakter in GameUserSettings.ini [Portalis.Char.<id>] Inventar=id:anzahl,…
 * Beute: Gegner würfeln beim Tod ihre `loot`-Einträge aus content-data/creatures/<art>.json (ein Wurf je Eintrag),
 * gefundene Gegenstände kommen direkt in die Taschen (wie „Automatisch plündern“ in WoW).
 * Questbeute (Feld `quest`) nur, wenn IsQuestActive sie erlaubt – das Questsystem (P2-19, PC 2) setzt die Funktion.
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

	/** Darf Questbeute für diese Quest fallen? Ohne Questsystem: nie. */
	TFunction<bool(FName QuestId)> IsQuestActive;

	FSimpleMulticastDelegate OnChanged;

	static bool IsOpen() { return bOpen; }
	static void SetOpen(bool bInOpen) { bOpen = bInOpen; }

private:
	void EnsureLoaded();
	void Save();

	static bool bOpen;
	TMap<FName, FPortalisItemDef> Items;
	TArray<FPortalisItemStack> Slots;
	FName LoadedFor;
};
