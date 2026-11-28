#include "PortalisGameMode.h"
#include "PortalisLog.h"

APortalisGameMode::APortalisGameMode()
{
}

void APortalisGameMode::StartPlay()
{
	Super::StartPlay();
	UE_LOG(LogPortalis, Log, TEXT("Portalis: Zone gestartet (%s)"), *GetWorld()->GetMapName());
}
