#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "PortalisPackliste.generated.h"

/**
 * Packliste (Launcher, 04.12.): Assets, die der Code nur per Pfad lädt (LoadObject), kennt der Packer sonst nicht.
 * /Game/Portalis/Packen/DA_Packliste liegt in einem Ordner, der immer gepackt wird; der Packer folgt den Verweisen hier.
 * Wird von tools/release/dynamische_assets.py gefüllt (kaputte Animationen ohne Skelett bleiben draußen).
 */
UCLASS(BlueprintType)
class PORTALISGAME_API UPortalisPackliste : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Packliste")
	TArray<TSoftObjectPtr<UObject>> Assets;
};
