#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PortalisStyle.generated.h"

class APostProcessVolume;

/**
 * Bildstimmung je Gebiet (Thomas, 05.12.: „bunter und klarer wie ein Fantasy-MMO, aber sparsam“).
 *
 * Liest content-data/grafik/stil-<karte>.json und legt darüber eine Farbstimmung (Nachbearbeitung), hellt
 * das Himmelslicht auf und setzt einen leichten Ferndunst. Nur Optik, keine Spielregeln; kostet praktisch keine Leistung.
 * Die Karte selbst wird nicht verändert – Datei löschen oder "aktiv": false, und alles ist wie vorher.
 * Vergleichen im Spiel: portalis.Stil 0 / portalis.Stil 1. Start ohne Stil: -PortalisStilAus
 */
UCLASS()
class PORTALISGAME_API UPortalisStyleSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	void SetEnabled(bool bOn);

private:
	UPROPERTY()
	TObjectPtr<APostProcessVolume> Volume;

	float SkyBefore = -1.f;
	float SkyScale = 1.f;
	float SunScale = 1.f;
	bool bFogSpawned = false;
	bool bOn = false;
};
