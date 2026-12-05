#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PortalisMonster.generated.h"

class UCapsuleComponent;
class USkeletalMeshComponent;
class UAnimSequenceBase;
class UPortalisUnitComponent;

/** Werte einer Gegnerart (vorerst im Code; später aus content-data/creatures, siehe docs/AUFGABEN-PC2.md P2-5). */
struct FPortalisMonsterType
{
	FName Id;
	FText Name;
	int32 Level = 1;
	float Health = 100.f;
	float DamageMin = 5.f;
	float DamageMax = 8.f;
	float AttackInterval = 2.f;
	float WalkSpeed = 140.f;       // cm/s beim Umherstreifen
	float RunSpeed = 420.f;        // cm/s beim Verfolgen
	float AggroRadius = 1000.f;    // 0 = friedlich (wehrt sich nur)
	float Roam = 11000.f;          // Streifradius in cm (E15: 100–150 m)
	float Scale = 1.f;
	const TCHAR* LookClass = nullptr;   // Blueprint der sichtbaren Figur (Kellan, Echo …), nullptr = Steingestalt
	int32 Xp = 50;
	// Ohne LookClass: Oberfläche der Puppe. nullptr = Stein (Felsling); sonst Material mit Parametern Glut/RissFarbe/HautFarbe
	const TCHAR* MaterialPath = nullptr;
	float Glow = 9.f;
	FLinearColor CrackColor = FLinearColor(1.f, 0.32f, 0.04f);
	FLinearColor SkinColor = FLinearColor(0.035f, 0.03f, 0.028f);
	float LightIntensity = 0.f;   // > 0: eigenes Glutlicht
	// Tiermodell aus game/Content/AnimalVarietyPack (Fab, nicht im Repo): "Wolf", "Fox", "Crow", "Stag", "Doe", "Pig".
	// Ersetzt Puppe, LookClass und Haut. Fehlt das Paket, bleibt es bei der Puppe.
	const TCHAR* Animal = nullptr;
	const TCHAR* AnimalSkin = nullptr;   // Fellvariante, z. B. "Arctic" (M_Wolf → M_WolfArctic)
	bool bFriendly = false;              // Bewohner, Kinder, zahme Tiere (P2-40): nicht angreifbar, kein Ziel
	// E67 (Thomas 04.12.): Wesen aus Teilen statt umgefärbter Spielerpuppe – "Golem", "Elementar", "Kaefer", "Schnecke",
	// "Krebs", "Pflanze" (PortalisMonsterParts.cpp). Farben/Leuchten aus MaterialPath, Glow, CrackColor, SkinColor.
	const TCHAR* Build = nullptr;
	// Bewaffnete Menschen (LookClass): Waffe (StaticMesh-Pfad) in der rechten Hand, Angriffe mit den Schwerthieben
	// statt des waffenlosen Stoßes. nullptr = unbewaffnet wie bisher.
	const TCHAR* Weapon = nullptr;
	bool bFlee = false;                  // scheue Tiere (Reh, Hirschkuh): fliehen vor dem Angreifer statt zu kämpfen

	static const FPortalisMonsterType* Find(FName Id);
};

/**
 * Frei umherstreifender Gegner (Einzelspieler-Prototyp, später rechnet der Server):
 *  Umherstreifen im Gebiet um sein Lager → Spieler kommt nah (oder greift an) → verfolgen → zuschlagen
 *  → zu weit weg vom Lager: zurücklaufen und heilen (wie WoW) → tot: umfallen, nach 20 s neu erscheinen.
 * Bewegung ohne KI-Controller: direkt verschieben, Bodenhöhe per Strahl, Wände per Kapsel-Sweep.
 */
UCLASS()
class PORTALISGAME_API APortalisMonster : public AActor
{
	GENERATED_BODY()

public:
	APortalisMonster();
	void Setup(FName TypeId, const FVector& Home, float RoamRadius);
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

	const FPortalisMonsterType* GetType() const { return Type; }

	/**
	 * Beute zum Aufheben (Thomas 04.12.: „nicht automatisch, sondern aufheben; nur wer zuerst angreift“).
	 * Die Beute liegt am toten Gegner, bis sie genommen wird oder er neu erscheint. Nur der Markierende (Tagger,
	 * wer zuerst Schaden macht) darf sie nehmen – im Prototyp gibt es nur den einen Spieler, der Server prüft das später.
	 */
	struct FLootEntry { FName Item; int32 Count = 0; };
	TArray<FLootEntry> Loot;
	int64 LootCopper = 0;
	bool bTaggedByPlayer = false;
	bool HasLoot() const { return State == EState::Dead && bTaggedByPlayer && (Loot.Num() > 0 || LootCopper > 0); }
	/** Beute ablegen (vom Kampfsystem beim Tod). Leuchtet golden, bis alles genommen ist. */
	void SetLoot(TArray<FLootEntry>&& Items, int64 Copper);
	/** Nach dem Nehmen: ist nichts mehr da, erlischt das Leuchten und die Leiche verschwindet bald. */
	void LootChanged();

	/** Schaden-Faktor (heroische Instanz: UPortalisDungeonSubsystem::HeroicDamage). */
	float DamageMult = 1.f;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCapsuleComponent> Capsule;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USkeletalMeshComponent> Driver;
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPortalisUnitComponent> Unit;

private:
	enum class EState : uint8 { Wait, Roam, Chase, Attack, Return, Dead, Flee };

	void OnDamage(UPortalisUnitComponent* Target, float Amount, bool bCritical);
	void SetState(EState NewState);
	void PlayLoop(UAnimSequenceBase* Anim);
	void PlayOnce(UAnimSequenceBase* Anim, float BlockSeconds);
	bool MoveTowards(const FVector& Goal, float Speed, float DeltaSeconds, float StopDistance);
	FVector PickRoamPoint() const;
	APawn* GetPlayerPawn() const;
	void Respawn();
	bool SetupAnimal();
	/** Menschengestalt: eigene Farben (Kleidung, Haare, Haut); friedliche Bewohner zusätzlich Größe und eigener Name (PortalisNpcLook). */
	void VaryLook();
	/** Schwimmende Tiere (Möwe): über Wasser auf die Oberfläche heben statt über den Grund laufen (PortalisWater). */
	void FloatOnWater(FVector& Pos) const;

	// Wesen aus Teilen (E67, PortalisMonsterParts.cpp): Teile an der Kapsel, Bewegung per Code (Gehen, Schlag, Treffer, Zerfallen)
	enum class EPart : uint8 { Body, Head, Leg, Arm, Orbit, Core, Claw, Stem, Leaf, Shell, Feeler };
	struct FPart
	{
		TObjectPtr<class UStaticMeshComponent> C;
		FVector Pos = FVector::ZeroVector;
		FRotator Rot = FRotator::ZeroRotator;
		FVector Scale = FVector::OneVector;
		EPart Role = EPart::Body;
		float Side = 1.f;      // links/rechts (−1/+1)
		float Phase = 0.f;     // Versatz der Bewegung
		FRotator Spin = FRotator::ZeroRotator;   // Zufallsdrehung beim Zerfallen
	};
	TArray<FPart> Parts;
	double PartAttackAt = -100.0, PartHitAt = -100.0, PartDeadAt = -100.0;
	FVector PartLastPos = FVector::ZeroVector;
	float PartSpeed = 0.f, PartWalk = 0.f;
	void BuildParts();
	void TickParts(float DeltaSeconds, double Now);
	class UStaticMeshComponent* AddPart(const TCHAR* Mesh, EPart InRole, const FVector& Pos, const FRotator& Rot, const FVector& Scale,
		class UMaterialInterface* Mat, float Side = 1.f, float Phase = 0.f);

	const FPortalisMonsterType* Type = nullptr;
	FVector HomeLocation = FVector::ZeroVector;
	float Roam = 3000.f;
	EState State = EState::Wait;
	double StateUntil = 0.0;
	double NextAttack = 0.0;
	double PendingHitAt = 0.0;
	double ActionUntil = 0.0;
	double LastHurtTime = -100.0;
	FVector ProgressPos = FVector::ZeroVector;   // P2-46: hängt die Verfolgung fest?
	double ProgressTime = 0.0;
	FVector RoamGoal = FVector::ZeroVector;
	bool bSleeping = false;   // weit weg vom Spieler: Animation und Bewegung ruhen (Bildrate)
	UAnimSequenceBase* CurrentLoop = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<AActor> Look;
	UPROPERTY(Transient)
	TObjectPtr<class UPointLightComponent> LootGlow;
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> IdleAnim;
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> WalkAnim;
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> RunAnim;
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> AttackAnim;
	// Wechselnde Angriffe (Tiere: Biss + Sprungbiss/Kombo; bewaffnete Menschen: Schwerthiebe). Leer = alter Ablauf mit AttackAnim.
	UPROPERTY(Transient)
	TArray<TObjectPtr<UAnimSequenceBase>> AttackAnims;
	int32 LastAttack = -1;
	// Kampfhaltung zwischen den Angriffen (z. B. Wolf IdleAggressive), nullptr = IdleAnim
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> CombatIdleAnim;
	UPROPERTY(Transient)
	TObjectPtr<class UStaticMeshComponent> WeaponComp;
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> HitAnim;
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> DeathAnim;

	FDelegateHandle DamageHandle;
};
