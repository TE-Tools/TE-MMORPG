#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PortalisWind.generated.h"

/**
 * Wind im Windkamm (Aufgabe P2-23, PC 2): dreht alle Teile mit dem Tag „Windrad“ um ihre eigene X-Achse
 * (Flügel der Windräder auf den Dächern von Velmhir und auf der Halle der Winde). Die Weltskripte setzen den Tag
 * und machen die Teile beweglich; jedes Windrad bekommt eine leicht andere Geschwindigkeit, Böen schwanken langsam.
 */
UCLASS()
class PORTALISGAME_API UPortalisWindSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UPortalisWindSubsystem, STATGROUP_Tickables); }
	virtual bool IsTickable() const override { return Rotors.Num() > 0; }

private:
	struct FRotor
	{
		TWeakObjectPtr<AActor> Actor;
		float DegPerSecond = 60.f;
		float Phase = 0.f;
	};
	TArray<FRotor> Rotors;
	double Time = 0.0;
};
