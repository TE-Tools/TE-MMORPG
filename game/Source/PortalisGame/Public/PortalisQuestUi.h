#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PortalisQuestUi.generated.h"

class SBox;
class SWidget;
class UPortalisQuestSubsystem;

/**
 * Oberfläche des Questsystems (P2-19, PC 2) – eigene Bausteine, getrennt von den Daten (PortalisQuests.h):
 *  - Gespräch: Figur ansprechen → Liste ihrer Quests („!“ verfügbar, „?“ abgeben) → Text mit „Annehmen“/„Abschließen“
 *  - Questbuch (Taste L, Mikroleiste): Liste links, Text und Ziele rechts, „Verfolgen“ und „Abbrechen“
 *  - Questverfolger rechts unter der Minikarte: verfolgte Quests mit Zielen („Schneewolf besiegt 3/6“)
 *  - prüft „erreichen“-Ziele (Orte aus den Gebietskarten-JSONs, Radius 40 m) und zeigt kurze Meldungen oben
 * Test: -PortalisQuestTest bzw. portalis.QuestTest <Schritt>, Tour-Bilder FQ1–FQ4 im Frostkamm.
 */
UCLASS()
class PORTALISGAME_API UPortalisQuestUiSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UPortalisQuestUiSubsystem, STATGROUP_Tickables); }

	/** Gespräch mit einer Figur öffnen (aus APortalisNpc beim Ansprechen). false = die Figur hat gerade keine Quest. */
	bool OpenTalk(FName Npc, const FText& NpcName);
	void CloseTalk();
	static bool IsBookOpen() { return bBookOpen; }
	static void SetBookOpen(bool b) { bBookOpen = b; }
	/** Für Esc (PortalisSettingsMenu.cpp): schließt Gespräch oder Questbuch; true, wenn eines offen war. */
	static bool CloseAny();
	/** Spielerstufe für die Angebote (aus dem Kampfsystem). */
	int32 PlayerLevel() const;

	/**
	 * Aktive Quest (Thomas, 01.12.: „rechts nur eine aktiv machen können“, Ziel auf der Minikarte mit Pfeil am Charakter):
	 * Klick im Verfolger macht eine Quest aktiv, immer nur eine. Ohne Wahl gilt die erste verfolgte Quest.
	 * Zielpunkt: nächstes offenes Ziel (Ort, Figur, nächster lebender Gegner der Art) bzw. die Abgabe-Figur, wenn fertig.
	 */
	FName GetFocusQuest() const;
	void SetFocus(FName Quest);
	/** Weltposition des Ziels der aktiven Quest; false = keins auf dieser Karte (z. B. sammeln, andere Zone). */
	bool GetFocusTarget(FVector& Out) const { Out = FocusWorld; return bHasFocusTarget; }

	/** Test-Schritte für die Tour (portalis.QuestTest). */
	void RunTest(int32 Step);

private:
	UPortalisQuestSubsystem* Quests() const;
	TSharedRef<SWidget> BuildTracker();
	TSharedRef<SWidget> BuildBook();
	TSharedRef<SWidget> BuildTalk();
	void RebuildAll();
	void RebuildTracker();
	void RebuildBook();
	void RebuildTalk();
	void CheckPlaces();
	void LoadPlaces();
	void Toast(const FText& Text);
	void UpdateFocusTarget();

	static bool bBookOpen;
	static bool bTalkOpen;
	TSharedPtr<SWidget> Root;
	TSharedPtr<SBox> TrackerBox, BookList, BookDetail, TalkBody;
	FName TalkNpc, TalkQuest, BookQuest;
	FText TalkNpcName;
	FDelegateHandle ChangedHandle;
	double NextPlaceCheck = 0.0;
	TArray<FName> Zones;                                 // Zonen-Kennungen dieser Karte (z. B. frostkamm, velmhir)
	struct FPlace { FName Zone; FString Name; FVector2D Meters; float Radius = 40.f; };
	TArray<FPlace> Places;
	FName FocusQuest;
	FVector FocusWorld = FVector::ZeroVector;
	bool bHasFocusTarget = false;
	double NextFocusUpdate = 0.0;
	FText ToastText;
	double ToastUntil = 0.0;
};
