#include "PortalisZoneServer.h"

#include "PortalisPlayerInfo.h"
#include "PortalisLog.h"
#include "Engine/NetConnection.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameSession.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Misc/CommandLine.h"
#include "HAL/PlatformMisc.h"
#include "TimerManager.h"

namespace
{
	FString ToJson(const TSharedRef<FJsonObject>& Obj)
	{
		FString Out;
		FJsonSerializer::Serialize(Obj, TJsonWriterFactory<>::Create(&Out));
		return Out;
	}
}

bool UPortalisZoneServerSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	return IsRunningDedicatedServer() && Super::ShouldCreateSubsystem(Outer);
}

void UPortalisZoneServerSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (InWorld.GetNetMode() != NM_DedicatedServer)
	{
		return;
	}
	Intern = TEXT("http://127.0.0.1:8081");
	FParse::Value(FCommandLine::Get(), TEXT("PortalisIntern="), Intern);
	Intern.RemoveFromEnd(TEXT("/"));
	Zone = InWorld.GetMapName().ToLower();
	Zone.RemoveFromStart(InWorld.StreamingLevelsPrefix.ToLower());
	FParse::Value(FCommandLine::Get(), TEXT("PortalisZone="), Zone);
	Address = TEXT("*");
	FParse::Value(FCommandLine::Get(), TEXT("PortalisAdresse="), Address);
	FParse::Value(FCommandLine::Get(), TEXT("PortalisPlaetze="), Capacity);
	Port = InWorld.URL.Port;
	Key = FPlatformMisc::GetEnvironmentVariable(TEXT("PORTALIS_SERVER_KEY"));

	LoginHandle = FGameModeEvents::GameModePostLoginEvent.AddUObject(this, &UPortalisZoneServerSubsystem::OnPostLogin);
	LogoutHandle = FGameModeEvents::GameModeLogoutEvent.AddUObject(this, &UPortalisZoneServerSubsystem::OnLogout);

	if (Key.IsEmpty())
	{
		UE_LOG(LogPortalis, Warning, TEXT("[Zonenserver] %s auf Port %d – OHNE Schlüssel: Testbetrieb, jeder darf ohne Ticket rein"), *Zone, Port);
		return;
	}
	UE_LOG(LogPortalis, Display, TEXT("[Zonenserver] %s auf Port %d, melde mich bei %s an"), *Zone, Port, *Intern);
	Register();
	InWorld.GetTimerManager().SetTimer(BeatTimer, FTimerDelegate::CreateUObject(this, &UPortalisZoneServerSubsystem::Heartbeat), 5.f, true);
}

void UPortalisZoneServerSubsystem::Deinitialize()
{
	FGameModeEvents::GameModePostLoginEvent.Remove(LoginHandle);
	FGameModeEvents::GameModeLogoutEvent.Remove(LogoutHandle);
	if (!ServerId.IsEmpty())
	{
		// Abmelden (beim Beenden kommt die Antwort evtl. nicht mehr an – dann fällt die Zone nach 15 s von selbst raus)
		Send(TEXT("DELETE"), TEXT("/servers/") + ServerId, FString(), [](int32, TSharedPtr<FJsonObject>) {});
		ServerId.Reset();
	}
	Super::Deinitialize();
}

void UPortalisZoneServerSubsystem::Send(const FString& Verb, const FString& Path, const FString& Json, TFunction<void(int32, TSharedPtr<FJsonObject>)> Done)
{
	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Req = FHttpModule::Get().CreateRequest();
	Req->SetVerb(Verb);
	Req->SetURL(Intern + Path);
	Req->SetHeader(TEXT("x-server-key"), Key);
	Req->SetHeader(TEXT("User-Agent"), TEXT("Portalis-Zonenserver/0.1"));
	if (!Json.IsEmpty())
	{
		Req->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
		Req->SetContentAsString(Json);
	}
	Req->SetTimeout(10.f);
	Req->OnProcessRequestComplete().BindLambda([Done](FHttpRequestPtr, FHttpResponsePtr Res, bool bConnected)
	{
		const int32 Status = bConnected && Res.IsValid() ? Res->GetResponseCode() : 0;
		TSharedPtr<FJsonObject> Body;
		if (Res.IsValid() && !Res->GetContentAsString().IsEmpty())
		{
			FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Res->GetContentAsString()), Body);
		}
		Done(Status, Body);
	});
	Req->ProcessRequest();
}

void UPortalisZoneServerSubsystem::Register()
{
	if (bRegistering)
	{
		return;
	}
	bRegistering = true;
	TSharedRef<FJsonObject> Obj = MakeShared<FJsonObject>();
	Obj->SetStringField(TEXT("zone"), Zone);
	Obj->SetStringField(TEXT("address"), Address);
	Obj->SetNumberField(TEXT("port"), Port);
	Obj->SetNumberField(TEXT("capacity"), Capacity);
	TWeakObjectPtr<UPortalisZoneServerSubsystem> Self(this);
	Send(TEXT("POST"), TEXT("/servers"), ToJson(Obj), [Self](int32 Status, TSharedPtr<FJsonObject> Body)
	{
		if (!Self.IsValid())
		{
			return;
		}
		Self->bRegistering = false;
		FString Id;
		if (Status == 201 && Body.IsValid() && Body->TryGetStringField(TEXT("serverId"), Id))
		{
			Self->ServerId = Id;
			UE_LOG(LogPortalis, Display, TEXT("[Zonenserver] angemeldet: %s (Kennung %s)"), *Self->Zone, *Id);
		}
		else
		{
			// Portalis-Server noch nicht da oder Schlüssel falsch – der nächste Herzschlag versucht es wieder
			UE_LOG(LogPortalis, Warning, TEXT("[Zonenserver] Anmeldung fehlgeschlagen (%d) – neuer Versuch in 5 s"), Status);
		}
	});
}

void UPortalisZoneServerSubsystem::Heartbeat()
{
	if (ServerId.IsEmpty())
	{
		Register();
		return;
	}
	AGameModeBase* GM = GetWorld() ? GetWorld()->GetAuthGameMode() : nullptr;
	TSharedRef<FJsonObject> Obj = MakeShared<FJsonObject>();
	Obj->SetNumberField(TEXT("players"), GM ? GM->GetNumPlayers() : 0);
	TWeakObjectPtr<UPortalisZoneServerSubsystem> Self(this);
	Send(TEXT("POST"), FString::Printf(TEXT("/servers/%s/heartbeat"), *ServerId), ToJson(Obj), [Self](int32 Status, TSharedPtr<FJsonObject>)
	{
		if (Self.IsValid() && (Status == 404 || Status == 401))
		{
			// Portalis-Server wurde neu gestartet und kennt uns nicht mehr – neu anmelden
			UE_LOG(LogPortalis, Display, TEXT("[Zonenserver] Server kennt die Zone nicht mehr (%d) – melde neu an"), Status);
			Self->ServerId.Reset();
		}
	});
}

void UPortalisZoneServerSubsystem::Kick(APlayerController* PC, const FString& Why)
{
	UE_LOG(LogPortalis, Warning, TEXT("[Zonenserver] Spieler abgewiesen: %s"), *Why);
	AGameModeBase* GM = GetWorld() ? GetWorld()->GetAuthGameMode() : nullptr;
	if (PC && GM && GM->GameSession)
	{
		GM->GameSession->KickPlayer(PC, FText::FromString(Why));
	}
}

void UPortalisZoneServerSubsystem::OnPostLogin(AGameModeBase* GameMode, APlayerController* PC)
{
	if (!PC || !GameMode || GameMode->GetWorld() != GetWorld())
	{
		return;
	}
	const UNetConnection* Conn = PC->GetNetConnection();
	// RequestURL = „Karte?Ticket=…?Haut=…“ – ParseOption braucht den Teil ab dem ersten „?“
	FString Options = Conn ? Conn->RequestURL : FString();
	int32 Q = INDEX_NONE;
	Options = Options.FindChar(TEXT('?'), Q) ? Options.Mid(Q) : FString();
	const FString Ticket = UGameplayStatics::ParseOption(Options, TEXT("Ticket"));

	FActorSpawnParameters P;
	P.Owner = PC;
	APortalisPlayerInfo* Info = GetWorld()->SpawnActor<APortalisPlayerInfo>(P);
	if (!Info)
	{
		return;
	}
	Info->Owner_PC = PC;
	// Aussehen, das nur auf dem Rechner des Spielers liegt (Haut, Leuchten) – reine Optik
	Info->Skin = UGameplayStatics::GetIntOption(Options, TEXT("Haut"), 0);
	Info->Glow = UGameplayStatics::GetIntOption(Options, TEXT("Glut"), 0);
	Info->Strength = UGameplayStatics::GetIntOption(Options, TEXT("Staerke"), 1);
	Infos.Add(Info);

	if (Key.IsEmpty())
	{
		// Testbetrieb: Angaben aus den Optionen
		Info->CharName = UGameplayStatics::ParseOption(Options, TEXT("Name")).Replace(TEXT("+"), TEXT(" "));
		if (Info->CharName.IsEmpty())
		{
			Info->CharName = FString::Printf(TEXT("Gast %d"), ++Guests);
		}
		Info->People = FName(*UGameplayStatics::ParseOption(Options, TEXT("Volk")));
		Info->Figure = UGameplayStatics::ParseOption(Options, TEXT("Figur"));
		Info->bFemale = UGameplayStatics::GetIntOption(Options, TEXT("Weib"), 1) != 0;
		Info->bReady = true;
		UE_LOG(LogPortalis, Display, TEXT("[Zonenserver] (Test) %s ist da"), *Info->CharName);
		return;
	}
	if (Ticket.IsEmpty())
	{
		Kick(PC, TEXT("Bitte über den Launcher spielen (kein Ticket)."));
		return;
	}

	TSharedRef<FJsonObject> Obj = MakeShared<FJsonObject>();
	Obj->SetStringField(TEXT("ticket"), Ticket);
	Obj->SetStringField(TEXT("serverId"), ServerId);
	TWeakObjectPtr<UPortalisZoneServerSubsystem> Self(this);
	TWeakObjectPtr<APlayerController> WeakPC(PC);
	TWeakObjectPtr<APortalisPlayerInfo> WeakInfo(Info);
	Send(TEXT("POST"), TEXT("/tickets/redeem"), ToJson(Obj), [Self, WeakPC, WeakInfo](int32 Status, TSharedPtr<FJsonObject> Body)
	{
		if (!Self.IsValid() || !WeakPC.IsValid() || !WeakInfo.IsValid())
		{
			return;
		}
		const TSharedPtr<FJsonObject>* Char = nullptr;
		if (Status != 200 || !Body.IsValid() || !Body->TryGetObjectField(TEXT("character"), Char) || !Char)
		{
			Self->Kick(WeakPC.Get(), FString::Printf(TEXT("Ticket ungültig oder abgelaufen (%d). Bitte neu einloggen."), Status));
			return;
		}
		APortalisPlayerInfo* I = WeakInfo.Get();
		FString Race;
		(*Char)->TryGetStringField(TEXT("name"), I->CharName);
		(*Char)->TryGetStringField(TEXT("race"), Race);
		I->People = Race == TEXT("mensch-aldren") ? FName(TEXT("mensch")) : FName(*Race);
		const TSharedPtr<FJsonObject>* Look = nullptr;
		if ((*Char)->TryGetObjectField(TEXT("appearance"), Look) && Look && Look->IsValid())
		{
			(*Look)->TryGetStringField(TEXT("figure"), I->Figure);
			(*Look)->TryGetBoolField(TEXT("female"), I->bFemale);
		}
		I->bReady = true;
		I->ForceNetUpdate();
		UE_LOG(LogPortalis, Display, TEXT("[Zonenserver] %s (%s) ist da"), *I->CharName, *Race);
	});
}

void UPortalisZoneServerSubsystem::OnLogout(AGameModeBase* GameMode, AController* Exiting)
{
	for (int32 i = Infos.Num() - 1; i >= 0; --i)
	{
		APortalisPlayerInfo* I = Infos[i];
		if (!I || I->Owner_PC.Get() == Exiting || !I->Owner_PC.IsValid())
		{
			if (I)
			{
				UE_LOG(LogPortalis, Display, TEXT("[Zonenserver] %s ist gegangen"), *I->CharName);
				I->Destroy();
			}
			Infos.RemoveAt(i);
		}
	}
}
