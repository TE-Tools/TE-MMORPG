#include "PortalisQuests.h"
#include "PortalisCharacters.h"
#include "PortalisCombat.h"
#include "PortalisInventory.h"
#include "PortalisLog.h"
#include "PortalisUnit.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

#define LOCTEXT_NAMESPACE "PortalisQuests"

namespace
{
	TAutoConsoleVariable<int32> CVarMaxTracked(TEXT("portalis.QuestsVerfolgen"), 5, TEXT("Höchstzahl gleichzeitig verfolgter Quests (Questverfolger am Rand)"));

	// Gegnerarten, deren Kennung im Spiel (noch) anders heißt als in den Daten
	FName CreatureAlias(FName Id)
	{
		static const TMap<FName, FName> Alias = {
			{ TEXT("soeldner"), TEXT("graufichtenwolf") },   // Falkenrast: Platzhalter-Kennung des Graufichtenwolfs
		};
		const FName* A = Alias.Find(Id);
		return A ? *A : Id;
	}

	TArray<FName> Names(const TSharedPtr<FJsonObject>& O, const TCHAR* Field)
	{
		TArray<FName> Out;
		const TArray<TSharedPtr<FJsonValue>>* Arr = nullptr;
		if (O->TryGetArrayField(Field, Arr))
		{
			for (const TSharedPtr<FJsonValue>& V : *Arr)
			{
				Out.Add(FName(*V->AsString()));
			}
		}
		return Out;
	}
}

FText UPortalisQuestSubsystem::DisplayName(FName Type, FName Id) const
{
	const FName Key(*(Type.ToString() + TEXT("/") + Id.ToString()));
	if (const FText* Hit = NameCache.Find(Key))
	{
		return *Hit;
	}
	FText Name;
	if (Type == TEXT("sammeln") || Type == TEXT("abgeben"))
	{
		if (UPortalisInventorySubsystem* Inv = GetGameInstance()->GetSubsystem<UPortalisInventorySubsystem>())
		{
			Name = Inv->GetItem(Id).Name;
		}
	}
	else
	{
		const TCHAR* Dir = Type == TEXT("toeten") ? TEXT("creatures") : Type == TEXT("sprechen") ? TEXT("npcs") : Type == TEXT("dungeon-betreten") ? TEXT("dungeons") : nullptr;
		FString Text;
		TSharedPtr<FJsonObject> O;
		if (Dir && FFileHelper::LoadFileToString(Text, *FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../content-data") / Dir / (Id.ToString() + TEXT(".json"))))
			&& FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), O) && O.IsValid())
		{
			FString N;
			if (O->TryGetStringField(TEXT("name"), N)) { Name = FText::FromString(N); }
		}
	}
	if (Name.IsEmpty())
	{
		FString S = Id.ToString().Replace(TEXT("-"), TEXT(" "));
		if (S.Len() > 0) { S[0] = FChar::ToUpper(S[0]); }
		Name = FText::FromString(S);
	}
	NameCache.Add(Key, Name);
	return Name;
}

FText UPortalisQuestSubsystem::Describe(const FPortalisQuestObjective& Ob) const
{
	const FName Type = Ob.Type;
	const FText Who = DisplayName(Type, Ob.Target);
	if (Type == TEXT("toeten")) { return FText::Format(LOCTEXT("ZielToeten", "{0} besiegt"), Who); }
	if (Type == TEXT("sammeln")) { return FText::Format(LOCTEXT("ZielSammeln", "{0} gesammelt"), Who); }
	if (Type == TEXT("sprechen")) { return FText::Format(LOCTEXT("ZielSprechen", "Sprich mit {0}"), Who); }
	if (Type == TEXT("erreichen")) { return FText::Format(LOCTEXT("ZielErreichen", "Erreiche: {0}"), FText::FromString(Ob.Place)); }
	if (Type == TEXT("abgeben")) { return FText::Format(LOCTEXT("ZielAbgeben", "{0} abgeben"), Who); }
	if (Type == TEXT("herstellen")) { return FText::Format(LOCTEXT("ZielHerstellen", "{0} hergestellt (Handwerk folgt)"), Who); }
	if (Type == TEXT("dungeon-betreten")) { return FText::Format(LOCTEXT("ZielDungeon", "Betritt {0}"), Who); }
	if (Type == TEXT("teleportieren")) { return LOCTEXT("ZielTeleport", "Reise durch das Tor"); }
	return FText::Format(LOCTEXT("ZielSonst", "{0}: {1}"), FText::FromName(Type), Who);
}

void UPortalisQuestSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Load();
	if (UPortalisInventorySubsystem* Inv = GetGameInstance()->GetSubsystem<UPortalisInventorySubsystem>())
	{
		// Questbeute nur, solange die Quest läuft (PC 1, PortalisInventory.h)
		TWeakObjectPtr<UPortalisQuestSubsystem> Weak(this);
		Inv->IsQuestActive = [Weak](FName Quest) { return Weak.IsValid() && Weak->IsActive(Quest); };
		Inv->OnChanged.AddWeakLambda(this, [this]() { OnChanged.Broadcast(); });   // „sammeln“ zählt die Taschen
	}
}

void UPortalisQuestSubsystem::Load()
{
	const FString Dir = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../content-data/quests"));
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(Dir / TEXT("*.json")), true, false);
	for (const FString& File : Files)
	{
		FString Text;
		TSharedPtr<FJsonObject> O;
		if (!FFileHelper::LoadFileToString(Text, *(Dir / File)) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), O) || !O.IsValid())
		{
			UE_LOG(LogPortalis, Warning, TEXT("[Quests] %s nicht lesbar"), *File);
			continue;
		}
		FPortalisQuestDef Q;
		Q.Id = FName(*O->GetStringField(TEXT("id")));
		Q.Name = FText::FromString(O->GetStringField(TEXT("name")));
		Q.Kind = FName(*O->GetStringField(TEXT("kind")));
		Q.Chapter = FName(*O->GetStringField(TEXT("chapter")));
		Q.Giver = FName(*O->GetStringField(TEXT("giver")));
		Q.TurnIn = FName(*O->GetStringField(TEXT("turnIn")));
		Q.Level = O->GetIntegerField(TEXT("level"));
		Q.Prerequisites = Names(O, TEXT("prerequisites"));
		Q.PrerequisitesAny = Names(O, TEXT("prerequisitesAny"));
		Q.ExclusiveWith = Names(O, TEXT("exclusiveWith"));
		const TSharedPtr<FJsonObject>* Txt = nullptr;
		if (O->TryGetObjectField(TEXT("text"), Txt))
		{
			(*Txt)->TryGetStringField(TEXT("intro"), Q.Intro);
			(*Txt)->TryGetStringField(TEXT("done"), Q.Done);
		}
		const TSharedPtr<FJsonObject>* Rw = nullptr;
		if (O->TryGetObjectField(TEXT("rewards"), Rw))
		{
			(*Rw)->TryGetNumberField(TEXT("xp"), Q.Xp);
			(*Rw)->TryGetNumberField(TEXT("copper"), Q.Copper);
			const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
			if ((*Rw)->TryGetArrayField(TEXT("items"), Items))
			{
				for (const TSharedPtr<FJsonValue>& V : *Items)
				{
					const TSharedPtr<FJsonObject>* IO = nullptr;
					if (V->TryGetObject(IO))
					{
						int32 C = 1;
						(*IO)->TryGetNumberField(TEXT("count"), C);
						Q.RewardItems.Add({ FName(*(*IO)->GetStringField(TEXT("item"))), C });
					}
					else
					{
						Q.RewardItems.Add({ FName(*V->AsString()), 1 });
					}
				}
			}
		}
		const TArray<TSharedPtr<FJsonValue>>* Objs = nullptr;
		if (O->TryGetArrayField(TEXT("objectives"), Objs))
		{
			for (const TSharedPtr<FJsonValue>& V : *Objs)
			{
				const TSharedPtr<FJsonObject> J = V->AsObject();
				FPortalisQuestObjective Ob;
				Ob.Type = FName(*J->GetStringField(TEXT("type")));
				for (const TCHAR* F : { TEXT("creature"), TEXT("item"), TEXT("npc"), TEXT("zone"), TEXT("recipe"), TEXT("dungeon"), TEXT("teleport") })
				{
					FString S;
					if (J->TryGetStringField(F, S) && Ob.Target.IsNone())
					{
						Ob.Target = FName(*S);
					}
				}
				FString Npc;
				if (J->TryGetStringField(TEXT("npc"), Npc)) { Ob.Npc = FName(*Npc); }
				J->TryGetStringField(TEXT("place"), Ob.Place);
				J->TryGetNumberField(TEXT("count"), Ob.Count);
				Ob.Count = FMath::Max(1, Ob.Count);
				const int32 Index = Q.Objectives.Add(Ob);
				if (Ob.Type == TEXT("toeten")) { ByCreature.Add(Ob.Target, { Q.Id, Index }); }
				else if (Ob.Type == TEXT("sammeln") || Ob.Type == TEXT("abgeben")) { ByItem.Add(Ob.Target, { Q.Id, Index }); }
				else if (Ob.Type == TEXT("sprechen")) { ByTalk.Add(Ob.Target, { Q.Id, Index }); }
			}
		}
		ByGiver.Add(Q.Giver, Q.Id);
		ByTurnIn.Add(Q.TurnIn, Q.Id);
		Defs.Add(Q.Id, MoveTemp(Q));
	}
	UE_LOG(LogPortalis, Display, TEXT("[Quests] %d Quests geladen (Index: %d Geber, %d Gegnerarten, %d Gegenstände, %d Gesprächspartner)"),
		Defs.Num(), ByGiver.Num(), ByCreature.Num(), ByItem.Num(), ByTalk.Num());
}

void UPortalisQuestSubsystem::LoadState()
{
	Active.Reset();
	Done.Reset();
	LoadedSection = PortalisCharacters::Section();
	FString A, D;
	GConfig->GetString(*LoadedSection, TEXT("Quests"), A, GGameUserSettingsIni);
	GConfig->GetString(*LoadedSection, TEXT("QuestsFertig"), D, GGameUserSettingsIni);
	// Quests=id:verfolgt:p1|p2;id2:…   QuestsFertig=id,id2
	TArray<FString> Parts;
	A.ParseIntoArray(Parts, TEXT(";"));
	for (const FString& P : Parts)
	{
		TArray<FString> F;
		P.ParseIntoArray(F, TEXT(":"), false);
		const FName Id(*F[0]);
		const FPortalisQuestDef* Q = Defs.Find(Id);
		if (!Q)
		{
			continue;
		}
		FPortalisQuestState S;
		S.bTracked = F.Num() < 2 || F[1] != TEXT("0");
		S.Progress.Init(0, Q->Objectives.Num());
		if (F.Num() > 2)
		{
			TArray<FString> Pr;
			F[2].ParseIntoArray(Pr, TEXT("|"), false);
			for (int32 i = 0; i < FMath::Min(Pr.Num(), S.Progress.Num()); ++i)
			{
				S.Progress[i] = FCString::Atoi(*Pr[i]);
			}
		}
		Active.Add(Id, S);
	}
	TArray<FString> DoneIds;
	D.ParseIntoArray(DoneIds, TEXT(","));
	for (const FString& Id : DoneIds)
	{
		Done.Add(FName(*Id));
	}
	UE_LOG(LogPortalis, Display, TEXT("[Quests] Stand von %s: %d angenommen, %d erledigt"), *LoadedSection, Active.Num(), Done.Num());
	OnChanged.Broadcast();
}

void UPortalisQuestSubsystem::SaveState()
{
	if (LoadedSection.IsEmpty())
	{
		return;
	}
	TArray<FString> Parts;
	for (const TPair<FName, FPortalisQuestState>& P : Active)
	{
		TArray<FString> Pr;
		for (int32 V : P.Value.Progress) { Pr.Add(FString::FromInt(V)); }
		Parts.Add(FString::Printf(TEXT("%s:%d:%s"), *P.Key.ToString(), P.Value.bTracked ? 1 : 0, *FString::Join(Pr, TEXT("|"))));
	}
	TArray<FString> DoneIds;
	for (const FName& N : Done) { DoneIds.Add(N.ToString()); }
	GConfig->SetString(*LoadedSection, TEXT("Quests"), *FString::Join(Parts, TEXT(";")), GGameUserSettingsIni);
	GConfig->SetString(*LoadedSection, TEXT("QuestsFertig"), *FString::Join(DoneIds, TEXT(",")), GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

void UPortalisQuestSubsystem::Changed()
{
	SaveState();
	OnChanged.Broadcast();
}

bool UPortalisQuestSubsystem::PrerequisitesMet(const FPortalisQuestDef& Q) const
{
	for (const FName& P : Q.Prerequisites)
	{
		if (!Done.Contains(P)) { return false; }
	}
	if (Q.PrerequisitesAny.Num() > 0 && !Q.PrerequisitesAny.ContainsByPredicate([this](const FName& P) { return Done.Contains(P); }))
	{
		return false;
	}
	for (const FName& X : Q.ExclusiveWith)
	{
		if (Done.Contains(X) || Active.Contains(X)) { return false; }
	}
	return true;
}

TArray<const FPortalisQuestDef*> UPortalisQuestSubsystem::AvailableFrom(FName Npc, int32 PlayerLevel) const
{
	TArray<const FPortalisQuestDef*> Out;
	TArray<FName> Ids;
	ByGiver.MultiFind(Npc, Ids);
	for (const FName& Id : Ids)
	{
		const FPortalisQuestDef& Q = Defs[Id];
		// Wie gewohnt: Quests bis zwei Stufen über der eigenen werden angeboten
		if (!Active.Contains(Id) && !Done.Contains(Id) && Q.Level <= PlayerLevel + 2 && PrerequisitesMet(Q))
		{
			Out.Add(&Q);
		}
	}
	Out.Sort([](const FPortalisQuestDef& A, const FPortalisQuestDef& B) { return A.Level < B.Level; });
	return Out;
}

TArray<const FPortalisQuestDef*> UPortalisQuestSubsystem::CompletableAt(FName Npc) const
{
	TArray<const FPortalisQuestDef*> Out;
	TArray<FName> Ids;
	ByTurnIn.MultiFind(Npc, Ids);
	for (const FName& Id : Ids)
	{
		if (Active.Contains(Id) && IsComplete(Id))
		{
			Out.Add(&Defs[Id]);
		}
	}
	return Out;
}

int32 UPortalisQuestSubsystem::MarkerFor(FName Npc, int32 PlayerLevel) const
{
	if (CompletableAt(Npc).Num() > 0) { return 2; }
	return AvailableFrom(Npc, PlayerLevel).Num() > 0 ? 1 : 0;
}

int32 UPortalisQuestSubsystem::ProgressOf(FName Quest, int32 Objective) const
{
	const FPortalisQuestState* S = Active.Find(Quest);
	const FPortalisQuestDef* Q = Defs.Find(Quest);
	if (!S || !Q || !Q->Objectives.IsValidIndex(Objective))
	{
		return 0;
	}
	const FPortalisQuestObjective& Ob = Q->Objectives[Objective];
	if (Ob.Type == TEXT("sammeln") || Ob.Type == TEXT("abgeben"))
	{
		// Gesammeltes zählt, solange es in den Taschen liegt (wie gewohnt)
		const UPortalisInventorySubsystem* Inv = GetGameInstance()->GetSubsystem<UPortalisInventorySubsystem>();
		return Inv ? FMath::Min(Ob.Count, const_cast<UPortalisInventorySubsystem*>(Inv)->CountOf(Ob.Target)) : 0;
	}
	return FMath::Min(Ob.Count, S->Progress.IsValidIndex(Objective) ? S->Progress[Objective] : 0);
}

bool UPortalisQuestSubsystem::IsObjectiveDone(FName Quest, int32 Objective) const
{
	const FPortalisQuestDef* Q = Defs.Find(Quest);
	return Q && Q->Objectives.IsValidIndex(Objective) && ProgressOf(Quest, Objective) >= Q->Objectives[Objective].Count;
}

bool UPortalisQuestSubsystem::IsComplete(FName Quest) const
{
	const FPortalisQuestDef* Q = Defs.Find(Quest);
	if (!Q || !Active.Contains(Quest))
	{
		return false;
	}
	for (int32 i = 0; i < Q->Objectives.Num(); ++i)
	{
		const FName T = Q->Objectives[i].Type;
		// Ziele, für die es das System noch nicht gibt, halten die Quest nicht auf (Handwerk, Dungeons, Tore folgen)
		const bool bNotYet = T == TEXT("herstellen") || T == TEXT("dungeon-betreten") || T == TEXT("teleportieren");
		if (!bNotYet && !IsObjectiveDone(Quest, i))
		{
			return false;
		}
	}
	return true;
}

bool UPortalisQuestSubsystem::Accept(FName Quest)
{
	const FPortalisQuestDef* Q = Defs.Find(Quest);
	if (!Q || Active.Contains(Quest) || Done.Contains(Quest))
	{
		return false;
	}
	FPortalisQuestState S;
	S.Progress.Init(0, Q->Objectives.Num());
	int32 Tracked = 0;
	for (const TPair<FName, FPortalisQuestState>& P : Active) { Tracked += P.Value.bTracked ? 1 : 0; }
	S.bTracked = Tracked < MaxTracked();
	Active.Add(Quest, S);
	UE_LOG(LogPortalis, Display, TEXT("[Quests] angenommen: %s"), *Quest.ToString());
	if (Notify) { Notify(FText::Format(LOCTEXT("Angenommen", "Quest angenommen: {0}"), Q->Name)); }
	Changed();
	return true;
}

bool UPortalisQuestSubsystem::Complete(FName Quest, UWorld* World)
{
	const FPortalisQuestDef* Q = Defs.Find(Quest);
	if (!Q || !IsComplete(Quest))
	{
		return false;
	}
	UPortalisInventorySubsystem* Inv = GetGameInstance()->GetSubsystem<UPortalisInventorySubsystem>();
	for (const FPortalisQuestObjective& Ob : Q->Objectives)
	{
		if (Inv && (Ob.Type == TEXT("sammeln") || Ob.Type == TEXT("abgeben")))
		{
			Inv->Remove(Ob.Target, Ob.Count);   // Gesammeltes wird abgegeben
		}
	}
	Active.Remove(Quest);
	Done.Add(Quest);
	if (Inv)
	{
		for (const TPair<FName, int32>& It : Q->RewardItems) { Inv->Add(It.Key, It.Value); }
	}
	if (UPortalisCombatSubsystem* C = World ? World->GetSubsystem<UPortalisCombatSubsystem>() : nullptr)
	{
		C->GrantXp(Q->Xp);
	}
	UE_LOG(LogPortalis, Display, TEXT("[Quests] abgeschlossen: %s (+%d EP)"), *Quest.ToString(), Q->Xp);
	if (Notify) { Notify(FText::Format(LOCTEXT("Fertig", "Quest abgeschlossen: {0}  (+{1} EP)"), Q->Name, FText::AsNumber(Q->Xp))); }
	Changed();
	return true;
}

void UPortalisQuestSubsystem::Abandon(FName Quest)
{
	if (Active.Remove(Quest) > 0)
	{
		UE_LOG(LogPortalis, Display, TEXT("[Quests] abgebrochen: %s"), *Quest.ToString());
		Changed();
	}
}

void UPortalisQuestSubsystem::SetTracked(FName Quest, bool bTracked)
{
	if (FPortalisQuestState* S = Active.Find(Quest))
	{
		S->bTracked = bTracked;
		Changed();
	}
}

int32 UPortalisQuestSubsystem::MaxTracked()
{
	return FMath::Max(1, CVarMaxTracked.GetValueOnGameThread());
}

void UPortalisQuestSubsystem::Count(const TMultiMap<FName, TPair<FName, int32>>& Index, FName Key, FName Type, int32 Amount)
{
	TArray<TPair<FName, int32>> Hits;
	Index.MultiFind(Key, Hits);
	bool bAny = false;
	for (const TPair<FName, int32>& H : Hits)
	{
		FPortalisQuestState* S = Active.Find(H.Key);
		const FPortalisQuestDef* Q = Defs.Find(H.Key);
		if (!S || !Q || Q->Objectives[H.Value].Type != Type || !S->Progress.IsValidIndex(H.Value))
		{
			continue;
		}
		const int32 Need = Q->Objectives[H.Value].Count;
		if (S->Progress[H.Value] >= Need)
		{
			continue;
		}
		S->Progress[H.Value] = FMath::Min(Need, S->Progress[H.Value] + Amount);
		bAny = true;
		if (Notify)
		{
			Notify(FText::Format(LOCTEXT("Fortschritt", "{0}: {1}/{2}"), Describe(Q->Objectives[H.Value]), FText::AsNumber(S->Progress[H.Value]), FText::AsNumber(Need)));
		}
	}
	if (bAny)
	{
		Changed();
	}
}

void UPortalisQuestSubsystem::OnKill(FName Creature)
{
	Count(ByCreature, CreatureAlias(Creature), TEXT("toeten"), 1);
}

void UPortalisQuestSubsystem::OnTalk(FName Npc)
{
	Count(ByTalk, Npc, TEXT("sprechen"), 1);
}

void UPortalisQuestSubsystem::OnReach(FName Zone, const FString& Place)
{
	bool bAny = false;
	for (TPair<FName, FPortalisQuestState>& P : Active)
	{
		const FPortalisQuestDef& Q = Defs[P.Key];
		for (int32 i = 0; i < Q.Objectives.Num(); ++i)
		{
			const FPortalisQuestObjective& Ob = Q.Objectives[i];
			if (Ob.Type == TEXT("erreichen") && Ob.Target == Zone && Ob.Place == Place && P.Value.Progress[i] < Ob.Count)
			{
				P.Value.Progress[i] = Ob.Count;
				bAny = true;
				if (Notify) { Notify(FText::Format(LOCTEXT("Erreicht", "Erreicht: {0}"), FText::FromString(Place))); }
			}
		}
	}
	if (bAny)
	{
		Changed();
	}
}

#undef LOCTEXT_NAMESPACE
