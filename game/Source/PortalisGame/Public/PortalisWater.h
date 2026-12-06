#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PortalisWater.generated.h"

/**
 * Wasser in den Gebieten (Thomas 05.12.): Wasserhöhe je Karte aus content-data/grafik/wasser.json
 * (ganzes Meer oder runde Seen). Genutzt für
 *  - Atemluft: Ist der Kopf des Spielers unter Wasser, reicht die Luft 60 s (Balken „Atem“), danach ertrinkt er langsam
 *    (alle 2 s ein Teil des Lebens). Über Wasser füllt sich die Luft schnell wieder.
 *  - Schwimmende Tiere (Möwen): bleiben auf der Wasseroberfläche statt über den Grund zu laufen.
 * Hinweis: Der Ertrinkungs-Schaden wird wie andere Umgebungsschäden noch im Spiel berechnet, nicht auf dem Server.
 */
UCLASS()
class PORTALISGAME_API UPortalisWaterSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UPortalisWaterSubsystem, STATGROUP_Tickables); }

	/** Wasseroberfläche (cm) an dieser Stelle, falls dort Wasser ist. */
	bool SurfaceAt(const FVector& Pos, float& OutZ) const;
	static bool SurfaceAt(const UWorld* World, const FVector& Pos, float& OutZ);

	/** Atemluft 0..1; 1 = voll. Balken sichtbar, solange < 1. */
	float GetBreath() const { return Breath; }
	bool IsUnderwater() const { return bUnderwater; }
	bool IsDrowning() const { return bUnderwater && Breath <= 0.f; }

	static constexpr float BreathSeconds = 60.f;

private:
	struct FArea
	{
		bool bSea = false;
		FVector2D Center = FVector2D::ZeroVector;   // cm
		float Radius = 0.f;                         // cm
		float Z = 0.f;                              // cm
	};
	void Load() const;
	mutable TArray<FArea> Areas;
	mutable bool bLoaded = false;
	float Breath = 1.f;
	bool bUnderwater = false;
	bool bSwimming = false;
	double NextDrown = 0.0;
};
