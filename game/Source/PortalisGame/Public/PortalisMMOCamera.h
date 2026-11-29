#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "PortalisMMOCamera.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;

/**
 * Kamera wie in klassischen MMORPGs:
 *  - Mauszeiger ist frei sichtbar, solange keine Maustaste gedrückt ist.
 *  - Rechte Maustaste halten + ziehen: Kamera und Blickrichtung der Figur drehen (Laufrichtung folgt).
 *  - Linke Maustaste halten + ziehen: nur die Kamera um die Figur drehen.
 *  - Mausrad: heran- und herauszoomen.
 *  - Wände zwischen Kamera und Figur schieben die Kamera näher heran.
 *
 * Steuerung wie in WoW (E38) – ersetzt die Tastenbelegung des Game Animation Sample:
 *  - W/S vorwärts/rückwärts, A/D drehen (mit rechter Maustaste: seitwärts), Q/E seitwärts
 *  - beide Maustasten = vorwärts, Num/R = Dauerlauf, Leertaste springen, Umschalt rennen, X ducken
 * Tickt nach dem PlayerController, damit Eingaben der Figur schon verarbeitet sind.
 */
UCLASS()
class PORTALISGAME_API APortalisMMOCamera : public AActor
{
	GENERATED_BODY()

public:
	APortalisMMOCamera();
	virtual void Tick(float DeltaSeconds) override;
	void Attach(APlayerController* InPC);

	/** Während der automatischen Bilder-Tour übernimmt die Tour die Kamera. */
	static bool bSuspended;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> Camera;

	TWeakObjectPtr<APlayerController> PC;
	float Distance = 420.f;
	float TargetDistance = 420.f;
	FRotator OrbitRotation = FRotator(-20.f, 0.f, 0.f);
	bool bOrbitInitialized = false;
	bool bWasLeftDown = false;
	bool bWasRightDown = false;
	FRotator HeldControlRotation = FRotator::ZeroRotator;
	FRotator ControlRotationAtLeftDown;
	bool bAutoRun = false;
	bool bInputReady = false;

	void SetupInput(APlayerController* P);
	void UpdateMovement(APlayerController* P, APawn* Pawn, bool bLeft, bool bRight, float DeltaSeconds);

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> PortalisContext;
	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> SandboxContext;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;
};

/** Legt die MMO-Kamera für den lokalen Spieler an. */
UCLASS()
class PORTALISGAME_API UPortalisMMOCameraSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

private:
	TWeakObjectPtr<APortalisMMOCamera> Rig;
};
