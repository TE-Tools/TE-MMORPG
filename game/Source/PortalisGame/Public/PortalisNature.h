#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PortalisNature.generated.h"

class UHierarchicalInstancedStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UStaticMesh;

/**
 * Naturzauber im Grünschleier (Thomas 01.12.: „viel mehr grün, Blumen richtig kitschig, kleine Feen und Schmetterlinge“).
 * Läuft nur zur Spielzeit, nichts davon liegt in der Karte:
 *  - Blumenwiesen: einige hundert Büschel bunter Blumen (fünf Blütenblätter, Mitte, Stiel), dazu vereinzelte Riesenblumen.
 *    Alles als Instanzen weniger Bauteile (Kugel, Zylinder) mit einer Farbe je Instanz → wenige Zeichenaufrufe, keine Schatten.
 *  - Schmetterlinge und Feen: ein fester Vorrat rund um die Kamera. Wer zu weit weg ist, taucht an einer Blumenwiese
 *    in der Nähe neu auf. Kosten bleiben gleich, egal wie groß die Welt ist.
 * Farbe kommt aus M_Portalis_Instanzfarbe (Werte je Instanz: Rot, Grün, Blau, Leuchten); material_natur_bauen.py legt es an.
 * Schalter: portalis.Naturzauber 0/1 (Standard 1), auf anderen Karten mit -PortalisNaturzauber.
 */
UCLASS()
class PORTALISGAME_API UPortalisNatureSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UPortalisNatureSubsystem, STATGROUP_Tickables); }
	virtual bool IsTickable() const override { return bActive; }

private:
	struct FFlyer
	{
		FVector Pos = FVector::ZeroVector;
		FVector Vel = FVector::ZeroVector;
		FVector Target = FVector::ZeroVector;
		float GroundZ = 0.f;
		float Phase = 0.f;
		float Yaw = 0.f;
		float Size = 1.f;
		float Rest = 0.f;           // Schmetterling sitzt kurz auf einer Blüte
		FLinearColor Color = FLinearColor::White;
		bool bFairy = false;
	};

	void BuildMeadows(UWorld& World);
	void AddFlower(const FVector& Ground, float Petal, float Stem, const FLinearColor& Color, bool bBig, FRandomStream& Rng);
	bool GroundAt(float X, float Y, FVector& Out, bool bLandscapeOnly) const;
	void Respawn(FFlyer& F, const FVector& Around, bool bFirst);
	FLinearColor PickColor(FRandomStream& Rng) const;
	static void SetColor(UInstancedStaticMeshComponent* C, int32 Index, const FLinearColor& Color, float Glow);

	// Sammelt Blumen-Instanzen, bevor sie auf einen Schlag an die Bauteile gehen
	struct FBatch
	{
		TArray<FTransform> Transforms;
		TArray<float> Custom;    // je Instanz 4 Werte: Rot, Grün, Blau, Leuchten
		void Add(const FTransform& T, const FLinearColor& C, float Glow) { Transforms.Add(T); Custom.Append({C.R, C.G, C.B, Glow}); }
	};
	FBatch SmallPetalBatch, SmallStemBatch, BigPetalBatch, BigStemBatch;
	void Flush(UInstancedStaticMeshComponent* C, FBatch& B);

	bool bActive = false;
	double Time = 0.0;
	FRandomStream Rand;
	FBox Bounds;
	TArray<FVector> MeadowCenters;
	TArray<FFlyer> Flyers;

	UPROPERTY() TObjectPtr<AActor> Holder;
	UPROPERTY() TObjectPtr<UMaterialInterface> Material;
	UPROPERTY() TObjectPtr<UStaticMesh> Sphere;
	UPROPERTY() TObjectPtr<UStaticMesh> Cylinder;
	// Blumen: klein (bis 60 m sichtbar) und Riesenblumen (bis 250 m)
	UPROPERTY() TObjectPtr<UHierarchicalInstancedStaticMeshComponent> SmallPetals;
	UPROPERTY() TObjectPtr<UHierarchicalInstancedStaticMeshComponent> SmallStems;
	UPROPERTY() TObjectPtr<UHierarchicalInstancedStaticMeshComponent> BigPetals;
	UPROPERTY() TObjectPtr<UHierarchicalInstancedStaticMeshComponent> BigStems;
	// Flieger: Körper und Flügel, jedes Bild neu gesetzt
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Bodies;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Wings;
};
