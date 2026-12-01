#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "PortalisMenuGameMode.generated.h"

/**
 * Spielmodus der Charakterauswahl (Karte /Engine/Maps/Entry, zugeordnet in DefaultEngine.ini über GameModeMapPrefixes):
 * keine Spielfigur, nur die Oberfläche der Charakterauswahl (PortalisCharacterSelect.cpp). Lädt in Sekundenbruchteilen.
 */
UCLASS()
class PORTALISGAME_API APortalisMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	APortalisMenuGameMode()
	{
		DefaultPawnClass = nullptr;
		bStartPlayersAsSpectators = true;
	}
};
