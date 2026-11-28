#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "PortalisGameMode.generated.h"

/**
 * Spielmodus der Zonenserver. Läuft nur auf dem Server.
 * Später: Ticket prüfen, Charakter vom Backend laden, Speichern auslösen.
 */
UCLASS()
class PORTALISGAME_API APortalisGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	APortalisGameMode();

	virtual void StartPlay() override;
};
