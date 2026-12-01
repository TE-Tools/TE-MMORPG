#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PortalisGather.generated.h"

/**
 * Sammelstellen für Quests (P2-43, Thomas 01.12.: „dass wir die Welt und die ersten Quests machen können“):
 * Holzstapel, Pilze usw. liegen an festen Orten. Wer eine Quest hat, die den Gegenstand braucht, hebt ihn im
 * Vorbeilaufen auf (2 m). Die Stelle wächst nach 45 s nach. Ohne passende Quest bleibt sie liegen.
 * Für Gegenstände, die kein Gegner fallen lässt (content-data/creatures → loot). Das richtige Sammeln mit Berufen
 * (content-data/gathering-nodes) kommt später.
 */
UCLASS()
class PORTALISGAME_API UPortalisGatherSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UPortalisGatherSubsystem, STATGROUP_Tickables); }
	virtual bool IsTickable() const override { return Nodes.Num() > 0; }

private:
	struct FNode
	{
		TWeakObjectPtr<AActor> Actor;
		FName Item;
		FVector Location = FVector::ZeroVector;
		double RespawnAt = 0.0;
	};
	TArray<FNode> Nodes;
	double NextCheck = 0.0;
	double NextHint = 0.0;
};
