#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "PortalisUnit.generated.h"

class UStaticMeshComponent;
class UPortalisUnitComponent;

/** Schaden (Betrag > 0) oder Heilung (Betrag < 0) an einer Einheit – für schwebende Kampfzahlen. */
DECLARE_MULTICAST_DELEGATE_ThreeParams(FPortalisDamageEvent, UPortalisUnitComponent* /*Ziel*/, float /*Betrag*/, bool /*bKritisch*/);

/**
 * Alles, was im Kampf ein Ziel sein kann: Spieler, Monster, NPCs, Übungspuppen.
 * Hält Name, Stufe, Leben, Ressource (z. B. Wut) und Zustände (betäubt, verlangsamt).
 * Später kommt das vom Server; jetzt rechnet der Client selbst (Einzelspieler-Prototyp).
 */
UCLASS(ClassGroup = Portalis, meta = (BlueprintSpawnableComponent))
class PORTALISGAME_API UPortalisUnitComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPortalisUnitComponent();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	FText DisplayName;
	int32 Level = 1;
	float Health = 100.f;
	float MaxHealth = 100.f;
	FText ResourceName;
	float Resource = 0.f;
	float MaxResource = 0.f;          // 0 = keine Ressource
	FLinearColor ResourceColor = FLinearColor(0.75f, 0.12f, 0.08f);
	bool bHostile = false;            // angreifbar
	bool bInteractable = false;       // ansprechbar (NPC)
	bool bTrainingDummy = false;      // füllt Leben nach 8 s ohne Treffer wieder auf
	float HeightCm = 190.f;           // für Namensschild und Kampfzahlen

	double StunnedUntil = 0.0;
	double SlowedUntil = 0.0;
	double LastCombatTime = -1000.0;

	bool IsAlive() const { return Health > 0.f; }
	bool IsStunned() const;
	bool IsSlowed() const;
	bool IsInCombat() const;
	void ApplyDamage(float Amount, bool bCritical = false);
	void AddResource(float Amount);
	FVector GetHeadLocation() const;

	static UPortalisUnitComponent* Find(const AActor* Actor);
	static FPortalisDamageEvent OnDamage;
};

/** Übungspuppe: Holzpfahl mit Strohkopf, zum Ausprobieren der Fähigkeiten. */
UCLASS()
class PORTALISGAME_API APortalisTrainingDummy : public AActor
{
	GENERATED_BODY()

public:
	APortalisTrainingDummy();
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Head;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Arms;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPortalisUnitComponent> Unit;
};
