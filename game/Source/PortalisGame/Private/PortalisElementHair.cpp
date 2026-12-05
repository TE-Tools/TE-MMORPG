#include "PortalisElementHair.h"

#include "Components/SkeletalMeshComponent.h"
#include "Dom/JsonObject.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstance.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PortalisLog.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	TAutoConsoleVariable<int32> CVarElementHair(TEXT("portalis.ElementHaare"), 1,
		TEXT("Haare in der Farbe des Volks-Elements (1 = an, 0 = natürliche Haare)"));

	// Haar-Grundmaterialien der Figuren → unsere Kopien mit Element-Leuchten (tools/unreal/haar_materialien.py)
	struct FHairBase { const TCHAR* SourceBase; const TCHAR* Ours; };
	const FHairBase Bases[] = {
		{ TEXT("M_Hair_Cards_Blonde"), TEXT("/Game/Portalis/Materialien/Haare/M_Portalis_Haar_Echo.M_Portalis_Haar_Echo") },
		{ TEXT("M_HairSheet_Master2"), TEXT("/Game/Portalis/Materialien/Haare/M_Portalis_Haar_Paragon.M_Portalis_Haar_Paragon") },
	};

	TSharedPtr<FJsonObject> LoadData()
	{
		FString Text;
		const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../content-data/grafik/haare.json"));
		if (!FFileHelper::LoadFileToString(Text, *File))
		{
			return nullptr;
		}
		TSharedPtr<FJsonObject> Obj;
		return FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Obj) ? Obj : nullptr;
	}

	const TSharedPtr<FJsonObject> PeopleData(FName PeopleId)
	{
		static TSharedPtr<FJsonObject> Data = LoadData();
		const TSharedPtr<FJsonObject>* Peoples = nullptr;
		const TSharedPtr<FJsonObject>* P = nullptr;
		bool bOn = true;
		if (!Data.IsValid() || (Data->TryGetBoolField(TEXT("aktiv"), bOn) && !bOn)
			|| !Data->TryGetObjectField(TEXT("voelker"), Peoples) || !(*Peoples)->TryGetObjectField(PeopleId.ToString().ToLower(), P))
		{
			return nullptr;
		}
		return ((*P)->TryGetBoolField(TEXT("aktiv"), bOn) && !bOn) ? nullptr : *P;
	}

	bool IsHairSlot(const USkeletalMeshComponent* Mesh, int32 Slot)
	{
		const TArray<FName> Names = Mesh->GetMaterialSlotNames();
		FString Key = Names.IsValidIndex(Slot) ? Names[Slot].ToString() : FString();
		if (const UMaterialInterface* M = Mesh->GetMaterial(Slot))
		{
			Key += TEXT(" ") + M->GetName();
		}
		Key = Key.ToLower();
		// Augenbrauen/Wimpern bleiben natürlich
		return Key.Contains(TEXT("hair")) && !Key.Contains(TEXT("brow")) && !Key.Contains(TEXT("lash"));
	}

	/** Alle Werte eines JSON-Objekts als Material-Parameter setzen: Zahl → Skalar, [r,g,b] → Farbe. Unbekannte Namen stören nicht. */
	void SetParams(UMaterialInstanceDynamic* M, const TSharedPtr<FJsonObject>& O)
	{
		if (!O.IsValid())
		{
			return;
		}
		for (const TPair<FString, TSharedPtr<FJsonValue>>& KV : O->Values)
		{
			if (KV.Value->Type == EJson::Number)
			{
				M->SetScalarParameterValue(FName(*KV.Key), (float)KV.Value->AsNumber());
			}
			else if (KV.Value->Type == EJson::Array)
			{
				const TArray<TSharedPtr<FJsonValue>>& A = KV.Value->AsArray();
				if (A.Num() >= 3)
				{
					M->SetVectorParameterValue(FName(*KV.Key), FLinearColor(A[0]->AsNumber(), A[1]->AsNumber(), A[2]->AsNumber(), A.Num() > 3 ? A[3]->AsNumber() : 1.0));
				}
			}
		}
	}
}

void PortalisElementHair::Paint(USkeletalMeshComponent* Mesh, FName PeopleId)
{
	if (!Mesh || CVarElementHair.GetValueOnGameThread() == 0)
	{
		return;
	}
	const TSharedPtr<FJsonObject> P = PeopleData(PeopleId);
	if (!P.IsValid())
	{
		return;
	}
	const TSharedPtr<FJsonObject>* Colors = nullptr;
	const TSharedPtr<FJsonObject>* Glow = nullptr;
	P->TryGetObjectField(TEXT("farben"), Colors);
	P->TryGetObjectField(TEXT("leuchten"), Glow);
	for (int32 i = 0; i < Mesh->GetNumMaterials(); ++i)
	{
		UMaterialInterface* Old = Mesh->GetMaterial(i);
		if (!Old || !IsHairSlot(Mesh, i))
		{
			continue;
		}
		if (const UMaterialInstanceDynamic* Done = Cast<UMaterialInstanceDynamic>(Old); Done && Done->GetName().StartsWith(TEXT("PortalisHaar")))
		{
			continue;   // schon gefärbt
		}
		// Eigene Kopie des Grundmaterials (mit Element-Leuchten) wählen; die Werte der Figur (Texturen, Längen) übernehmen
		UMaterialInterface* Parent = Old;
		const FString BaseName = Old->GetBaseMaterial() ? Old->GetBaseMaterial()->GetName() : FString();
		for (const FHairBase& B : Bases)
		{
			if (BaseName == B.SourceBase)
			{
				if (UMaterialInterface* Ours = LoadObject<UMaterialInterface>(nullptr, B.Ours))
				{
					Parent = Ours;
				}
			}
		}
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Parent, Mesh, MakeUniqueObjectName(Mesh, UMaterialInstanceDynamic::StaticClass(), TEXT("PortalisHaar")));
		if (Parent != Old)
		{
			if (UMaterialInstance* OldInst = Cast<UMaterialInstance>(Old))
			{
				MID->CopyParameterOverrides(OldInst);
			}
		}
		if (Colors)
		{
			SetParams(MID, *Colors);
		}
		if (Glow)
		{
			SetParams(MID, *Glow);
		}
		Mesh->SetMaterial(i, MID);
		UE_LOG(LogPortalis, Display, TEXT("[Haare] %s: %s Platz %d (%s, Grund %s)"), *PeopleId.ToString(), *GetNameSafe(Mesh->GetSkeletalMeshAsset()), i,
			Parent != Old ? TEXT("mit Leuchten") : TEXT("nur Farbe"), *BaseName);
	}
}

void PortalisElementHair::PaintActor(AActor* Look, FName PeopleId)
{
	if (!Look)
	{
		return;
	}
	TArray<USkeletalMeshComponent*> Meshes;
	Look->GetComponents(Meshes);
	for (USkeletalMeshComponent* M : Meshes)
	{
		Paint(M, PeopleId);
	}
}
