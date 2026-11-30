#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PortalisFilmSubsystem.generated.h"

class ACameraActor;

/**
 * Werbefilm/Kamerafahrt: Start mit  -PortalisFilm -benchmark -fps=30
 * Fliegt eine feste Kamerastrecke ab (Dorf aus der Luft → Spieler → Kampf → Monsterlager → Himmel),
 * löst dabei Fähigkeiten aus und speichert jedes Bild als PNG in Saved/Film/.
 * Danach setzt tools/film/film_bauen.py daraus MP4-Videos (16:9 und 9:16) zusammen.
 * Mit fester Bildrate (-benchmark -fps=30) ist jedes Bild genau 1/30 s Filmzeit – unabhängig von der Rechnerleistung.
 */
UCLASS()
class PORTALISGAME_API UPortalisFilmSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

private:
	void Shoot(float T);
	FVector Camp() const;

	TWeakObjectPtr<ACameraActor> Camera;
	double WaitTime = 0.0;
	double IdleSince = -1.0;
	bool bRolling = false;
	float FilmTime = 0.f;
	int32 Frame = 0;
	TSet<int32> FiredActions;
	FVector Anchor = FVector::ZeroVector;
	FVector CampCenter = FVector::ZeroVector;
};
