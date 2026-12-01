#include "PortalisInventory.h"
#include "PortalisCharacters.h"
#include "PortalisLog.h"

#include "Dom/JsonObject.h"
#include "HAL/IConsoleManager.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

#define LOCTEXT_NAMESPACE "PortalisInventory"

bool UPortalisInventorySubsystem::bOpen = false;

namespace
{
	FString ContentFile(const TCHAR* Folder, FName Id)
	{
		return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../content-data") / Folder / (Id.ToString() + TEXT(".json")));
	}

	TSharedPtr<FJsonObject> LoadJson(const FString& File)
	{
		FString Text;
		TSharedPtr<FJsonObject> Obj;
		if (FFileHelper::LoadFileToString(Text, *File))
		{
			FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Obj);
		}
		return Obj;
	}

	UPortalisInventorySubsystem* Inventory(UWorld* World)
	{
		UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
		return GI ? GI->GetSubsystem<UPortalisInventorySubsystem>() : nullptr;
	}

	// Testhilfen: portalis.Gib <id> [Anzahl], portalis.Beute <gegnerart>
	FAutoConsoleCommandWithWorldAndArgs CmdGive(TEXT("portalis.Gib"), TEXT("Test: Gegenstand in die Taschen legen – portalis.Gib wildbret 3"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UPortalisInventorySubsystem* Inv = Inventory(World); Inv && Args.Num() > 0)
			{
				const int32 Added = Inv->Add(FName(*Args[0]), Args.Num() > 1 ? FCString::Atoi(*Args[1]) : 1);
				UE_LOG(LogPortalis, Display, TEXT("[Taschen] %s × %d eingepackt"), *Args[0], Added);
			}
		}));
	FAutoConsoleCommandWithWorldAndArgs CmdLoot(TEXT("portalis.Beute"), TEXT("Test: Beute einer Gegnerart würfeln – portalis.Beute strauchdieb"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UPortalisInventorySubsystem* Inv = Inventory(World); Inv && Args.Num() > 0)
			{
				TArray<FPortalisItemStack> Got;
				bool bFull = false;
				const int32 Times = Args.Num() > 1 ? FMath::Clamp(FCString::Atoi(*Args[1]), 1, 100) : 1;
				for (int32 i = 0; i < Times; ++i) { Inv->RollLoot(FName(*Args[0]), Got, bFull); }
				UE_LOG(LogPortalis, Display, TEXT("[Taschen] Beute %s × %d: %d Stapel%s"), *Args[0], Times, Got.Num(), bFull ? TEXT(" (Taschen voll)") : TEXT(""));
			}
		}));
	FAutoConsoleCommandWithWorld CmdBags(TEXT("portalis.Taschen"), TEXT("Taschen öffnen/schließen (wie Taste B)"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld*) { UPortalisInventorySubsystem::SetOpen(!UPortalisInventorySubsystem::IsOpen()); }));
}

FLinearColor FPortalisItemDef::QualityColor() const
{
	// Farben wie üblich in MMOs: weiß, grün, blau, lila
	if (Quality == TEXT("gut")) { return FLinearColor(0.12f, 1.f, 0.f); }
	if (Quality == TEXT("selten")) { return FLinearColor(0.f, 0.44f, 0.87f); }
	if (Quality == TEXT("episch")) { return FLinearColor(0.64f, 0.21f, 0.93f); }
	if (Kind == TEXT("quest")) { return FLinearColor(1.f, 0.82f, 0.f); }
	return FLinearColor(0.92f, 0.92f, 0.92f);
}

FText FPortalisItemDef::QualityName() const
{
	if (Kind == TEXT("quest")) { return LOCTEXT("Quest", "Questgegenstand"); }
	if (Quality == TEXT("gut")) { return LOCTEXT("Gut", "Gut"); }
	if (Quality == TEXT("selten")) { return LOCTEXT("Selten", "Selten"); }
	if (Quality == TEXT("episch")) { return LOCTEXT("Episch", "Episch"); }
	return LOCTEXT("Normal", "Gewöhnlich");
}

const FPortalisItemDef& UPortalisInventorySubsystem::GetItem(FName Id)
{
	if (const FPortalisItemDef* Found = Items.Find(Id))
	{
		return *Found;
	}
	FPortalisItemDef& D = Items.Add(Id);
	D.Id = Id;
	D.Name = FText::FromName(Id);
	if (TSharedPtr<FJsonObject> J = LoadJson(ContentFile(TEXT("items"), Id)))
	{
		D.bValid = true;
		D.Name = FText::FromString(J->GetStringField(TEXT("name")));
		FString Desc;
		if (J->TryGetStringField(TEXT("description"), Desc)) { D.Description = FText::FromString(Desc); }
		J->TryGetStringField(TEXT("quality"), D.Quality);
		J->TryGetStringField(TEXT("kind"), D.Kind);
		J->TryGetNumberField(TEXT("stack"), D.Stack);
		J->TryGetNumberField(TEXT("vendorPrice"), D.VendorPrice);
		D.Stack = FMath::Max(1, D.Stack);
	}
	else
	{
		UE_LOG(LogPortalis, Warning, TEXT("[Taschen] Gegenstand %s fehlt in content-data/items"), *Id.ToString());
	}
	return D;
}

void UPortalisInventorySubsystem::EnsureLoaded()
{
	const FName Char = PortalisCharacters::Active().Id;
	if (LoadedFor == Char && Slots.Num() == BaseSlots)
	{
		return;
	}
	LoadedFor = Char;
	Slots.Init(FPortalisItemStack(), BaseSlots);
	FString Saved;
	GConfig->GetString(*PortalisCharacters::Section(), TEXT("Inventar"), Saved, GGameUserSettingsIni);
	TArray<FString> Parts;
	Saved.ParseIntoArray(Parts, TEXT(","));
	for (int32 i = 0; i < Parts.Num() && i < BaseSlots; ++i)
	{
		FString Id, Count;
		if (Parts[i].Split(TEXT(":"), &Id, &Count) && !Id.IsEmpty())
		{
			Slots[i].Id = FName(*Id);
			Slots[i].Count = FMath::Max(1, FCString::Atoi(*Count));
		}
	}
}

void UPortalisInventorySubsystem::Save()
{
	TArray<FString> Parts;
	for (const FPortalisItemStack& S : Slots)
	{
		Parts.Add(S.Id.IsNone() ? FString() : FString::Printf(TEXT("%s:%d"), *S.Id.ToString(), S.Count));
	}
	GConfig->SetString(*PortalisCharacters::Section(), TEXT("Inventar"), *FString::Join(Parts, TEXT(",")), GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
	OnChanged.Broadcast();
}

const TArray<FPortalisItemStack>& UPortalisInventorySubsystem::GetSlots()
{
	EnsureLoaded();
	return Slots;
}

int32 UPortalisInventorySubsystem::Add(FName Id, int32 Count)
{
	EnsureLoaded();
	const FPortalisItemDef& D = GetItem(Id);
	if (!D.bValid || Count <= 0)
	{
		return 0;
	}
	int32 Left = Count;
	for (FPortalisItemStack& S : Slots)   // erst vorhandene Stapel auffüllen
	{
		if (Left > 0 && S.Id == Id && S.Count < D.Stack)
		{
			const int32 Put = FMath::Min(Left, D.Stack - S.Count);
			S.Count += Put;
			Left -= Put;
		}
	}
	for (FPortalisItemStack& S : Slots)   // dann freie Plätze
	{
		if (Left > 0 && S.Id.IsNone())
		{
			S.Id = Id;
			S.Count = FMath::Min(Left, D.Stack);
			Left -= S.Count;
		}
	}
	if (Left < Count)
	{
		Save();
	}
	return Count - Left;
}

int32 UPortalisInventorySubsystem::CountOf(FName Id)
{
	EnsureLoaded();
	int32 N = 0;
	for (const FPortalisItemStack& S : Slots)
	{
		if (S.Id == Id) { N += S.Count; }
	}
	return N;
}

bool UPortalisInventorySubsystem::Remove(FName Id, int32 Count)
{
	if (CountOf(Id) < Count)
	{
		return false;
	}
	for (int32 i = Slots.Num() - 1; i >= 0 && Count > 0; --i)
	{
		FPortalisItemStack& S = Slots[i];
		if (S.Id == Id)
		{
			const int32 Take = FMath::Min(Count, S.Count);
			S.Count -= Take;
			Count -= Take;
			if (S.Count <= 0) { S = FPortalisItemStack(); }
		}
	}
	Save();
	return true;
}

int32 UPortalisInventorySubsystem::FreeSlots()
{
	EnsureLoaded();
	int32 N = 0;
	for (const FPortalisItemStack& S : Slots)
	{
		if (S.Id.IsNone()) { ++N; }
	}
	return N;
}

void UPortalisInventorySubsystem::RollLoot(FName CreatureId, TArray<FPortalisItemStack>& OutGot, bool& bOutBagsFull)
{
	TSharedPtr<FJsonObject> J = LoadJson(ContentFile(TEXT("creatures"), CreatureId));
	const TArray<TSharedPtr<FJsonValue>>* Loot = nullptr;
	if (!J || !J->TryGetArrayField(TEXT("loot"), Loot))
	{
		return;
	}
	for (const TSharedPtr<FJsonValue>& V : *Loot)
	{
		const TSharedPtr<FJsonObject> E = V->AsObject();
		if (!E)
		{
			continue;
		}
		FString Quest;
		if (E->TryGetStringField(TEXT("quest"), Quest) && !(IsQuestActive && IsQuestActive(FName(*Quest))))
		{
			continue;   // Questbeute nur mit passender aktiver Quest
		}
		double Chance = 1.0;
		E->TryGetNumberField(TEXT("chance"), Chance);
		if (FMath::FRand() >= Chance)
		{
			continue;
		}
		int32 Min = 1, Max = 1;
		E->TryGetNumberField(TEXT("min"), Min);
		E->TryGetNumberField(TEXT("max"), Max);
		const FName Item(*E->GetStringField(TEXT("item")));
		const int32 Want = FMath::RandRange(FMath::Max(1, Min), FMath::Max(Min, Max));
		const int32 Got = Add(Item, Want);
		if (Got > 0)
		{
			OutGot.Add({ Item, Got });
		}
		if (Got < Want)
		{
			bOutBagsFull = true;
		}
	}
}

#undef LOCTEXT_NAMESPACE
