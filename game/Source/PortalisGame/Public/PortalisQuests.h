#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PortalisQuests.generated.h"

/** Ein Ziel einer Quest (content-data/quests: objectives[]). Zielarten sind eine offene Liste (Leitplanke E54). */
struct FPortalisQuestObjective
{
	FName Type;            // toeten, sammeln, sprechen, erreichen, abgeben, herstellen, dungeon-betreten, teleportieren …
	FName Target;          // Art (toeten), Gegenstand (sammeln/abgeben), Figur (sprechen), Ort-Zone (erreichen), Rezept, Dungeon …
	FName Npc;             // abgeben: bei wem
	FString Place;         // erreichen: Ortsname
	int32 Count = 1;
};

struct FPortalisQuestDef
{
	FName Id;
	FText Name;
	FString Intro, Done;
	FName Kind, Chapter, Giver, TurnIn;
	int32 Level = 1;
	TArray<FName> Prerequisites, PrerequisitesAny, ExclusiveWith;
	TArray<FPortalisQuestObjective> Objectives;
	int32 Xp = 0, Copper = 0;
	TArray<TPair<FName, int32>> RewardItems;
};

/** Zustand einer angenommenen Quest für den aktiven Charakter. */
struct FPortalisQuestState
{
	TArray<int32> Progress;   // je Ziel (für sammeln wird live aus den Taschen gezählt)
	bool bTracked = true;
};

/**
 * Questsystem (Aufgabe P2-19, PC 2) – Daten und Zustand, unabhängig von der Oberfläche:
 *  - lädt alle Quests einmal und baut Indizes (nach Geber, Abgabe, Gegnerart, Gegenstand, Gesprächspartner),
 *    damit auch tausende Quests nie komplett durchsucht werden (Leitplanke 1, E54)
 *  - Zustand je Charakter in GameUserSettings.ini unter PortalisCharacters::Section(): Quests=… und QuestsFertig=…
 *  - Ereignisse: OnKill (Kampf), OnTalk (Figur angesprochen), OnReach (Ort erreicht), sammeln zählt die Taschen
 *  - Belohnung: EP über UPortalisCombatSubsystem::GrantXp, Gegenstände über die Taschen
 * Die Oberfläche (Angebot/Abgabe-Fenster, Questbuch auf L, Verfolger) steckt in PortalisQuestUi.cpp.
 */
UCLASS()
class PORTALISGAME_API UPortalisQuestSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	const FPortalisQuestDef* Find(FName Id) const { return Defs.Find(Id); }
	bool IsActive(FName Id) const { return Active.Contains(Id); }
	bool IsDone(FName Id) const { return Done.Contains(Id); }
	const TMap<FName, FPortalisQuestState>& GetActive() const { return Active; }

	/** Quests, die diese Figur jetzt anbietet (Voraussetzungen erfüllt, Stufe passt, nicht angenommen/erledigt). */
	TArray<const FPortalisQuestDef*> AvailableFrom(FName Npc, int32 PlayerLevel) const;
	/** Angenommene Quests, die bei dieser Figur fertig abgegeben werden können. */
	TArray<const FPortalisQuestDef*> CompletableAt(FName Npc) const;
	/** Für das Zeichen über dem Kopf: 2 = „?“ (abgeben), 1 = „!“ (verfügbar), 0 = nichts. */
	int32 MarkerFor(FName Npc, int32 PlayerLevel) const;

	/** Ziel als Satz mit echten Namen aus den Daten („Schneewolf besiegt“, „Sprich mit Brann Kaltschmied“). */
	FText Describe(const FPortalisQuestObjective& Ob) const;
	/** Anzeigename einer Figur, Gegnerart oder eines Gegenstands aus content-data. */
	FText DisplayName(FName Type, FName Id) const;

	int32 ProgressOf(FName Quest, int32 Objective) const;
	bool IsObjectiveDone(FName Quest, int32 Objective) const;
	bool IsComplete(FName Quest) const;

	bool Accept(FName Quest);
	bool Complete(FName Quest, UWorld* World);
	void Abandon(FName Quest);
	/** Nur für Tests: alle angenommenen und erledigten Quests des Charakters vergessen. */
	void ResetAll() { Active.Reset(); Done.Reset(); Changed(); }
	void SetTracked(FName Quest, bool bTracked);
	/** Höchstzahl verfolgter Quests (Einstellung, Leitplanke 1). */
	static int32 MaxTracked();

	void OnKill(FName Creature);
	void OnTalk(FName Npc);
	void OnReach(FName Zone, const FString& Place);

	/** Zustand des aktiven Charakters laden (bei Welt-Start und Charakterwechsel). */
	void LoadState();
	/** Ändert sich etwas (Fortschritt, Annahme, Abgabe), feuert dies – für Oberfläche und Zeichen über den Köpfen. */
	FSimpleMulticastDelegate OnChanged;
	/** Meldung für den Spieler (z. B. „Schneewolf 3/6“), die Oberfläche zeigt sie an. */
	TFunction<void(const FText&)> Notify;
	/** P2-48: Quest-Daten aus content-data neu einlesen, ohne das Spiel zu beenden (Fortschritt bleibt). */
	void ReloadContent()
	{
		Defs.Reset(); ByGiver.Reset(); ByTurnIn.Reset(); ByCreature.Reset(); ByTalk.Reset(); ByItem.Reset(); NameCache.Reset();
		Load();
		Changed();
	}

private:
	void Load();
	void SaveState();
	void Changed();
	bool PrerequisitesMet(const FPortalisQuestDef& Q) const;
	void Count(const TMultiMap<FName, TPair<FName, int32>>& Index, FName Key, FName Type, int32 Amount);

	TMap<FName, FPortalisQuestDef> Defs;
	TMultiMap<FName, FName> ByGiver, ByTurnIn;
	TMultiMap<FName, TPair<FName, int32>> ByCreature, ByTalk, ByItem;   // Schlüssel → (Quest, Ziel-Index)
	TMap<FName, FPortalisQuestState> Active;
	TSet<FName> Done;
	FString LoadedSection;
	mutable TMap<FName, FText> NameCache;
};
