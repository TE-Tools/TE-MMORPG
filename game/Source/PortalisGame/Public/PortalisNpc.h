#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PortalisNpc.generated.h"

class UCapsuleComponent;
class USkeletalMeshComponent;
class UPortalisUnitComponent;
class UTextRenderComponent;
class APawn;

/** Aussehen der Haut über der Figur: keines (Mensch), Rhimen (Eis mit leuchtenden Silberlinien), Velthari (Rinde und Moos). */
enum class EPortalisNpcSkin : uint8 { Normal, Rhimen, Velthari, Ezhari, Nerai };   // Ezhari: Aschehaut mit Glut (PC 1); Nerai: blaue Haut mit Schuppenlinien (P2-24)

/**
 * Feste Figur in einer Stadt oder an einem Questort (Aufgabe P2-14/15, PC 2): Name und Titel aus content-data/npcs/<id>.json,
 * beim Ansprechen (Rechtsklick) sagt sie ihre Begrüßung und danach ihre Gerüchte aus content-data/dialogs/<id>.json
 * (Sprechblase über dem Kopf). Dreht sich zum Spieler, wenn er nah ist. Quests vergibt sie noch nicht – das folgt mit dem Questsystem.
 */
UCLASS()
class PORTALISGAME_API APortalisNpc : public AActor
{
	GENERATED_BODY()

public:
	APortalisNpc();
	void Setup(FName InId, const TCHAR* InLookClass, EPortalisNpcSkin InSkin);
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;
	FName GetId() const { return Id; }

	/** Stellt eine Figur an (x, y) in Metern auf den Boden (Strahl von oben), Blick nach Yaw. */
	static APortalisNpc* SpawnAt(UWorld* World, FName Id, const FVector2D& Meters, float Yaw, const TCHAR* LookClass, EPortalisNpcSkin Skin);
	// FloorMeters: Höhe des gewünschten Bodens (z. B. Plattform eines Baumhauses); die erste Fläche darunter zählt
	static APortalisNpc* SpawnAt(UWorld* World, FName Id, const FVector2D& Meters, float Yaw, const TCHAR* LookClass, EPortalisNpcSkin Skin, float FloorMeters);

	UPROPERTY(VisibleAnywhere) TObjectPtr<UCapsuleComponent> Capsule;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USkeletalMeshComponent> Driver;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPortalisUnitComponent> Unit;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> Marker;   // „!“ / „?“ über dem Kopf (Questsystem)

private:
	void LoadTexts();
	void OnInteract(UPortalisUnitComponent* Who, APawn* Player);
	void UpdateMarker();
	float MarkerTimer = 0.f;
	int32 LastMarker = -1;

	FName Id;
	const TCHAR* LookClass = nullptr;
	EPortalisNpcSkin Skin = EPortalisNpcSkin::Normal;
	TArray<FString> Lines;
	int32 NextLine = 0;
	float HomeYaw = 0.f;
	int32 SkinChecks = 0;
	UPROPERTY() TObjectPtr<AActor> Look;
	FDelegateHandle InteractHandle;
};
