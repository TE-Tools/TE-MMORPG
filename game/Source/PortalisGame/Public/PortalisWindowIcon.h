#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PortalisWindowIcon.generated.h"

/**
 * Fenster-Symbol und Titel (Thomas, 01.12.: „in der Symbolleiste kommt immer nur das U und nicht das Portalis-Logo“).
 * Setzt einmal beim Start den Fenstertitel „Portalis – Way of Elements“ (E64) und das Symbol
 * game/Build/Windows/Application.ico (tools/assets/icon_zeichnen.py) für Taskleiste und Titelleiste.
 */
UCLASS()
class PORTALISGAME_API UPortalisWindowIconSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UPortalisWindowIconSubsystem, STATGROUP_Tickables); }
	virtual void Tick(float DeltaTime) override;

private:
	static bool bDone;
};
