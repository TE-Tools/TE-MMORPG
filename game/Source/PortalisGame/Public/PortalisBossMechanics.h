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
 * Heroisch (UPortalisDungeonSubsystem::IsHeroic, Mechaniken mit „from“: „heroisch“):
 *  - Marga: Rauchtöpfe – dunkle Rauchwolken (erst Warnkreis), darin kann man kein Ziel auswählen
 *  - Brutmutter: Brutwelle – bei 50 % platzen fünf Säcke rund um sie gleichzeitig
 *  - Zollwächter: Zollschranke – eine Lichtwand teilt die Halle, die vollere Seite wird getroffen. Im Einzelspieler-
 *    Prototyp ist das immer die eigene Seite: man muss hinüberwechseln. Mit Gruppe zählt später der Server die Seiten.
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
		double NextA = 0.0, NextB = 0.0, NextC = 0.0;   // NextC: heroische Mechanik
		bool bAdds70 = false, bAdds40 = false, bWasFighting = false;
		bool bWave50 = false;                           // Brutwelle (heroisch) schon ausgelöst
	};
	/** Rauchwolke (Marga, heroisch): wer darin steht, kann kein Ziel auswählen. */
	struct FSmoke
	{
		FVector Center = FVector::ZeroVector;
		float Radius = 450.f;
		double From = 0.0, Until = 0.0;
		TWeakObjectPtr<AActor> Visual;
	};
	void Smoke(const FVector& Center, float Delay, float Duration);
	TArray<FSmoke> Smokes;
	bool bInSmoke = false;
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
