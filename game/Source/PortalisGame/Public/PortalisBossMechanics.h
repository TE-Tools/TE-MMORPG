#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PortalisBossMechanics.generated.h"

class APortalisMonster;

/**
 * Bossmechaniken (P2-44, Dungeon „Die Zollfeste“; content-data/dungeons/zollfeste.json, Schwierigkeit „normal“):
 *  - Marga Rußfinger: Staubfässer (rote Kreise, nach 2,2 s Explosion), Pfiff nach Verstärkung bei 70 % und 40 % (2 Schmuggler)
 *  - Die Brutmutter: Brutsäcke platzen (Kreis, danach 2 kleine Rissbrut), Säurestrahl (Streifen vor ihr – aus dem Weg gehen)
 *  - Der Zollwächter: Zollplatten (Bodenplatten leuchten auf und schlagen ein – auf dunkle Platten wechseln), Steinfaust (schwerer Schlag:
 *    Schildblock, Klingenwall, Kristallbarriere oder Lichtschild helfen)
 * Warnflächen aus MI_Portalis_Warnkreis (rot leuchtend). Einzelspieler-Prototyp: Schaden nach Anteil am Leben, später rechnet der Server.
 */
UCLASS()
class PORTALISGAME_API UPortalisBossMechanicsSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UPortalisBossMechanicsSubsystem, STATGROUP_Tickables); }

private:
	struct FBoss
	{
		TWeakObjectPtr<APortalisMonster> Monster;
		double NextA = 0.0, NextB = 0.0;
		bool bAdds70 = false, bAdds40 = false, bWasFighting = false;
	};
	struct FWarn
	{
		FVector Center = FVector::ZeroVector;
		FVector Size = FVector::ZeroVector;     // Kreis: Radius in X; Rechteck: Länge X, Breite Y (cm)
		float Yaw = 0.f;
		bool bRect = false;
		double FireAt = 0.0;
		float DamageShare = 0.2f;
		FText Name;
		TWeakObjectPtr<AActor> Visual;
		FName AddsType;                         // nach dem Einschlag schlüpfen hier Gegner (Brutsäcke)
		int32 AddsCount = 0;
	};
	void Circle(const FVector& Center, float RadiusCm, float Delay, float Share, const FText& Name, FName Adds = NAME_None, int32 AddsCount = 0);
	void Rect(const FVector& Start, float Yaw, float LengthCm, float WidthCm, float Delay, float Share, const FText& Name);
	void SpawnAdds(FName Type, const FVector& Where, int32 Count);
	void Say(APortalisMonster* Boss, const FText& Text);

	TArray<FBoss> Bosses;
	TArray<FWarn> Warns;
	double NextScan = 0.0;
};
