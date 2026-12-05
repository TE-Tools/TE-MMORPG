#include "PortalisNpcLook.h"
#include "PortalisLog.h"

#include "Components/SkeletalMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/Texture.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	TSharedPtr<FJsonObject> LoadContent(const FString& Relative)
	{
		FString Text;
		const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../content-data") / Relative);
		TSharedPtr<FJsonObject> Obj;
		if (FFileHelper::LoadFileToString(Text, *File))
		{
			FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Obj);
		}
		return Obj;
	}

	const TSharedPtr<FJsonObject>& LookData()
	{
		static TSharedPtr<FJsonObject> Data = LoadContent(TEXT("grafik/npc-aussehen.json"));
		return Data;
	}

	bool ToColor(const TSharedPtr<FJsonValue>& V, FLinearColor& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (!V.IsValid() || !V->TryGetArray(A) || A->Num() < 3)
		{
			return false;
		}
		Out = FLinearColor((float)(*A)[0]->AsNumber(), (float)(*A)[1]->AsNumber(), (float)(*A)[2]->AsNumber(), 1.f);
		return true;
	}

	/** Eine Farbe aus der Liste Field (fest über den Zufallsstrom); Fallback, wenn die Liste fehlt. */
	FLinearColor Pick(FRandomStream& R, const TCHAR* Field, const FLinearColor& Fallback)
	{
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		FLinearColor C = Fallback;
		const int32 Roll = R.RandHelper(1 << 20);   // immer ziehen, damit die Reihenfolge der Würfe gleich bleibt
		if (LookData().IsValid() && LookData()->TryGetArrayField(Field, List) && List->Num() > 0)
		{
			ToColor((*List)[Roll % List->Num()], C);
		}
		return C;
	}

	float PickRange(FRandomStream& R, const TCHAR* Field, float Lo, float Hi)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (LookData().IsValid() && LookData()->TryGetArrayField(Field, A) && A->Num() >= 2)
		{
			Lo = (float)(*A)[0]->AsNumber();
			Hi = (float)(*A)[1]->AsNumber();
		}
		return R.FRandRange(Lo, Hi);
	}

	bool HasVector(const UMaterialInterface* M, const TCHAR* Name)
	{
		FLinearColor Dummy;
		return M && M->GetVectorParameterValue(FHashedMaterialParameterInfo(FName(Name)), Dummy);
	}

	UTexture* GetTexture(const UMaterialInterface* M, const TCHAR* Name)
	{
		UTexture* T = nullptr;
		return M && M->GetTextureParameterValue(FHashedMaterialParameterInfo(FName(Name)), T) ? T : nullptr;
	}

	/** Material des Platzes als dynamische Instanz (vorhandene wiederverwenden, sonst neu). */
	UMaterialInstanceDynamic* Dyn(USkeletalMeshComponent* C, int32 Slot)
	{
		UMaterialInterface* M = C->GetMaterial(Slot);
		if (UMaterialInstanceDynamic* D = Cast<UMaterialInstanceDynamic>(M))
		{
			return D;
		}
		return M ? C->CreateDynamicMaterialInstance(Slot, M) : nullptr;
	}
}

FPortalisNpcLookRoll PortalisNpcLook::Roll(const FString& Seed, bool bChild, const TSharedPtr<FJsonObject>& Override)
{
	FRandomStream R((int32)FCrc::StrCrc32(*Seed.ToLower()));
	FPortalisNpcLookRoll L;
	L.Height = bChild ? PickRange(R, TEXT("kinderGroesse"), 0.9f, 1.1f) : PickRange(R, TEXT("groesse"), 0.93f, 1.07f);
	L.Cloth = Pick(R, TEXT("kleidung"), FLinearColor(0.5f, 0.45f, 0.35f));
	L.Cloth2 = Pick(R, TEXT("kleidung"), FLinearColor(0.35f, 0.25f, 0.18f));
	for (int32 Try = 0; Try < 3 && L.Cloth2.Equals(L.Cloth, 0.02f); ++Try)
	{
		L.Cloth2 = Pick(R, TEXT("kleidung"), L.Cloth2);   // zweite Farbe anders als die erste
	}
	L.Pants = Pick(R, TEXT("hose"), FLinearColor(0.25f, 0.2f, 0.15f));
	L.Hair = Pick(R, TEXT("haare"), FLinearColor(0.1f, 0.06f, 0.03f));
	L.Skin = Pick(R, TEXT("haut"), FLinearColor::White);
	if (Override.IsValid())
	{
		double H = 0.0;
		if (Override->TryGetNumberField(TEXT("groesse"), H) && H > 0.5 && H < 1.5)
		{
			L.Height = (float)H;
		}
		ToColor(Override->TryGetField(TEXT("kleidung")), L.Cloth);
		ToColor(Override->TryGetField(TEXT("kleidung2")), L.Cloth2);
		ToColor(Override->TryGetField(TEXT("hose")), L.Pants);
		ToColor(Override->TryGetField(TEXT("haare")), L.Hair);
		ToColor(Override->TryGetField(TEXT("haut")), L.Skin);
	}
	return L;
}

void PortalisNpcLook::Apply(AActor* Look, const FPortalisNpcLookRoll& L, bool bHairAndSkin)
{
	if (!Look)
	{
		return;
	}
	static UMaterialInterface* Stoff = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Portalis/Materialien/M_Portalis_Stoff.M_Portalis_Stoff"));
	TArray<USkeletalMeshComponent*> Meshes;
	Look->GetComponents(Meshes);
	for (USkeletalMeshComponent* C : Meshes)
	{
		const TArray<FName> Slots = C->GetMaterialSlotNames();
		const FString CompName = C->GetName().ToLower();
		for (int32 i = 0; i < C->GetNumMaterials(); ++i)
		{
			UMaterialInterface* M = C->GetMaterial(i);
			if (!M)
			{
				continue;
			}
			FString Key = (Slots.IsValidIndex(i) ? Slots[i].ToString() : FString()) + TEXT(" ") + M->GetName() + TEXT(" ") + CompName;
			Key = Key.ToLower();

			// Haare (ohne Brauen/Wimpern): natürliche Haarfarbe
			if (Key.Contains(TEXT("hair")) && !Key.Contains(TEXT("brow")) && !Key.Contains(TEXT("lash")))
			{
				if (bHairAndSkin && (HasVector(M, TEXT("RootColor")) || HasVector(M, TEXT("TipColor"))))
				{
					if (UMaterialInstanceDynamic* D = Dyn(C, i))
					{
						D->SetVectorParameterValue(TEXT("RootColor"), L.Hair * 0.6f);
						D->SetVectorParameterValue(TEXT("MidColor"), L.Hair);
						D->SetVectorParameterValue(TEXT("TipColor"), L.Hair * 1.15f);
						D->SetVectorParameterValue(TEXT("DyeColor"), L.Hair);
					}
				}
				continue;
			}
			// Haut: leichte Tönung (Echo „Tint“, Twinblast „BaseColortint“)
			const bool bSkinSlot = Key.Contains(TEXT("skin")) || Key.Contains(TEXT("m_head")) || Key.Contains(TEXT("m04_head")) || Key.Contains(TEXT("m_body"));
			if (bSkinSlot)
			{
				if (bHairAndSkin)
				{
					for (const TCHAR* P : {TEXT("Tint"), TEXT("BaseColortint")})
					{
						if (HasVector(M, P))
						{
							if (UMaterialInstanceDynamic* D = Dyn(C, i))
							{
								D->SetVectorParameterValue(P, L.Skin);
							}
							break;
						}
					}
				}
				continue;
			}
			// Kleidung mit eigenen Farbreglern (Twinblast)
			bool bDone = false;
			const TPair<const TCHAR*, FLinearColor> Params[] = {
				{TEXT("ShirtColor"), L.Cloth}, {TEXT("ClothTint"), L.Cloth2}, {TEXT("PantsColor"), L.Pants}};
			for (const TPair<const TCHAR*, FLinearColor>& P : Params)
			{
				if (HasVector(M, P.Key))
				{
					if (UMaterialInstanceDynamic* D = Dyn(C, i))
					{
						D->SetVectorParameterValue(P.Key, P.Value);
						bDone = true;
					}
				}
			}
			if (bDone || !Stoff)
			{
				continue;
			}
			// Kleidung ohne Farbregler (Echo, Kellan): durch den einfärbbaren Stoff ersetzen, Bilder übernehmen
			const bool bTop = Key.Contains(TEXT("m_shirt")) || Key.Contains(TEXT("m_skirt")) || CompName.Contains(TEXT("torso"));
			const bool bScarf = Key.Contains(TEXT("m_scarf"));
			const bool bLegs = Key.Contains(TEXT("m_pants")) || CompName.Contains(TEXT("legs"));
			if (!bTop && !bScarf && !bLegs)
			{
				continue;
			}
			UTexture* Albedo = GetTexture(M, TEXT("Albedo"));
			if (!Albedo)
			{
				Albedo = GetTexture(M, TEXT("BaseColor"));
			}
			if (!Albedo)
			{
				continue;
			}
			UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(Stoff, C);
			D->SetTextureParameterValue(TEXT("Albedo"), Albedo);
			if (UTexture* N = GetTexture(M, TEXT("Normal")))
			{
				D->SetTextureParameterValue(TEXT("Normal"), N);
			}
			if (UTexture* O = GetTexture(M, TEXT("ORM")))
			{
				D->SetTextureParameterValue(TEXT("ORM"), O);
			}
			else
			{
				D->SetScalarParameterValue(TEXT("HatORM"), 0.f);
			}
			D->SetVectorParameterValue(TEXT("Farbe"), bLegs ? L.Pants : bScarf ? L.Cloth2 : L.Cloth);
			C->SetMaterial(i, D);
		}
	}
}

FString PortalisNpcLook::MakeName(FName People, bool bFemale, bool bChild, const FString& Seed)
{
	static TMap<FName, TSharedPtr<FJsonObject>> Cache;
	TSharedPtr<FJsonObject>& Names = Cache.FindOrAdd(People);
	if (!Names.IsValid())
	{
		Names = LoadContent(FString::Printf(TEXT("namen/%s.json"), *People.ToString().ToLower()));
		if (!Names.IsValid())
		{
			Names = MakeShared<FJsonObject>();   // merken, dass es keine Liste gibt
		}
	}
	const TArray<TSharedPtr<FJsonValue>>* First = nullptr;
	const TArray<TSharedPtr<FJsonValue>>* Family = nullptr;
	if (!Names->TryGetArrayField(bFemale ? TEXT("weiblich") : TEXT("maennlich"), First) || First->Num() == 0)
	{
		return FString();
	}
	FRandomStream R((int32)FCrc::StrCrc32(*(Seed.ToLower() + TEXT("#name"))));
	FString Name = (*First)[R.RandHelper(First->Num())]->AsString();
	if (!bChild && Names->TryGetArrayField(TEXT("familien"), Family) && Family->Num() > 0)
	{
		Name += TEXT(" ") + (*Family)[R.RandHelper(Family->Num())]->AsString();
	}
	return Name;
}
