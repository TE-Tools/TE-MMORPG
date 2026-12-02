#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PortalisPlayground.generated.h"

class USceneComponent;

/**
 * Spielplatz (Thomas 02.12.: „Spielplatz, dass man die Sachen auch nutzen kann, schaukeln“):
 * Schaukeln entstehen zur Spielzeit an TargetPoints mit Tag „Schaukel“ (Ort = Aufhängung oben, Blickrichtung = Schwungrichtung;
 * gesetzt von welt_gruenschleier_bauen.py). Sie pendeln leicht. F in der Nähe: draufsetzen und immer höher schaukeln,
 * F oder Leertaste: absteigen. Bewegung der Figur wie beim Klettern (Mover-Teleport im Flugmodus).
 */
UCLASS()
class PORTALISGAME_API UPortalisPlaygroundSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UPortalisPlaygroundSubsystem, STATGROUP_Tickables); }
	virtual bool IsTickable() const override { return Swings.Num() > 0; }

private:
	struct FSwing
	{
		TWeakObjectPtr<AActor> Actor;
		FVector Pivot = FVector::ZeroVector;
		float Yaw = 0.f;
		float Amp = 4.f;      // Ausschlag in Grad
		float Phase = 0.f;
		FVector Seat = FVector::ZeroVector;
	};
	TArray<FSwing> Swings;
	int32 Current = INDEX_NONE;
	double Time = 0.0;
};
