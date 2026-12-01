#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "PortalisUnit.generated.h"

class UStaticMeshComponent;
class UCapsuleComponent;
class USkeletalMeshComponent;
class UAnimSequenceBase;
class UPortalisUnitComponent;
class APawn;

/** Schaden (Betrag > 0) oder Heilung (Betrag < 0) an einer Einheit – für schwebende Kampfzahlen. */
DECLARE_MULTICAST_DELEGATE_ThreeParams(FPortalisDamageEvent, UPortalisUnitComponent* /*Ziel*/, float /*Betrag*/, bool /*bKritisch*/);
/** Spieler spricht eine Einheit an (Rechtsklick auf einen NPC in Reichweite). */
DECLARE_MULTICAST_DELEGATE_TwoParams(FPortalisInteractEvent, UPortalisUnitComponent* /*NPC*/, APawn* /*Spieler*/);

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
	bool bResourceRegenerates = false; // true = Mana (füllt sich auf), false = Wut (sinkt außerhalb des Kampfes)
	FLinearColor ResourceColor = FLinearColor(0.75f, 0.12f, 0.08f);
	bool bHostile = false;            // angreifbar
	bool bInteractable = false;       // ansprechbar (NPC)
	bool bTrainingDummy = false;      // füllt Leben nach 8 s ohne Treffer wieder auf
	float HeightCm = 190.f;           // für Namensschild und Kampfzahlen

	double StunnedUntil = 0.0;
	float Absorb = 0.f;               // Schild (Lichtschild): fängt so viel Schaden ab
	double AbsorbUntil = 0.0;
	double SlowedUntil = 0.0;
	double LastCombatTime = -1000.0;

	// Skillungen (P2-42): Abwehr gegen Nahkampftreffer und Zustände von Gegnern
	float BlockChance = 0.f;          // dauerhaft (Tank)
	float ParryChance = 0.f;          // dauerhaft (Tank/Nahkampf)
	double BlockAllUntil = 0.0;       // Schildblock: jeder Treffer geblockt
	double ParryBoostUntil = 0.0;     // Klingenwall: +50 % Parieren
	float DamageTakenMult = 1.f;      // Steinhaut, Klingenwall, Schlachtruf (setzt der Kampf jedes Bild)
	double LastAvoidTime = -100.0;    // zuletzt geblockt/pariert (für Rache)
	double RootedUntil = 0.0;         // festgehalten: kann nicht laufen, aber zuschlagen
	double AttackSlowUntil = 0.0;     // Donnerstampfer: greift 20 % langsamer an
	double ThornsUntil = 0.0;         // Glut der Ahnen: Nahkampf-Angreifer erleiden Feuerschaden
	float ThornsDamage = 0.f;

	bool IsAlive() const { return Health > 0.f; }
	bool IsStunned() const;
	bool IsSlowed() const;
	bool IsRooted() const;
	bool IsInCombat() const;
	void ApplyDamage(float Amount, bool bCritical = false);
	/** Nahkampftreffer eines Gegners: Blocken (−40 %), Parieren (kein Schaden), Schadensminderung, Dornen. */
	void ApplyMeleeDamage(float Amount, UPortalisUnitComponent* Attacker);
	void AddResource(float Amount);
	FVector GetHeadLocation() const;

	static UPortalisUnitComponent* Find(const AActor* Actor);
	static FPortalisDamageEvent OnDamage;
	static FPortalisInteractEvent OnInteract;
	FText Title;                      // Zeile unter dem Namen (z. B. „Kreismagierin am Lavablick“)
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

/**
 * Menschlicher Gegner („Bandit“): MetaHuman Kellan aus dem Game Animation Sample.
 * Eine unsichtbare Puppe (UEFN-Mannequin) spielt die Animationen ab, Kellan übernimmt sie per Umrechnung
 * (ABP_GenericRetarget, Quelle = Bauteil, an dem Kellan hängt).
 * Zustände: steht – taumelt bei Treffern – fällt beim Tod um – steht nach 12 s wieder auf.
 * Greift noch nicht an (kommt mit den Monstern).
 */
UCLASS()
class PORTALISGAME_API APortalisHumanEnemy : public AActor
{
	GENERATED_BODY()

public:
	APortalisHumanEnemy();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCapsuleComponent> Capsule;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USkeletalMeshComponent> Driver;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPortalisUnitComponent> Unit;

private:
	void OnDamage(UPortalisUnitComponent* Target, float Amount, bool bCritical);
	void Play(UAnimSequenceBase* Anim, bool bLoop);

	UPROPERTY(Transient)
	TObjectPtr<AActor> Look;
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> IdleAnim;
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> HitAnim;
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> DeathAnim;

	FDelegateHandle DamageHandle;
	double BackToIdleAt = 0.0;
	double RespawnAt = 0.0;
	bool bDead = false;
	float SpawnYaw = 0.f;
};
