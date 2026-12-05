#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PortalisZoneServer.generated.h"

class AGameModeBase;
class AController;
class APlayerController;
class APortalisPlayerInfo;

/**
 * Zonenserver (E69, Server-Roadmap Stufe 1, Schritte 3–5). Läuft nur, wenn das Spiel als Server gestartet ist
 * (tools/server/zonenserver-starten.ps1).
 *
 *  - meldet die Zone beim Portalis-Server an (interne Schnittstelle, nur auf diesem Rechner erreichbar)
 *    und schickt alle 5 Sekunden einen Herzschlag mit der Spielerzahl
 *  - jeder Spieler bringt ein Einmal-Ticket mit (?Ticket=…). Der Server löst es beim Portalis-Server ein und
 *    erfährt so, wer kommt (Konto, Charakter). Ohne gültiges Ticket fliegt der Spieler wieder raus.
 *  - legt für jeden Spieler einen Steckbrief an (APortalisPlayerInfo), den alle Mitspieler sehen
 *
 * Startargumente: -PortalisIntern=http://127.0.0.1:8081 -PortalisZone=falkenrast -PortalisAdresse=*
 * Schlüssel:      Umgebungsvariable PORTALIS_SERVER_KEY (aus %LocalAppData%\Portalis-Server\server.env)
 * Ohne Schlüssel: Testbetrieb ohne Anmeldung, jeder darf rein (nur für Versuche auf diesem Rechner).
 */
UCLASS()
class PORTALISGAME_API UPortalisZoneServerSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

private:
	void Register();
	void Heartbeat();
	void OnPostLogin(AGameModeBase* GameMode, APlayerController* PC);
	void OnLogout(AGameModeBase* GameMode, AController* Exiting);
	void Kick(APlayerController* PC, const FString& Why);
	void Send(const FString& Verb, const FString& Path, const FString& Json, TFunction<void(int32, TSharedPtr<class FJsonObject>)> Done);

	FString Intern, Key, Zone, Address, ServerId;
	int32 Port = 7777;
	int32 Capacity = 50;
	bool bRegistering = false;
	int32 Guests = 0;
	FTimerHandle BeatTimer;
	FDelegateHandle LoginHandle, LogoutHandle;

	UPROPERTY()
	TArray<TObjectPtr<APortalisPlayerInfo>> Infos;
};
