#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PortalisPortal.generated.h"

class UBoxComponent;
class UCapsuleComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class UPortalisUnitComponent;
class APawn;

/** Wohin ein Portal führt. */
struct FPortalisPortalTarget
{
	FString Map;            // z. B. "Glutkessel"
	FText Name;             // z. B. „Asharra“
	FString Image;          // Bild der Zielwelt (Content/Slate/Portal/<Image>.jpg)
	FLinearColor Rim = FLinearColor(1.f, 0.45f, 0.1f);
	FName Spot;             // Ankunft bei diesem Wächter (leer = Hauptwächter in der Stadt), P2-41
};

/**
 * Reiseportal: öffnet sich, bleibt 30 Sekunden offen, jeder Spieler darf in der Zeit hindurch.
 * Im runden Fenster schimmert die Zielwelt. Wer hineinläuft, reist in die andere Welt und kommt
 * dort neben dem Portalmagier an.
 */
UCLASS()
class PORTALISGAME_API APortalisPortal : public AActor
{
	GENERATED_BODY()

public:
	APortalisPortal();
	void Setup(const FPortalisPortalTarget& InTarget);
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	float GetRemaining() const;

	static constexpr float OpenSeconds = 30.f;

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Window;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> Trigger;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> Label;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> Light;

private:
	void Travel(APawn* Pawn);

	FPortalisPortalTarget Target;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Mat;
	UPROPERTY() TObjectPtr<class UTexture2D> Image;
	double OpenedAt = 0.0;
	bool bTraveling = false;
};

/** Portalmagier(in): ansprechen (Rechtsklick) → öffnet ein Portal in die andere Welt. */
UCLASS()
class PORTALISGAME_API APortalisPortalNpc : public AActor
{
	GENERATED_BODY()

public:
	APortalisPortalNpc();
	void Setup(const FText& InName, const FText& InTitle, const TCHAR* InLookClass, bool bInFireSkin, const FPortalisPortalTarget& InTarget);
	/** Weiteres Ziel – mit mehr als einem Ziel fragt die Magierin beim Ansprechen, wohin das Tor führen soll. */
	void AddTarget(const FPortalisPortalTarget& InTarget) { Targets.Add(InTarget); }
	/** Alle Ziele auf einmal setzen (Portalwächter-Netz, P2-41). */
	void SetTargets(const TArray<FPortalisPortalTarget>& In) { Targets = In; if (In.Num() > 0) { Target = In[0]; } }
	/** Name dieses Wächters im Netz (leer = Hauptwächter der Karte); dort kommt an, wer mit diesem Spot reist. */
	FName SpotId;
	/** Kennung aus content-data/npcs (z. B. elwine-sternhold): dann vergibt die Magierin auch Quests (P2-19, PC 2). */
	FName QuestNpcId;
	/** Tor zu einem Ziel öffnen (Index in der Zielliste); false, wenn schon eines offen ist. */
	bool OpenPortal(int32 Index, APawn* Player);
	const TArray<FPortalisPortalTarget>& GetTargets() const { return Targets; }
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere) TObjectPtr<UCapsuleComponent> Capsule;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USkeletalMeshComponent> Driver;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPortalisUnitComponent> Unit;

private:
	void OnInteract(UPortalisUnitComponent* Who, APawn* Player);
	void ShowChoice();
	void HideChoice();

	FText NpcName;
	FText NpcTitle;
	const TCHAR* LookClass = nullptr;
	bool bFireSkin = false;
	TArray<FPortalisPortalTarget> Targets;
	FPortalisPortalTarget Target;            // Ziel des zuletzt geöffneten Tors (Farbe für Ankunft/Leuchten)
	TSharedPtr<class SWidget> Choice;        // Zielauswahl (Slate), solange offen
	UPROPERTY() TObjectPtr<AActor> Look;
	TWeakObjectPtr<APortalisPortal> Portal;
	FDelegateHandle InteractHandle;
	int32 SkinChecks = 0;
};
