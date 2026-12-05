#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PortalisDayNightSubsystem.generated.h"

class ADirectionalLight;
class ASkyLight;

/**
 * Tagesablauf (E28): Die Sonne wandert, Schatten laufen mit, abends wird es dunkel, nachts scheint der Mond.
 * Nutzt das vorhandene Sonnenlicht der Karte (Atmosphären-Sonne). Himmel, Wolken und Nebel reagieren von selbst.
 *
 * Konsolenbefehle:
 *   portalis.Zeit 18.5          Uhrzeit setzen (Stunden, 0–24)
 *   portalis.Tageslaenge 30     Minuten Echtzeit pro Spieltag (0 = Zeit anhalten)
 * Später gibt der Server die Uhrzeit vor, damit sie für alle gleich ist.
 */
UCLASS()
class PORTALISGAME_API UPortalisDayNightSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Aktuelle Uhrzeit in Stunden (0–24). */
	UFUNCTION(BlueprintCallable, Category = "Portalis|Zeit")
	float GetTimeOfDay() const { return TimeOfDay; }

	/** Bildstimmung des Gebiets (PortalisStyle.cpp): Sonne weicher/härter, 1 = wie in der Karte. */
	float SunScale = 1.f;

	UFUNCTION(BlueprintCallable, Category = "Portalis|Zeit")
	void SetTimeOfDay(float Hours);

private:
	void Apply();

	TWeakObjectPtr<ADirectionalLight> Sun;
	TWeakObjectPtr<ADirectionalLight> Moon;
	TWeakObjectPtr<ASkyLight> SkyLight;
	float SunIntensity = 10.f;
	float TimeOfDay = 9.5f;
	float RecaptureTimer = 0.f;
	float LastCaptureTime = -100.f;
	bool bReady = false;
};
