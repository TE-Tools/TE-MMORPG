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

private:
	void Travel(const TCHAR* Map, bool bArriveAtGate);

	double Started = -1.0;
	bool bArmed = false;       // erst nach etwas Abstand zum Ein-/Ausgang auslösen (sonst sofort zurück)
	bool bTravelling = false;
};
