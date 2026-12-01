#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PortalisClimb.generated.h"

/**
 * Klettern an Ranken (Thomas, 01.12.: „vielleicht mit Hochklettern zusätzlich an Ranken“; P2-34, PC 1).
 * Ranken sind Objekte mit dem Tag „Kletterranke“ (tools/editor-scripts/welt_gruenschleier_bauen.py). Ihre Ausdehnung ergibt
 * unten/oben, ihre Blickrichtung (Yaw) zeigt zur Plattform, auf die man oben aussteigt.
 * Bedienung: vor der Ranke stehen und W drücken → hochklettern; S → hinunter; Leertaste → loslassen.
 * Oben steigt die Figur von selbst auf die Plattform, unten geht sie auf dem Boden weiter.
 */
UCLASS()
class PORTALISGAME_API UPortalisClimbSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UPortalisClimbSubsystem, STATGROUP_Tickables); }

	bool IsClimbing() const { return Current != INDEX_NONE; }

private:
	struct FVine
	{
		FVector Axis;      // Mitte der Ranke (x, y), z unten
		float Bottom = 0.f, Top = 0.f;
		FVector Inward;    // Richtung zur Plattform (waagerecht)
	};
	void Collect();
	void Stop(class ACharacter* C, bool bFall);

	TArray<FVine> Vines;
	int32 Current = INDEX_NONE;
	double NextCollect = 0.0;
};
