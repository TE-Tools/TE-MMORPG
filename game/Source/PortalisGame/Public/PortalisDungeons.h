#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PortalisDungeons.generated.h"

/**
 * Eingänge und Ausgänge der Instanzen (Aufgabe P2-18, PC 2) – vorerst Einzelspieler-Prototyp:
 *  - Frostkamm: Wer in die Eingeschlossene Pforte (250, 800 m) läuft, betritt „Die Kalte Kammer“ (Karte KalteKammer).
 *  - Kalte Kammer: Das Portal in der Eingangshalle (und die Pforte hinter dem Endgegner) führt zurück; man steht dann
 *    im Frostkamm vor der Pforte statt in Velmhir.
 * Später entscheidet der Server (Gruppe, Instanz-ID, Sperre); hier nur der Weg hinein und hinaus.
 */
UCLASS()
class PORTALISGAME_API UPortalisDungeonSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual void Deinitialize() override;

	/**
	 * Schwierigkeit der Instanz (content-data/dungeons: difficulties). Am Tor fragt ein kleines Fenster „Normal / Heroisch“,
	 * die Wahl gilt für den nächsten Besuch. Heroisch: Gegner +60 % Leben, +35 % Schaden, zusätzliche Bossmechaniken
	 * (Feld „from“: „heroisch“) und Beute aus loot.heroisch. Später entscheidet der Server.
	 */
	static bool IsHeroic(const UWorld* World);
	static FName GetDifficulty() { return Difficulty; }
	static constexpr float HeroicHealth = 1.6f;
	static constexpr float HeroicDamage = 1.35f;
	/** Kennung des Dungeons (content-data/dungeons) dieser Karte, sonst NAME_None. */
	static FName DungeonIdOf(const UWorld* World);

private:
	void Travel(const TCHAR* Map, bool bArriveAtGate);
	void ShowChoice(const TCHAR* Inside, const FString& DungeonName);
	void CloseChoice();

	static FName Difficulty;
	TSharedPtr<class SWidget> ChoiceWidget;
	FString ChoiceFor;          // Karte, für die das Fenster gerade offen ist
	FString ChoiceDeclined;     // abgebrochen: erst nach Weggehen wieder fragen

	double Started = -1.0;
	bool bArmed = false;       // erst nach etwas Abstand zum Ein-/Ausgang auslösen (sonst sofort zurück)
	bool bTravelling = false;
};
