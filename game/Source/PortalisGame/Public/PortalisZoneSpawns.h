#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PortalisZoneSpawns.generated.h"

/**
 * Stellt je Gebiet (nach Kartenname) die festen Figuren auf: Portalmagier(in) und Monsterlager.
 * Falkenrast-Lager setzt weiterhin UPortalisCombatSubsystem::SpawnMonsters; hier kommen alle anderen Gebiete dazu.
 * Neue Gebiete (Frostkamm, Grünschleier – PC 2, P2-14/15): in Spawn() einen Block je Kartenname ergänzen.
 */
UCLASS()
class PORTALISGAME_API UPortalisZoneSpawnSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

private:
	void Spawn(const FVector& PlayerStart);
	FVector Ground(const FVector& Where, bool bLandscapeOnly = false) const;
	// bLandscapeOnly: auf den echten Boden, nicht auf Dächer, Plattformen oder Bäume (Stadtbewohner, P2-40)
	void Camp(FName Type, const FVector2D& CenterMeters, int32 Count, float SpreadCm, bool bLandscapeOnly = false);
	class APortalisPortalNpc* PortalNpc(const FVector& Where, float Yaw, const FText& Name, const FText& Title, const TCHAR* LookClass, bool bFireSkin,
		const FString& DestMap, const FText& DestName, const FString& Image, const FLinearColor& Rim);

	bool bDone = false;
};
