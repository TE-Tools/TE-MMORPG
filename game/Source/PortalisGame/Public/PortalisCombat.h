#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PortalisCombat.generated.h"

class APawn;
class APlayerController;
class UPortalisUnitComponent;
class APortalisMonster;
struct FSlateBrush;

/** Eine Fähigkeit, wie sie die Leiste braucht (Grunddaten aus content-data/abilities/<id>.json). */
struct FPortalisAbility
{
	FName Id;
	FText Name;
	FText Description;
	FText Effects;
	float Cooldown = 0.f;
	float Cost = 0.f;
	FLinearColor Color = FLinearColor(0.55f, 0.4f, 0.22f);
	FString Glyph;   // Zeichen auf dem Knopf, falls es kein Symbolbild gibt
	/** Symbol aus Content/Slate/Icons/<id>.png (P2-3), einmal geladen; leer = Zeichen zeigen. */
	TSharedPtr<FSlateBrush> Icon;
};

/**
 * Kampf im Einzelspieler-Prototyp (E38):
 *  - Anvisieren: Linksklick auf ein Ziel, Tab = nächster Gegner, Esc = Ziel abwählen
 *  - Rechtsklick auf Gegner: anvisieren (später Angriff), auf NPC: ansprechen
 *  - Aktionsleiste 1–0 (Belegung gespeichert), globale Abklingzeit 1 s
 *  - Krieger-Fähigkeiten Felsenhieb, Ansturm, Erdstoß (KLASSEN.md „Bauvorlage“)
 *  - Übungspuppen vor dem Spieler (portalis.Uebungspuppen 0 schaltet sie ab)
 * Später entscheidet der Server; die Regeln hier sind dann nur noch Vorhersage.
 */
UCLASS()
class PORTALISGAME_API UPortalisCombatSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static constexpr int32 NumSlots = 10;

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	UPortalisUnitComponent* GetPlayerUnit() const { return PlayerUnit.Get(); }
	UPortalisUnitComponent* GetTarget() const { return Target.Get(); }
	void SetTarget(UPortalisUnitComponent* NewTarget);
	bool TargetNearestEnemy();

	const FPortalisAbility* GetSlotAbility(int32 Slot) const;
	/** Zwei Plätze der Aktionsleiste tauschen (Ziehen mit der Maus) und die Belegung speichern. */
	void SwapSlots(int32 A, int32 B);
	float GetCooldownRemaining(int32 Slot) const;
	float GetCooldownFraction(int32 Slot) const;
	bool IsSlotUsable(int32 Slot) const;
	void UseSlot(int32 Slot);
	static FText GetSlotKeyLabel(int32 Slot);

	// Erfahrung und Stufe (vorerst lokal gespeichert; später vom Server, siehe AUFGABEN-PC2 P2-4)
	int32 GetPlayerLevel() const { return PlayerLevel; }
	int32 GetXp() const { return PlayerXp; }
	int32 GetXpToNext() const;
	void GrantXp(int32 Amount);
	void OnMonsterKilled(APortalisMonster* Monster);
	void GoToCamp(int32 Index);
	FVector GetCampLocation(int32 Index) const { return CampLocation(Index); }
	/** Leer, sobald ausgeblendet – sonst bliebe der schwarze Schriftrand stehen (Thomas 01.12.: Meldungen verschwinden nicht). */
	FText GetBannerText() const { return GetBannerAlpha() > 0.01f ? BannerText : FText::GetEmpty(); }
	float GetBannerAlpha() const;

	/** Rote Meldung oben in der Mitte (z. B. „Zu weit entfernt“). */
	FText GetErrorText() const { return GetErrorAlpha() > 0.01f ? ErrorText : FText::GetEmpty(); }
	float GetErrorAlpha() const;

private:
	void EnsurePlayerUnit(APawn* Pawn);
	void SpawnDummies(APawn* Pawn);
	void SpawnMonsters();
	FVector CampLocation(int32 Index) const;
	void LoadProgression();
	void SaveProgression();
	void ApplyLevelStats();
	void UpdatePlayerLife(float DeltaTime);
	void TeleportPlayer(const FVector& Location);
	void Banner(const FText& Text);
	void ApplyPlayerFigure();
public:
	void TalkToNearest();   // portalis.Ansprechen (Test)
	void TeleportToMeters(float X, float Y);   // portalis.Teleport (Test)
private:
	void LoadAbilities();
	void LoadBar();
	void HandleMouse(APlayerController* PC);
	void UpdateCursor(APlayerController* PC);
	void UpdateCharge(float DeltaTime);
	void UpdateSelectionRing();
	void SetupCursors();
	void EquipWeapon(APawn* Pawn);
	/** Spielt eine Animationsmontage auf der Figur ab (Rückgabe: Länge in s, 0 = fehlgeschlagen). */
	float PlayMontage(AActor* Actor, const TCHAR* Path, float Rate = 1.f);
	void Error(const FText& Text);
	bool CheckTarget(float MinRange, float MaxRange);
	bool HasChargePath(const AActor* Me, const AActor* Goal) const;
	void FaceTarget();
	/** Blickziel der Figur-Vorlage (Variable „TargetedActor“ im Game Animation Sample): hält die Figur zum Gegner gedreht. */
	void SetFaceLock(AActor* Goal);
public:
	TWeakObjectPtr<AActor> FaceLock;   // die MMO-Kamera dreht die Figur dorthin
private:
	double FaceLockUntil = 0.0;
	void SpawnEffect(const TCHAR* Path, const FVector& Location, const FRotator& Rotation, float Scale = 1.f);
	/** Effekt im Erd-Stil (E50): Farben auf Ocker/Staub/Stein umgestellt. */
	void SpawnEarthEffect(const TCHAR* Path, const FVector& Location, const FRotator& Rotation, float Scale = 1.f);
	/** Steinbrocken, die aus dem Boden springen und nach kurzer Zeit verschwinden. */
	void SpawnDebris(const FVector& Center, int32 Count, float Radius, float Strength);
	FVector GroundBelow(const FVector& Location, const AActor* Ignore) const;
	float WeaponDamage() const;

	// Glutrufer (Feuer-Fernkampf) – PortalisFireCombat.cpp
	bool UseFireAbility(const FPortalisAbility& A);
	void UpdateFireCombat(float DeltaTime);
	void FinishCast();
	void LaunchFireBolt(UPortalisUnitComponent* T, float Damage, float Scale);
	class UNiagaraComponent* SpawnFireEffect(const TCHAR* Path, const FVector& Location, const FRotator& Rotation, float Scale = 1.f);
	float SpellPower() const;
	void SetSparks(int32 Value);
	struct FBolt { TWeakObjectPtr<UPortalisUnitComponent> Target; FVector Pos; float Damage = 0.f; bool bCrit = false; TWeakObjectPtr<class UNiagaraComponent> Fx; float Scale = 1.f; };
	struct FDot { TWeakObjectPtr<UPortalisUnitComponent> Target; double NextTick = 0.0; int32 TicksLeft = 0; float Damage = 0.f; };
	TArray<FBolt> Bolts;
	TArray<FDot> Dots;
	bool bCaster = false;
	bool bCasting = false;
	FName CastId;
	double CastStart = 0.0;
	double CastEnd = 0.0;
	FVector CastStartPos = FVector::ZeroVector;
	TWeakObjectPtr<UPortalisUnitComponent> CastTarget;
	int32 Sparks = 0;
public:
	/** Zauberleiste: 0…1 während eines Zaubers, sonst < 0. */
	float GetCastProgress() const;
	FText GetCastName() const;
	int32 GetSparks() const { return Sparks; }
	bool IsCaster() const { return bCaster; }
	void SetSparksForTest(int32 V) { Sparks = FMath::Clamp(V, 0, 5); }   // portalis.Funken

	// Heiler (PortalisHealing.cpp; Thomas, 01.12.: „Heilzauber einbauen, Heilring, Klickzauber über das Interface“)
	/** Fähigkeit direkt auf eine Einheit wirken (Klickzauber im Gruppenfenster). */
	bool CastOn(FName AbilityId, UPortalisUnitComponent* On);
	static bool IsHealAbility(FName Id);
	const FPortalisAbility* FindAbility(FName Id) const { return Abilities.Find(Id); }
	/** Heilfähigkeiten der aktiven Skillung (für das Klickzauber-Fenster). */
	TArray<FName> GetHealAbilities() const;
	/** Klickzauber: Maus-Kombination („Links“, „Umschalt+Rechts“ …) → Fähigkeit; „ziel“ = nur anvisieren, leer = nichts. */
	static const TArray<FString>& ClickCombos();
	static FText ClickComboName(const FString& Combo);
	FName GetClickBinding(const FString& Combo) const;
	void SetClickBinding(const FString& Combo, FName Ability);
	/** Klick auf eine Einheit im Gruppenfenster: zugewiesenen Zauber wirken oder anvisieren. */
	void HandleUnitClick(UPortalisUnitComponent* Unit, const FKey& Button, bool bShift, bool bCtrl);
	static FString ComboOf(const FKey& Button, bool bShift, bool bCtrl);
private:
	bool UseHealAbility(const FPortalisAbility& A, UPortalisUnitComponent* Explicit);
	void FinishHealCast();
	void UpdateHealing(float DeltaTime);
	void Heal(UPortalisUnitComponent* U, float Amount);
	UPortalisUnitComponent* HealTarget(UPortalisUnitComponent* Explicit) const;
	void LoadClickBindings();
	void SaveClickBindings();
	// Element-Effekte (PortalisElementFx.cpp): Natur Ranken/Blätter, Wasser Tropfen/Blasen, Feuer Funken, Luft Wirbel/Federn, Erde Steine/Staub
public:
	FName PlayerElement() const;
	FLinearColor ElementColor() const;
	void ElementBurst(const FVector& Feet, float Scale = 1.f);
private:
	AActor* SpawnFxMesh(class UStaticMesh* Mesh, class UMaterialInterface* Mat, const FLinearColor& Tint);
	void SpawnSprite(const TCHAR* Image, const FLinearColor& Tint, const FVector& Pos, const FVector& Vel, const FVector& Acc, float Size, float Dur, float Spin);
	void SpawnOrbit(const TCHAR* Image, const FLinearColor& Tint, const FVector& Center, float Radius, float Speed, float Rise, float Size, float Dur);
	void SpawnVine(const FVector& Base, const FVector& Dir, float Len, float Dur);
	void UpdateElementFx(float DeltaTime);
	struct FFxPiece
	{
		TWeakObjectPtr<AActor> A;
		uint8 Kind = 0;   // 0 Bildchen, 1 Ranke, 2 kreisendes Bildchen
		double Start = 0.0;
		float Dur = 1.f, Size = 20.f, Spin = 0.f, Angle = 0.f, Len = 0.f, Radius = 0.f, OrbitSpeed = 0.f;
		FVector P0 = FVector::ZeroVector, Vel = FVector::ZeroVector, Acc = FVector::ZeroVector, Dir = FVector::UpVector;
	};
	TArray<FFxPiece> FxPieces;
	struct FHot { TWeakObjectPtr<UPortalisUnitComponent> Target; double NextTick = 0.0; int32 TicksLeft = 0; float Amount = 0.f; };
	struct FHealZone { FVector Center; double Until = 0.0; double NextTick = 0.0; float Amount = 0.f; TWeakObjectPtr<AActor> Visual; };
	struct FBlessing { TWeakObjectPtr<UPortalisUnitComponent> Unit; double Until = 0.0; };
	TArray<FHot> Hots;
	TArray<FHealZone> HealZones;
	TArray<FBlessing> Blessings;
	double FloodUntil = 0.0;          // Lichtflut: Heilungen +25 %, Kosten −25 %
	TMap<FString, FName> ClickBindings;
	bool bClickBindingsLoaded = false;

	void DoFelsenhieb();
	void DoAnsturm();
	void DoErdstoss();

	// Skillungen (P2-42) – PortalisSpecCombat.cpp: Tank, Nahkampf, Macht-/Abwehrfähigkeiten des Magiers, Volksfähigkeiten
	bool UseSpecAbility(const FPortalisAbility& A);
	void UpdateSpecCombat(float DeltaTime);
	/** Schadensfaktor aus Schlachtrausch, Schlachtruf usw. */
	float OutgoingDamageMult() const;
	/** Kampfeswut: true, solange noch sichere kritische Treffer übrig sind (verbraucht einen). */
	bool ConsumeSureCrit();
	void MeleeStrike(UPortalisUnitComponent* T, float Pct, const TCHAR* Hieb, float Rate, float Rage);
	TArray<UPortalisUnitComponent*> EnemiesAround(const FVector& Center, float Radius) const;
	void Knockback(UPortalisUnitComponent* U, const FVector& From, float Dist);
	void MovePlayer(const FVector& To, bool bJump);
	void SpecFloat(const FText& Text, const FLinearColor& Color);
	double SteinhautUntil = 0.0, SchlachtrufUntil = 0.0, SchlachtrauschUntil = 0.0, BollwerkUntil = 0.0;
	double SternenzornUntil = 0.0, KlingenwallUntil = 0.0, StandhaftUntil = 0.0;
	float BollwerkBonus = 0.f;
	int32 SureCrits = 0;
	bool bFocusReady = false;
	float FocusBoost = 1.f;
	double NextRageTick = 0.0;
	int32 AtemTicks = 0;
	double AtemNextTick = 0.0;
	float AtemPerTick = 0.f;
	double LastAvoidShown = -100.0;

	TMap<FName, FPortalisAbility> Abilities;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UObject>> Preloaded;
	FName Bar[NumSlots];
	TMap<FName, double> ReadyAt;
	double GlobalReadyAt = 0.0;

	TWeakObjectPtr<UPortalisUnitComponent> PlayerUnit;
	TWeakObjectPtr<UPortalisUnitComponent> Target;
	bool bDummiesSpawned = false;
	bool bMonstersSpawned = false;
	TArray<int32> XpToNext;
	int32 PlayerLevel = 1;
	int32 PlayerXp = 0;
	bool bPlayerDead = false;
	// Gefahren der Welt: Lava im Glutkessel verbrennt – siehe PortalisHazards.cpp
	void UpdateHazards(APawn* Pawn, float DeltaTime);
	double HazardNextTick = 0.0;
	double HazardWarnedAt = -100.0;
	// Fallschaden (P2-31, PC 2): tiefste Fallgeschwindigkeit während des Falls, Schonfrist nach Start/Teleport
	void UpdateFall(APawn* Pawn, float DeltaTime);
public:
	/** Test (portalis.Sturz): Figur hochsetzen und fallen lassen. */
	void TestFall(float Meters);
private:
	float FallMinVz = 0.f;
	double FallGraceUntil = 0.0;
	FVector FallLastPos = FVector::ZeroVector;
	bool bFallInit = false;
	double FallDebugUntil = 0.0, FallDebugNext = 0.0, FallIgnoreJumpUntil = 0.0;
	// Feuergestalt (Ezhari): Aschehaut mit Glutrissen, Flammenkamm, Glutlicht – siehe PortalisFireForm.cpp
	void UpdateFireForm(APawn* Pawn);
	bool bFireForm = false;
	double FireFormNextCheck = 0.0;
	int32 FireFormChecks = 0;
	int32 FireFormLastCount = -1;
	UPROPERTY() TObjectPtr<class UNiagaraComponent> FireFlame;
	UPROPERTY() TObjectPtr<class UPointLightComponent> FireLight;
	UPROPERTY() TObjectPtr<class UNiagaraComponent> FireHandL;   // E53: kleine Flammen in den Händen (dauerhaft)
	UPROPERTY() TObjectPtr<class UNiagaraComponent> FireHandR;
	// Volksgestalt für alle Völker (Thomas, 01.12.): Haut, Leuchtfarbe, Stärke, Größe aus der Charaktererstellung
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> PeopleSkin;
	UPROPERTY() TObjectPtr<class UNiagaraComponent> PeopleAura;   // NS_Portalis_<Element>_Aura (P2-33)
	UPROPERTY() TObjectPtr<AActor> PlayerDress;   // bekleidete Gestalt der eigenen Figur (Thomas 05.12.: Rüstung sichtbar)
	TWeakObjectPtr<class USkeletalMeshComponent> ScaledMesh;
	double ReviveAt = 0.0;
	FVector PlayerStart = FVector::ZeroVector;
	FText BannerText;
	double BannerTime = -100.0;
	bool bCursorsReady = false;
	TWeakObjectPtr<UStaticMeshComponent> Weapon;
	TWeakObjectPtr<AActor> Ring;
	UPROPERTY(Transient)
	TObjectPtr<class UMaterialInstanceDynamic> RingMaterial;

	// Linksklick-Erkennung: kurzer Klick ohne Ziehen = anvisieren
	bool bLeftWasDown = false;
	bool bRightWasDown = false;
	double MouseDownTime = 0.0;
	float MouseTravel = 0.f;

	// Ansturm
	bool bCharging = false;
	TWeakObjectPtr<UPortalisUnitComponent> ChargeTarget;
	double ChargeEnd = 0.0;

	FText ErrorText;
	double ErrorTime = -100.0;
};
