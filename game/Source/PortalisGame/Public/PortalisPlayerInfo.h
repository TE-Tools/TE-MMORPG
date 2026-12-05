#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Info.h"
#include "PortalisPlayerInfo.generated.h"

class APlayerController;
class UTextRenderComponent;
class UMaterialInstanceDynamic;

/**
 * Mehrspieler (E69): Steckbrief eines Spielers auf dem Zonenserver – für alle Mitspieler sichtbar.
 *
 * Der Server legt ihn beim Betreten an und füllt ihn aus dem eingelösten Ticket (Name, Volk, Figur vom Backend;
 * Haut/Leuchten aus den Reise-Optionen des Spielers). Auf den Rechnern der Spieler zieht er der Figur des
 * Mitspielers das richtige Aussehen an (Gestalt, Haut, Leuchten) und zeigt den Namen über dem Kopf.
 */
UCLASS()
class PORTALISGAME_API APortalisPlayerInfo : public AInfo
{
	GENERATED_BODY()

public:
	APortalisPlayerInfo();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** Aktuelle Figur des Spielers (der Server hält sie aktuell). */
	UPROPERTY(Replicated)
	TObjectPtr<APawn> Body;

	UPROPERTY(Replicated)
	FString CharName;

	UPROPERTY(Replicated)
	FName People;

	UPROPERTY(Replicated)
	FString Figure;

	UPROPERTY(Replicated)
	bool bFemale = true;

	UPROPERTY(Replicated)
	int32 Skin = 0;

	UPROPERTY(Replicated)
	int32 Glow = 0;

	UPROPERTY(Replicated)
	int32 Strength = 1;

	/** Erst wenn das Ticket eingelöst ist, stimmen die Angaben. */
	UPROPERTY(Replicated)
	bool bReady = false;

	/** Nur auf dem Server: zu wem der Steckbrief gehört. */
	TWeakObjectPtr<APlayerController> Owner_PC;

	/** Klassenpfad der sichtbaren Gestalt zu einem Figurnamen (Echo, Quinn, Twinblast, Kellan …). */
	static const TCHAR* LookClassFor(const FString& FigureName, bool bFemale);

	/** Bekleidete Gestalt zu einer Figur (Thomas, 05.12.: „Rüstung sehen, die an ist“): die nackten Grundpuppen Quinn/Manny werden zu Echo bzw. Twinblast. */
	static const TCHAR* DressedLookClassFor(const FString& FigureName, bool bFemale);

	/** Ist dieser Materialplatz nackte Haut (Gesicht, Kopf, Arme, Hände)? Nur dort kommt die Volkshaut hin – Kleidung bleibt. */
	static bool IsSkinSlot(const class USkeletalMeshComponent* Mesh, int32 Slot);

private:
	void Dress(APawn* Pawn);
	void PaintSkin();

	TWeakObjectPtr<APawn> DressedPawn;

	UPROPERTY()
	TObjectPtr<AActor> Look;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> Tag;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> SkinMaterial;

	int32 SkinTries = 0;
	float SkinTimer = 0.f;
};
