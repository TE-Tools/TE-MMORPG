#include "PortalisOnline.h"

#include "PortalisCharacters.h"
#include "PortalisLog.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Misc/CommandLine.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "PortalisOnline"

namespace
{
	struct FState
	{
		bool bRead = false;
		FString Server, Account, Token;
		bool bSynced = false;
		FText Error;
	};

	FState& S()
	{
		static FState State;
		if (!State.bRead)
		{
			State.bRead = true;
			FParse::Value(FCommandLine::Get(), TEXT("PortalisServer="), State.Server);
			FParse::Value(FCommandLine::Get(), TEXT("PortalisKonto="), State.Account);
			State.Token = FPlatformMisc::GetEnvironmentVariable(TEXT("PORTALIS_TOKEN"));
			State.Server.RemoveFromEnd(TEXT("/"));
			if (!State.Server.IsEmpty() && !State.Server.Contains(TEXT("://"))) { State.Server = TEXT("http://") + State.Server; }
			if (!State.Server.IsEmpty())
			{
				UE_LOG(LogPortalis, Display, TEXT("[Online] Server %s, Konto %s, Anmeldung %s"), *State.Server, *State.Account,
					State.Token.IsEmpty() ? TEXT("fehlt") : TEXT("vorhanden"));
			}
		}
		return State;
	}

	/** Spiel-Kennungen ↔ Server-Kennungen (content-data/races heißt der Mensch „mensch-aldren“). */
	FName PeopleFromServer(const FString& Race)
	{
		return Race == TEXT("mensch-aldren") ? FName(TEXT("mensch")) : FName(*Race);
	}

	/** Alte Server-Klassen (krieger, priester) auf die Skillungen von E65 abbilden. */
	FName SpecFromServer(const FString& Class)
	{
		if (PortalisCharacters::FindClass(FName(*Class))) { return FName(*Class); }
		return Class == TEXT("priester") ? FName(TEXT("heiler")) : FName(TEXT("nahkampf"));
	}

	FText ErrorText(int32 Status, const FString& Code)
	{
		if (Status == 0) { return LOCTEXT("Offline", "Der Server ist nicht erreichbar."); }
		if (Status == 401 || Code == TEXT("token_ungueltig")) { return LOCTEXT("Abgelaufen", "Die Anmeldung ist abgelaufen. Bitte Portalis über den Launcher neu starten."); }
		if (Code == TEXT("name_vergeben")) { return LOCTEXT("NameVergeben", "Diesen Namen trägt auf dem Server schon jemand."); }
		if (Code == TEXT("name_ungueltig")) { return LOCTEXT("NameUngueltig", "Der Server lehnt den Namen ab (je 2–16 Buchstaben, erster groß)."); }
		if (Code == TEXT("zu_viele_charaktere")) { return LOCTEXT("ZuViele", "Du hast schon 10 Charaktere."); }
		if (Code == TEXT("volk_unbekannt")) { return LOCTEXT("VolkUnbekannt", "Dieses Volk kennt der Server noch nicht."); }
		if (Code == TEXT("klasse_unbekannt") || Code == TEXT("klasse_nicht_erlaubt")) { return LOCTEXT("SkillungUnbekannt", "Diese Skillung kennt der Server noch nicht."); }
		if (Code == TEXT("nicht_gefunden")) { return LOCTEXT("NichtGefunden", "Diesen Charakter gibt es auf dem Server nicht (mehr)."); }
		return FText::Format(LOCTEXT("Fehler", "Der Server meldet einen Fehler ({0} {1})."), FText::AsNumber(Status), FText::FromString(Code));
	}

	using FDone = TFunction<void(int32 Status, TSharedPtr<FJsonObject> Body)>;

	void Send(const FString& Verb, const FString& Path, const FString& JsonBody, FDone Done)
	{
		TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Req = FHttpModule::Get().CreateRequest();
		Req->SetVerb(Verb);
		Req->SetURL(S().Server + Path);
		Req->SetHeader(TEXT("Authorization"), TEXT("Bearer ") + S().Token);
		Req->SetHeader(TEXT("User-Agent"), TEXT("Portalis-Spiel/0.1"));
		if (!JsonBody.IsEmpty())
		{
			Req->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
			Req->SetContentAsString(JsonBody);
		}
		Req->SetTimeout(15.f);
		Req->OnProcessRequestComplete().BindLambda([Done, Verb, Path](FHttpRequestPtr, FHttpResponsePtr Res, bool bConnected)
		{
			const int32 Status = bConnected && Res.IsValid() ? Res->GetResponseCode() : 0;
			TSharedPtr<FJsonObject> Body;
			if (Res.IsValid() && !Res->GetContentAsString().IsEmpty())
			{
				FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Res->GetContentAsString()), Body);
			}
			UE_LOG(LogPortalis, Display, TEXT("[Online] %s %s → %d"), *Verb, *Path, Status);
			Done(Status, Body);
		});
		Req->ProcessRequest();
	}

	FString Code(const TSharedPtr<FJsonObject>& Body)
	{
		FString C;
		if (Body.IsValid()) { Body->TryGetStringField(TEXT("error"), C); }
		return C;
	}

	/** Einen Charakter aus der Server-Antwort lokal übernehmen. */
	FString Adopt(const TSharedPtr<FJsonObject>& C, bool bFresh, const FString& FallbackFigure, bool bFallbackFemale)
	{
		FString Id, Name, First, Last, Race, Class;
		C->TryGetStringField(TEXT("id"), Id);
		C->TryGetStringField(TEXT("name"), Name);
		C->TryGetStringField(TEXT("firstName"), First);
		C->TryGetStringField(TEXT("lastName"), Last);
		C->TryGetStringField(TEXT("race"), Race);
		C->TryGetStringField(TEXT("class"), Class);
		if (First.IsEmpty() && Last.IsEmpty()) { Name.Split(TEXT(" "), &First, &Last); if (First.IsEmpty()) { First = Name; } }
		FString Figure = FallbackFigure;
		bool bFemale = bFallbackFemale;
		const TSharedPtr<FJsonObject>* Look = nullptr;
		if (C->TryGetObjectField(TEXT("appearance"), Look) && Look && Look->IsValid())
		{
			(*Look)->TryGetStringField(TEXT("figure"), Figure);
			(*Look)->TryGetBoolField(TEXT("female"), bFemale);
		}
		if (Figure.IsEmpty()) { Figure = bFemale ? TEXT("Quinn") : TEXT("Twinblast"); }
		if (!Id.IsEmpty())
		{
			PortalisCharacters::WriteCharacter(Id, First, Last, PeopleFromServer(Race), SpecFromServer(Class), Figure, bFemale, bFresh);
		}
		return Id;
	}
}

namespace PortalisOnline
{
	bool IsOnline() { return !S().Server.IsEmpty() && !S().Token.IsEmpty(); }
	const FString& Server() { return S().Server; }
	const FString& Account() { return S().Account; }
	bool IsSynced() { return S().bSynced; }
	const FText& LastError() { return S().Error; }

	void Sync(TFunction<void(bool bOk)> Done)
	{
		if (!IsOnline()) { Done(false); return; }
		Send(TEXT("GET"), TEXT("/characters"), FString(), [Done](int32 Status, TSharedPtr<FJsonObject> Body)
		{
			const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
			if (Status != 200 || !Body.IsValid() || !Body->TryGetArrayField(TEXT("characters"), List))
			{
				S().Error = ErrorText(Status, Code(Body));
				Done(false);
				return;
			}
			TArray<FString> Ids;
			for (const TSharedPtr<FJsonValue>& V : *List)
			{
				const TSharedPtr<FJsonObject>* C = nullptr;
				if (V->TryGetObject(C) && C)
				{
					const FString Id = Adopt(*C, false, FString(), true);
					if (!Id.IsEmpty()) { Ids.Add(Id); }
				}
			}
			PortalisCharacters::KeepOnly(Ids);
			S().bSynced = true;
			S().Error = FText::GetEmpty();
			UE_LOG(LogPortalis, Display, TEXT("[Online] %d Charaktere vom Server übernommen"), Ids.Num());
			Done(true);
		});
	}

	void Create(const FString& First, const FString& Last, FName People, FName Spec, const FString& Figure, bool bFemale,
		TFunction<void(FName Id, const FText& Error)> Done)
	{
		const FText Check = PortalisCharacters::CheckNew(First, Last, People, Spec);
		if (!Check.IsEmpty()) { Done(NAME_None, Check); return; }

		TSharedRef<FJsonObject> Look = MakeShared<FJsonObject>();
		Look->SetStringField(TEXT("figure"), Figure);
		Look->SetBoolField(TEXT("female"), bFemale);
		TSharedRef<FJsonObject> Obj = MakeShared<FJsonObject>();
		Obj->SetStringField(TEXT("firstName"), First);
		Obj->SetStringField(TEXT("lastName"), Last);
		Obj->SetStringField(TEXT("race"), People.ToString());
		Obj->SetStringField(TEXT("class"), Spec.ToString());
		Obj->SetObjectField(TEXT("appearance"), Look);
		FString Json;
		FJsonSerializer::Serialize(Obj, TJsonWriterFactory<>::Create(&Json));

		Send(TEXT("POST"), TEXT("/characters"), Json, [Done, Figure, bFemale](int32 Status, TSharedPtr<FJsonObject> Body)
		{
			if (Status != 201 || !Body.IsValid())
			{
				Done(NAME_None, ErrorText(Status, Code(Body)));
				return;
			}
			const FString Id = Adopt(Body, true, Figure, bFemale);
			Done(Id.IsEmpty() ? NAME_None : FName(*Id), FText::GetEmpty());
		});
	}

	void Delete(FName Id, TFunction<void(const FText& Error)> Done)
	{
		Send(TEXT("DELETE"), TEXT("/characters/") + Id.ToString(), FString(), [Done, Id](int32 Status, TSharedPtr<FJsonObject> Body)
		{
			// 404: auf dem Server schon weg – dann lokal ebenfalls entfernen
			if (Status != 204 && Status != 404)
			{
				Done(ErrorText(Status, Code(Body)));
				return;
			}
			PortalisCharacters::Delete(Id);
			Done(FText::GetEmpty());
		});
	}

	static FText GTravelNote;
	FText TakeTravelNote() { FText T = GTravelNote; GTravelNote = FText::GetEmpty(); return T; }

	bool Travel(UWorld* World, const FString& Map)
	{
		if (!IsOnline() || !World)
		{
			return false;
		}
		const FPortalisCharacterDef& Char = PortalisCharacters::Active();
		TSharedRef<FJsonObject> Obj = MakeShared<FJsonObject>();
		Obj->SetStringField(TEXT("characterId"), Char.Id.ToString());
		Obj->SetStringField(TEXT("zone"), Map.ToLower());
		FString Json;
		FJsonSerializer::Serialize(Obj, TJsonWriterFactory<>::Create(&Json));

		const FPortalisLook Look = PortalisCharacters::GetLook(Char.Id);
		const FString LookOptions = FString::Printf(TEXT("Haut=%d?Glut=%d?Staerke=%d"), Look.Skin, Look.Glow, Look.Strength);
		TWeakObjectPtr<UWorld> WeakWorld(World);
		Send(TEXT("POST"), TEXT("/world/enter"), Json, [WeakWorld, Map, LookOptions](int32 Status, TSharedPtr<FJsonObject> Body)
		{
			UWorld* W = WeakWorld.Get();
			if (!W)
			{
				return;
			}
			FString Address, Ticket;
			int32 Port = 0;
			if (Status == 200 && Body.IsValid() && Body->TryGetStringField(TEXT("address"), Address) && Body->TryGetNumberField(TEXT("port"), Port)
				&& Body->TryGetStringField(TEXT("ticket"), Ticket))
			{
				if (Address.IsEmpty() || Address == TEXT("*"))
				{
					// Zonenserver auf demselben Rechner wie der Portalis-Server: dessen Adresse ohne http:// und Port
					Address = S().Server;
					Address.RemoveFromStart(TEXT("http://"));
					Address.RemoveFromStart(TEXT("https://"));
					Address.Split(TEXT("/"), &Address, nullptr);
					Address.Split(TEXT(":"), &Address, nullptr);
				}
				GTravelNote = FText::GetEmpty();
				const FString Url = FString::Printf(TEXT("%s:%d"), *Address, Port);
				UE_LOG(LogPortalis, Display, TEXT("[Online] Reise nach %s über Zonenserver %s"), *Map, *Url);
				UGameplayStatics::OpenLevel(W, FName(*Url), true, TEXT("Ticket=") + Ticket + TEXT("?") + LookOptions);
				return;
			}
			// Kein Zonenserver für das Gebiet (oder Anmeldung abgelaufen): allein spielen wie bisher
			GTravelNote = Status == 503
				? LOCTEXT("KeinZonenserver", "Für dieses Gebiet läuft gerade kein Server – du spielst allein.")
				: FText::Format(LOCTEXT("ReiseFehler", "{0} Du spielst allein."), ErrorText(Status, Code(Body)));
			UE_LOG(LogPortalis, Warning, TEXT("[Online] Reise nach %s ohne Zonenserver (%d): %s"), *Map, Status, *GTravelNote.ToString());
			UGameplayStatics::OpenLevel(W, FName(*Map));
		});
		return true;
	}
}

#undef LOCTEXT_NAMESPACE
