#include "PortalisInventory.h"
#include "PortalisCharacters.h"
#include "PortalisDungeons.h"
#include "PortalisLog.h"
#include "Engine/GameInstance.h"

#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Styling/SlateBrush.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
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
	FAutoConsoleCommandWithWorldAndArgs CmdEquip(TEXT("portalis.Anlegen"), TEXT("Test: Gegenstand aus den Taschen anlegen – portalis.Anlegen graufichten-kurzschwert"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			FText Error;
			if (UPortalisInventorySubsystem* Inv = Inventory(World); Inv && Args.Num() > 0 && !Inv->EquipItem(FName(*Args[0]), Error))
			{
				UE_LOG(LogPortalis, Display, TEXT("[Ausrüstung] nicht angelegt: %s"), *Error.ToString());
			}
		}));
	FAutoConsoleCommandWithWorldAndArgs CmdUnequip(TEXT("portalis.Ablegen"), TEXT("Test: Ausrüstungsplatz leeren – portalis.Ablegen brust"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			FText Error;
			if (UPortalisInventorySubsystem* Inv = Inventory(World); Inv && Args.Num() > 0) { Inv->Unequip(FName(*Args[0]), Error); }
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

namespace
{
	FString StatName(const FString& Key)
	{
		static const TMap<FString, FString> Names = {
			{ TEXT("ausdauer"), TEXT("Ausdauer") }, { TEXT("staerke"), TEXT("Stärke") }, { TEXT("intellekt"), TEXT("Intellekt") },
			{ TEXT("wucht"), TEXT("Wucht") }, { TEXT("eile"), TEXT("Eile") }, { TEXT("standfestigkeit"), TEXT("Standfestigkeit") },
			{ TEXT("willenskraft"), TEXT("Willenskraft") }, { TEXT("ruestung"), TEXT("Rüstung") } };
		const FString* N = Names.Find(Key);
		return N ? *N : Key;
	}

	FString SlotName(FName Slot)
	{
		static const TMap<FName, FString> Names = {
			{ TEXT("kopf"), TEXT("Kopf") }, { TEXT("hals"), TEXT("Hals") }, { TEXT("schultern"), TEXT("Schultern") }, { TEXT("ruecken"), TEXT("Rücken") },
			{ TEXT("brust"), TEXT("Brust") }, { TEXT("handgelenke"), TEXT("Handgelenke") }, { TEXT("haende"), TEXT("Hände") }, { TEXT("taille"), TEXT("Taille") },
			{ TEXT("beine"), TEXT("Beine") }, { TEXT("fuesse"), TEXT("Füße") }, { TEXT("ring"), TEXT("Finger") }, { TEXT("haupthand"), TEXT("Waffenhand") },
			{ TEXT("nebenhand"), TEXT("Schildhand") }, { TEXT("zweihand"), TEXT("Zweihändig") } };
		const FString* N = Names.Find(Slot);
		return N ? *N : Slot.ToString();
	}
}

FText FPortalisItemDef::Tooltip(int32 PlayerLevel) const
{
	const FString Nl = FString::Chr(TEXT('\n'));
	FString T = Name.ToString() + Nl + QualityName().ToString();
	if (IsEquipment())
	{
		T += Nl + SlotName(Slot);
		if (!WeaponKind.IsEmpty() && WeaponKind != TEXT("schild")) { T += FString::Printf(TEXT("  ·  %s"), *WeaponKind.Left(1).ToUpper().Append(WeaponKind.Mid(1))); }
		if (ItemLevel > 0) { T += FString::Printf(TEXT("  ·  Gegenstandsstufe %d"), ItemLevel); }
		if (DamageMax > 0.f && WeaponKind != TEXT("schild"))
		{
			T += FString::Printf(TEXT("%s%.0f – %.0f Schaden   (%.1f s)%s%.1f Schaden je Sekunde"), *Nl, DamageMin, DamageMax, Speed, *Nl, Speed > 0.f ? (DamageMin + DamageMax) * 0.5f / Speed : 0.f);
		}
		if (Armor > 0) { T += FString::Printf(TEXT("%s%d Rüstung"), *Nl, Armor); }
		for (const TPair<FString, int32>& S : Stats) { T += FString::Printf(TEXT("%s+%d %s"), *Nl, S.Value, *StatName(S.Key)); }
		if (!EffectText.IsEmpty()) { T += Nl + TEXT("Effekt: ") + EffectText.ToString(); }
		if (RequiredLevel > 1)
		{
			T += FString::Printf(TEXT("%sBenötigt Stufe %d%s"), *Nl, RequiredLevel, RequiredLevel > PlayerLevel ? TEXT("  (zu niedrig!)") : TEXT(""));
		}
	}
	if (!Description.IsEmpty()) { T += Nl + Nl + TEXT("„") + Description.ToString() + TEXT("“"); }
	if (VendorPrice > 0) { T += Nl + Nl + FString::Printf(TEXT("Verkaufswert: %d Kupfer"), VendorPrice); }
	if (IsEquipment()) { T += Nl + TEXT("Rechtsklick: anlegen / ablegen"); }
	return FText::FromString(T);
}

const TArray<TPair<FName, FText>>& UPortalisInventorySubsystem::EquipSlots()
{
	static const TArray<TPair<FName, FText>> List = {
		{ TEXT("kopf"), LOCTEXT("SKopf", "Kopf") }, { TEXT("hals"), LOCTEXT("SHals", "Hals") },
		{ TEXT("schultern"), LOCTEXT("SSchultern", "Schultern") }, { TEXT("ruecken"), LOCTEXT("SRuecken", "Rücken") },
		{ TEXT("brust"), LOCTEXT("SBrust", "Brust") }, { TEXT("handgelenke"), LOCTEXT("SHandgelenke", "Handgelenke") },
		{ TEXT("haende"), LOCTEXT("SHaende", "Hände") }, { TEXT("taille"), LOCTEXT("STaille", "Taille") },
		{ TEXT("beine"), LOCTEXT("SBeine", "Beine") }, { TEXT("fuesse"), LOCTEXT("SFuesse", "Füße") },
		{ TEXT("ring1"), LOCTEXT("SRing1", "Finger 1") }, { TEXT("ring2"), LOCTEXT("SRing2", "Finger 2") },
		{ TEXT("haupthand"), LOCTEXT("SHaupthand", "Waffenhand") }, { TEXT("nebenhand"), LOCTEXT("SNebenhand", "Schildhand") },
	};
	return List;
}

FName UPortalisInventorySubsystem::GetEquipped(FName EquipSlot)
{
	EnsureLoaded();
	const FName* Found = Equipped.Find(EquipSlot);
	return Found ? *Found : NAME_None;
}

bool UPortalisInventorySubsystem::EquipItem(FName ItemId, FText& OutError)
{
	EnsureLoaded();
	const int32 Index = Slots.IndexOfByPredicate([ItemId](const FPortalisItemStack& S) { return S.Id == ItemId; });
	if (Index == INDEX_NONE)
	{
		OutError = LOCTEXT("NichtInTaschen", "Der Gegenstand ist nicht in deinen Taschen.");
		return false;
	}
	return EquipFromBag(Index, OutError);
}

bool UPortalisInventorySubsystem::EquipFromBag(int32 BagIndex, FText& OutError)
{
	EnsureLoaded();
	if (!Slots.IsValidIndex(BagIndex) || Slots[BagIndex].Id.IsNone())
	{
		return false;
	}
	const FName ItemId = Slots[BagIndex].Id;
	const FPortalisItemDef& D = GetItem(ItemId);
	if (!D.IsEquipment())
	{
		OutError = LOCTEXT("KeineAusruestung", "Das kann man nicht anlegen.");
		return false;
	}
	const int32 Level = PortalisCharacters::LevelOf(PortalisCharacters::Active().Id);
	if (D.RequiredLevel > Level)
	{
		OutError = FText::Format(LOCTEXT("StufeZuNiedrig", "Dafür brauchst du Stufe {0}."), FText::AsNumber(D.RequiredLevel));
		return false;
	}
	// Zielplatz bestimmen
	FName Target = D.Slot;
	TArray<FName> AlsoFree;   // Plätze, die zusätzlich frei werden müssen
	if (D.Slot == TEXT("ring")) { Target = GetEquipped(TEXT("ring1")).IsNone() || !GetEquipped(TEXT("ring2")).IsNone() ? FName(TEXT("ring1")) : FName(TEXT("ring2")); }
	else if (D.Slot == TEXT("zweihand")) { Target = TEXT("haupthand"); AlsoFree.Add(TEXT("nebenhand")); }
	else if (D.Slot == TEXT("nebenhand"))
	{
		const FName Main = GetEquipped(TEXT("haupthand"));
		if (!Main.IsNone() && GetItem(Main).Slot == TEXT("zweihand")) { AlsoFree.Add(TEXT("haupthand")); }
	}
	// Platz in den Taschen für alles, was abgelegt wird (der Taschenplatz des neuen Gegenstands wird frei)
	int32 Needed = 0;
	for (const FName& S : AlsoFree) { if (!GetEquipped(S).IsNone()) { ++Needed; } }
	if (Needed > FreeSlots() + (Slots[BagIndex].Count == 1 && GetEquipped(Target).IsNone() ? 1 : 0))
	{
		OutError = LOCTEXT("TaschenVoll", "Deine Taschen sind voll.");
		return false;
	}
	// Gegenstand aus den Taschen nehmen
	FPortalisItemStack& Bag = Slots[BagIndex];
	--Bag.Count;
	if (Bag.Count <= 0) { Bag = FPortalisItemStack(); }
	// Bisherigen Gegenstand am Zielplatz in die Taschen (bevorzugt an dieselbe Stelle)
	const FName Old = GetEquipped(Target);
	if (!Old.IsNone())
	{
		if (Slots[BagIndex].Id.IsNone()) { Slots[BagIndex] = { Old, 1 }; }
		else { Add(Old, 1); }
	}
	for (const FName& S : AlsoFree)
	{
		const FName Extra = GetEquipped(S);
		if (!Extra.IsNone()) { Add(Extra, 1); Equipped.Remove(S); }
	}
	Equipped.Add(Target, ItemId);
	UE_LOG(LogPortalis, Display, TEXT("[Ausrüstung] angelegt: %s → %s"), *ItemId.ToString(), *Target.ToString());
	Save();
	return true;
}

bool UPortalisInventorySubsystem::Unequip(FName EquipSlot, FText& OutError)
{
	EnsureLoaded();
	const FName Item = GetEquipped(EquipSlot);
	if (Item.IsNone())
	{
		return false;
	}
	if (FreeSlots() == 0 && CountOf(Item) == 0)
	{
		OutError = LOCTEXT("TaschenVollAb", "Deine Taschen sind voll.");
		return false;
	}
	Equipped.Remove(EquipSlot);
	if (Add(Item, 1) == 0)
	{
		Equipped.Add(EquipSlot, Item);
		OutError = LOCTEXT("TaschenVollAb2", "Deine Taschen sind voll.");
		return false;
	}
	UE_LOG(LogPortalis, Display, TEXT("[Ausrüstung] abgelegt: %s"), *Item.ToString());
	Save();
	return true;
}

FName UPortalisInventorySubsystem::IconOf(const FPortalisItemDef& D)
{
	if (D.IsEquipment())
	{
		if (D.Slot == TEXT("zweihand")) { return D.WeaponKind == TEXT("stab") ? FName(TEXT("stab")) : FName(TEXT("axt")); }
		if (D.Slot == TEXT("haupthand")) { return D.WeaponKind == TEXT("stab") ? FName(TEXT("stab")) : FName(TEXT("schwert")); }
		if (D.Slot == TEXT("nebenhand")) { return TEXT("schild"); }
		static const TSet<FName> Direct = { TEXT("kopf"), TEXT("schultern"), TEXT("brust"), TEXT("haende"), TEXT("handgelenke"), TEXT("taille"),
			TEXT("beine"), TEXT("fuesse"), TEXT("ruecken"), TEXT("hals"), TEXT("ring") };
		return Direct.Contains(D.Slot) ? D.Slot : FName(TEXT("sonstiges"));
	}
	if (D.Kind == TEXT("quest")) { return TEXT("quest"); }
	if (D.Kind == TEXT("nahrung")) { return TEXT("nahrung"); }
	const FString N = D.Id.ToString();
	auto Has = [&N](std::initializer_list<const TCHAR*> Words) { for (const TCHAR* W : Words) { if (N.Contains(W)) { return true; } } return false; };
	if (Has({ TEXT("tasche"), TEXT("beutel") })) { return TEXT("tasche"); }
	if (Has({ TEXT("splitter"), TEXT("kristall"), TEXT("edelstein"), TEXT("perle"), TEXT("amethyst"), TEXT("rubin"), TEXT("saphir"), TEXT("smaragd") })) { return TEXT("edelstein"); }
	if (Has({ TEXT("erz"), TEXT("barren"), TEXT("brocken"), TEXT("stein"), TEXT("obsidian"), TEXT("schlacke") })) { return TEXT("erz"); }
	if (Has({ TEXT("kraut"), TEXT("blume"), TEXT("bluete"), TEXT("blatt"), TEXT("wurzel"), TEXT("pilz"), TEXT("moos"), TEXT("distel") })) { return TEXT("kraut"); }
	if (Has({ TEXT("leinen"), TEXT("stoff"), TEXT("tuch"), TEXT("wolle"), TEXT("fell"), TEXT("leder"), TEXT("haut"), TEXT("seide"), TEXT("garn") })) { return TEXT("stoff"); }
	if (Has({ TEXT("fleisch"), TEXT("wildbret"), TEXT("fisch"), TEXT("brot"), TEXT("ei") })) { return TEXT("nahrung"); }
	return TEXT("sonstiges");
}

const FSlateBrush* UPortalisInventorySubsystem::IconBrush(const FPortalisItemDef& D)
{
	const FName Icon = IconOf(D);
	if (const TSharedPtr<FSlateBrush>* Found = IconBrushes.Find(Icon))
	{
		return Found->Get();
	}
	TSharedPtr<FSlateBrush> Brush;
	const FString File = FPaths::ProjectContentDir() / TEXT("Slate/Gegenstaende") / (Icon.ToString() + TEXT(".png"));
	if (UTexture2D* Tex = FPaths::FileExists(File) ? FImageUtils::ImportFileAsTexture2D(File) : nullptr)
	{
		IconTextures.Add(Tex);
		Brush = MakeShared<FSlateBrush>();
		Brush->SetResourceObject(Tex);
		Brush->ImageSize = FVector2D(128, 128);
	}
	IconBrushes.Add(Icon, Brush);
	return Brush.Get();
}

int64 UPortalisInventorySubsystem::GetMoney()
{
	EnsureLoaded();
	return Money;
}

void UPortalisInventorySubsystem::AddMoney(int64 Copper)
{
	EnsureLoaded();
	if (Copper <= 0) { return; }
	Money += Copper;
	Save();
}

bool UPortalisInventorySubsystem::SpendMoney(int64 Copper)
{
	EnsureLoaded();
	if (Copper < 0 || Money < Copper) { return false; }
	Money -= Copper;
	Save();
	return true;
}

FString UPortalisInventorySubsystem::FormatMoney(int64 Copper)
{
	const int64 G = Copper / 10000, S = (Copper / 100) % 100, K = Copper % 100;
	FString R;
	if (G > 0) { R += FString::Printf(TEXT("%lld G "), G); }
	if (G > 0 || S > 0) { R += FString::Printf(TEXT("%lld S "), S); }
	R += FString::Printf(TEXT("%lld K"), K);
	return R;
}

int64 UPortalisInventorySubsystem::SellFromBag(int32 BagIndex, FText& OutError)
{
	EnsureLoaded();
	if (!Slots.IsValidIndex(BagIndex) || Slots[BagIndex].Id.IsNone()) { return 0; }
	const FPortalisItemStack Stack = Slots[BagIndex];
	const FPortalisItemDef& D = GetItem(Stack.Id);
	if (D.VendorPrice <= 0 || D.Kind == TEXT("quest"))
	{
		OutError = LOCTEXT("Unverkaeuflich", "Das kauft dir kein Händler ab.");
		return 0;
	}
	const int64 Price = (int64)D.VendorPrice * Stack.Count;
	Slots[BagIndex] = FPortalisItemStack();
	Money += Price;
	BuyBackList.Insert(TPair<FPortalisItemStack, int64>(Stack, Price), 0);
	if (BuyBackList.Num() > 8) { BuyBackList.SetNum(8); }
	UE_LOG(LogPortalis, Display, TEXT("[Händler] verkauft: %s × %d für %lld Kupfer"), *Stack.Id.ToString(), Stack.Count, Price);
	Save();
	return Price;
}

bool UPortalisInventorySubsystem::Buy(FName ItemId, FText& OutError)
{
	EnsureLoaded();
	const FPortalisItemDef& D = GetItem(ItemId);
	const int64 Price = BuyPrice(D);
	if (Money < Price) { OutError = LOCTEXT("ZuWenigGeld", "Dafür reicht dein Geld nicht."); return false; }
	if (Add(ItemId, 1) == 0) { OutError = LOCTEXT("TaschenVollKauf", "Deine Taschen sind voll."); return false; }
	Money -= Price;
	UE_LOG(LogPortalis, Display, TEXT("[Händler] gekauft: %s für %lld Kupfer"), *ItemId.ToString(), Price);
	Save();
	return true;
}

bool UPortalisInventorySubsystem::BuyBack(int32 Index, FText& OutError)
{
	EnsureLoaded();
	if (!BuyBackList.IsValidIndex(Index)) { return false; }
	const TPair<FPortalisItemStack, int64> Entry = BuyBackList[Index];
	if (Money < Entry.Value) { OutError = LOCTEXT("ZuWenigGeldRueck", "Dafür reicht dein Geld nicht."); return false; }
	if (Add(Entry.Key.Id, Entry.Key.Count) < Entry.Key.Count) { OutError = LOCTEXT("TaschenVollRueck", "Deine Taschen sind voll."); return false; }
	Money -= Entry.Value;
	BuyBackList.RemoveAt(Index);
	Save();
	return true;
}

TMap<FString, int32> UPortalisInventorySubsystem::GetEquippedStats()
{
	EnsureLoaded();
	TMap<FString, int32> Sum;
	for (const TPair<FName, FName>& E : Equipped)
	{
		const FPortalisItemDef& D = GetItem(E.Value);
		if (D.Armor > 0) { Sum.FindOrAdd(TEXT("ruestung")) += D.Armor; }
		for (const TPair<FString, int32>& S : D.Stats) { Sum.FindOrAdd(S.Key) += S.Value; }
	}
	return Sum;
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
		const TSharedPtr<FJsonObject>* Eq = nullptr;
		if (J->TryGetObjectField(TEXT("equipment"), Eq))
		{
			FString SlotName;
			(*Eq)->TryGetStringField(TEXT("slot"), SlotName);
			D.Slot = FName(*SlotName);
			(*Eq)->TryGetNumberField(TEXT("itemLevel"), D.ItemLevel);
			(*Eq)->TryGetNumberField(TEXT("requiredLevel"), D.RequiredLevel);
			(*Eq)->TryGetNumberField(TEXT("armor"), D.Armor);
			const TSharedPtr<FJsonObject>* Stats = nullptr;
			if ((*Eq)->TryGetObjectField(TEXT("stats"), Stats))
			{
				for (const auto& KV : (*Stats)->Values) { D.Stats.Add(TPair<FString, int32>(KV.Key, (int32)KV.Value->AsNumber())); }
			}
			const TSharedPtr<FJsonObject>* Weapon = nullptr;
			if ((*Eq)->TryGetObjectField(TEXT("weapon"), Weapon))
			{
				(*Weapon)->TryGetStringField(TEXT("kind"), D.WeaponKind);
				double V = 0.0;
				if ((*Weapon)->TryGetNumberField(TEXT("min"), V)) { D.DamageMin = V; }
				if ((*Weapon)->TryGetNumberField(TEXT("max"), V)) { D.DamageMax = V; }
				if ((*Weapon)->TryGetNumberField(TEXT("speed"), V)) { D.Speed = V; }
			}
			const TSharedPtr<FJsonObject>* Effect = nullptr;
			FString EffectText;
			if ((*Eq)->TryGetObjectField(TEXT("effect"), Effect) && (*Effect)->TryGetStringField(TEXT("text"), EffectText)) { D.EffectText = FText::FromString(EffectText); }
		}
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
	Money = 0;
	FString MoneyStr;
	if (GConfig->GetString(*PortalisCharacters::Section(), TEXT("Geld"), MoneyStr, GGameUserSettingsIni)) { Money = FCString::Atoi64(*MoneyStr); }
	BuyBackList.Reset();
	Equipped.Reset();
	FString Gear;
	GConfig->GetString(*PortalisCharacters::Section(), TEXT("Ausruestung"), Gear, GGameUserSettingsIni);
	TArray<FString> GearParts;
	Gear.ParseIntoArray(GearParts, TEXT(","));
	for (const FString& G : GearParts)
	{
		FString SlotKey, Item;
		if (G.Split(TEXT(":"), &SlotKey, &Item) && !SlotKey.IsEmpty() && !Item.IsEmpty())
		{
			Equipped.Add(FName(*SlotKey), FName(*Item));
		}
	}
	GiveStarterGear();
}

void UPortalisInventorySubsystem::GiveStarterGear()
{
	// Startausrüstung Stufe 1, einmal je Charakter (Thomas, 01.12.: „Kopf, Brust, Beine, Füße und Waffe sollte jeder am Anfang haben;
	// Nahkampf und Tank mit Schwert, Tank mit Schwert und Schild, Fernkampf mit Zauberstab bzw. großem Stab, genau wie Heiler“).
	// Füllt nur leere Plätze – schon Angelegtes bleibt.
	const FString Section = PortalisCharacters::Section();
	bool bDone = false;
	GConfig->GetBool(*Section, TEXT("Startausruestung"), bDone, GGameUserSettingsIni);
	if (bDone || PortalisCharacters::Active().Id.IsNone())
	{
		return;
	}
	const FName Spec = PortalisCharacters::Active().ClassId;
	const bool bPlate = Spec == TEXT("tank") || Spec == TEXT("nahkampf");
	TArray<TPair<FName, FName>> Gear;
	auto Put = [&Gear](const TCHAR* Slot, const TCHAR* Item) { Gear.Add(TPair<FName, FName>(FName(Slot), FName(Item))); };
	if (bPlate)
	{
		Put(TEXT("kopf"), TEXT("rekrutenhelm"));
		Put(TEXT("brust"), TEXT("rekrutenpanzer"));
		Put(TEXT("beine"), TEXT("rekrutenbeinschienen"));
		Put(TEXT("fuesse"), TEXT("rekrutenstiefel"));
		if (Spec == TEXT("tank"))
		{
			Put(TEXT("haupthand"), TEXT("rekrutenschwert"));
			Put(TEXT("nebenhand"), TEXT("rekrutenschild"));
		}
		else
		{
			Put(TEXT("haupthand"), TEXT("rekrutenzweihaender"));
		}
	}
	else
	{
		Put(TEXT("kopf"), TEXT("novizenkapuze"));
		Put(TEXT("brust"), TEXT("novizenrobe"));
		Put(TEXT("beine"), TEXT("novizenhose"));
		Put(TEXT("fuesse"), TEXT("novizenschuhe"));
		Put(TEXT("haupthand"), Spec == TEXT("heiler") ? TEXT("novizenstab") : TEXT("lehrlingsstab"));
	}
	for (const TPair<FName, FName>& G : Gear)
	{
		if (!Equipped.Contains(G.Key) && GetItem(G.Value).IsEquipment())
		{
			Equipped.Add(G.Key, G.Value);
		}
	}
	GConfig->SetBool(*Section, TEXT("Startausruestung"), true, GGameUserSettingsIni);
	UE_LOG(LogPortalis, Display, TEXT("[Ausrüstung] Startausrüstung (%s) angelegt"), *Spec.ToString());
	Save();
}

void UPortalisInventorySubsystem::Save()
{
	TArray<FString> Parts;
	for (const FPortalisItemStack& S : Slots)
	{
		Parts.Add(S.Id.IsNone() ? FString() : FString::Printf(TEXT("%s:%d"), *S.Id.ToString(), S.Count));
	}
	GConfig->SetString(*PortalisCharacters::Section(), TEXT("Inventar"), *FString::Join(Parts, TEXT(",")), GGameUserSettingsIni);
	TArray<FString> GearParts;
	for (const TPair<FName, FName>& E : Equipped) { GearParts.Add(E.Key.ToString() + TEXT(":") + E.Value.ToString()); }
	GConfig->SetString(*PortalisCharacters::Section(), TEXT("Ausruestung"), *FString::Join(GearParts, TEXT(",")), GGameUserSettingsIni);
	GConfig->SetString(*PortalisCharacters::Section(), TEXT("Geld"), *FString::Printf(TEXT("%lld"), Money), GGameUserSettingsIni);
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

void UPortalisInventorySubsystem::RollLootList(FName CreatureId, TArray<FPortalisItemStack>& Out) const
{
	auto Put = [&Out](FName Item, int32 Count)
	{
		if (Count > 0) { Out.Add({ Item, Count }); }
	};
	TSharedPtr<FJsonObject> J = LoadJson(ContentFile(TEXT("creatures"), CreatureId));
	const TArray<TSharedPtr<FJsonValue>>* Loot = nullptr;
	if (!J || !J->TryGetArrayField(TEXT("loot"), Loot) || Loot->Num() == 0)
	{
		// Bosse haben ihre Beute nur in content-data/dungeons (bosses[].loot.normal). Persönliche Beute
		// (Thomas 04.12.): nicht jeder Boss gibt einen Gegenstand, sondern nur mit 30 % Chance – Splitter immer.
		// Andere Gegner ohne Beuteliste (z. B. Wildschwein): mit 50 % ein Splitter.
		TArray<FString> BossItems;
		bool bBoss = false;
		// Heroische Instanz: Beute aus loot.heroisch (PortalisDungeons.h)
		const bool bHeroic = UPortalisDungeonSubsystem::IsHeroic(GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr);
		TArray<FString> Files;
		const FString Dir = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../content-data/dungeons"));
		IFileManager::Get().FindFiles(Files, *(Dir / TEXT("*.json")), true, false);
		for (const FString& F : Files)
		{
			const TSharedPtr<FJsonObject> D = LoadJson(Dir / F);
			const TArray<TSharedPtr<FJsonValue>>* Bosses = nullptr;
			if (!D || !D->TryGetArrayField(TEXT("bosses"), Bosses))
			{
				continue;
			}
			for (const TSharedPtr<FJsonValue>& B : *Bosses)
			{
				const TSharedPtr<FJsonObject>* BL = nullptr;
				const TSharedPtr<FJsonObject> BO = B->AsObject();
				if (BO && BO->GetStringField(TEXT("id")) == CreatureId.ToString())
				{
					bBoss = true;
					if (BO->TryGetObjectField(TEXT("loot"), BL))
					{
						if (!bHeroic || !(*BL)->TryGetStringArrayField(TEXT("heroisch"), BossItems) || BossItems.Num() == 0)
						{
							(*BL)->TryGetStringArrayField(TEXT("normal"), BossItems);
						}
					}
				}
			}
		}
		if (bBoss)
		{
			if (BossItems.Num() && FMath::FRand() < BossItemChance)
			{
				Put(FName(*BossItems[FMath::RandRange(0, BossItems.Num() - 1)]), 1);
			}
			Put(TEXT("amethyst-splitter-2"), bHeroic ? FMath::RandRange(2, 4) : FMath::RandRange(1, 3));
		}
		else if (FMath::FRand() < 0.5f)
		{
			Put(TEXT("amethyst-splitter-3"), 1);
		}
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
		Put(FName(*E->GetStringField(TEXT("item"))), FMath::RandRange(FMath::Max(1, Min), FMath::Max(Min, Max)));
	}
}

void UPortalisInventorySubsystem::RollLoot(FName CreatureId, TArray<FPortalisItemStack>& OutGot, bool& bOutBagsFull)
{
	TArray<FPortalisItemStack> Rolled;
	RollLootList(CreatureId, Rolled);
	for (const FPortalisItemStack& S : Rolled)
	{
		const int32 Got = Add(S.Id, S.Count);
		if (Got > 0) { OutGot.Add({ S.Id, Got }); }
		if (Got < S.Count) { bOutBagsFull = true; }
	}
}

#undef LOCTEXT_NAMESPACE
