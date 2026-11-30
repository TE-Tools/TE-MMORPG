#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Containers/Ticker.h"
#include "PortalisTourSubsystem.generated.h"

class ACameraActor;

/**
 * Automatischer Rundgang für Prüfungen durch die KI (E20).
 * Start mit „-PortalisTour“: wartet, bis alle Shader übersetzt sind, macht dann Screenshots aus
 * festen Blickwinkeln rund um den Spieler, misst die Bildrate und beendet das Spiel.
 * Ergebnis: Saved/Rundgang/Screenshots/*.png und Saved/Rundgang/tour.txt
 */
UCLASS()
class PORTALISGAME_API UPortalisTourSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

private:
	struct FShot
	{
		FString Name;
		FVector Offset;   // relativ zum Spieler
		FRotator Rotation;
		bool bLookAtPlayer = false;
		float Hours = -1.f;  // >= 0: Uhrzeit für dieses Bild
	};

	enum class EPhase : uint8 { WaitForShaders, Settle, Positioning, Capture, Done };

	bool Tick(float DeltaSeconds);
	bool bShotActionDone = false;
	bool bShotAction2Done = false;
	void Report(const FString& Line);
	void BeginShot();

	FTSTicker::FDelegateHandle TickHandle;
	TArray<FShot> Shots;
	int32 ShotIndex = 0;
	EPhase Phase = EPhase::WaitForShaders;
	double PhaseTime = 0.0;
	double TotalTime = 0.0;
	double FrameTimeSum = 0.0;
	double GameMsSum = 0.0;
	double RenderMsSum = 0.0;
	double GpuMsSum = 0.0;
	int32 FrameCount = 0;
	FVector Anchor = FVector::ZeroVector;
	TWeakObjectPtr<ACameraActor> Camera;
	TArray<FString> ReportLines;
};
