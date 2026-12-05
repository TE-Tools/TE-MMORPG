#include "PortalisElementWeapon.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PortalisLog.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	TAutoConsoleVariable<int32> CVarElementWeapon(TEXT("portalis.ElementWaffe"), 1,
		TEXT("Element-Aussehen der Waffe je Volk (1 = an, 0 = normale Waffe; gilt ab der nÃ¤chsten Waffe)"));

	const TCHAR* KlingeMat = TEXT("/Game/Portalis/Materialien/Waffen/M_Portalis_Waffe_Element.M_Portalis_Waffe_Element");
	const TCHAR* AuraMat = TEXT("/Game/Portalis/Materialien/Waffen/M_Portalis_Waffe_Aura.M_Portalis_Waffe_Aura");

	TSharedPtr<FJsonObject> LoadData()
	{
		FString Text;
		const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../content-data/grafik/waffen.json"));
		if (!FFileHelper::LoadFileToString(Text, *File))
		{
			return nullptr;
		}
		TSharedPtr<FJsonObject> Obj;
		return FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Obj) ? Obj : nullptr;
	}

	double Num(const TSharedPtr<FJsonObject>& O, const TCHAR* Field, double Default)
	{
		double V = Default;
		if (O.IsValid())
		{
			O->TryGetNumberField(Field, V);
		}
		return V;
	}

	FLinearColor Col(const TSharedPtr<FJsonObject>& O, const TCHAR* Field, const FLinearColor& Default)
	{
		const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
		if (O.IsValid() && O->TryGetArrayField(Field, A) && A->Num() >= 3)
		{
			return FLinearColor((*A)[0]->AsNumber(), (*A)[1]->AsNumber(), (*A)[2]->AsNumber(), 1.f);
		}
		return Default;
	}

	TSharedPtr<FJsonObject> Obj(const TSharedPtr<FJsonObject>& O, const TCHAR* Field)
	{
		const TSharedPtr<FJsonObject>* R = nullptr;
		return O.IsValid() && O->TryGetObjectField(Field, R) ? *R : nullptr;
	}

	/** Gemeinsame Musterwerte (Dichte, Tempo, SchÃ¤rfe) in ein Material schreiben. */
	void SetPattern(UMaterialInstanceDynamic* M, const TSharedPtr<FJsonObject>& O, double Density, const FLinearColor& Speed, double Sharp)
	{
		M->SetScalarParameterValue(TEXT("Musterdichte"), FMath::Max(0.1, Num(O, TEXT("musterdichte"), Density)));
		M->SetVectorParameterValue(TEXT("Tempo"), Col(O, TEXT("tempo"), Speed));
		M->SetScalarParameterValue(TEXT("Schaerfe"), Num(O, TEXT("schaerfe"), Sharp));
	}
}

void PortalisElementWeapon::Apply(UStaticMeshComponent* Weapon, FName PeopleId)
{
	if (!Weapon || !Weapon->GetStaticMesh() || CVarElementWeapon.GetValueOnGameThread() == 0)
	{
		return;
	}
	static TSharedPtr<FJsonObject> Data = LoadData();
	if (!Data.IsValid() || !Data->GetBoolField(TEXT("aktiv")))
	{
		return;
	}
	// Test: -PortalisElementVolk=ezhari zeigt die Waffe eines anderen Volkes (zum Vergleichen mit einer Figur)
	FString Test;
	if (FParse::Value(FCommandLine::Get(), TEXT("PortalisElementVolk="), Test) && !Test.IsEmpty())
	{
		PeopleId = FName(*Test);
	}
	const TSharedPtr<FJsonObject> P = Obj(Obj(Data, TEXT("voelker")), *PeopleId.ToString().ToLower());
	bool bOn = true;
	if (!P.IsValid() || (P->TryGetBoolField(TEXT("aktiv"), bOn) && !bOn))
	{
		return;
	}
	UObject* Owner = Weapon->GetOwner() ? static_cast<UObject*>(Weapon->GetOwner()) : static_cast<UObject*>(Weapon);
	int32 Parts = 0;

	// 1. Klinge einfÃ¤rben, wandernde leuchtende Adern
	if (const TSharedPtr<FJsonObject> K = Obj(P, TEXT("klinge")))
	{
		if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, KlingeMat))
		{
			UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, Owner);
			M->SetVectorParameterValue(TEXT("Grundfarbe"), Col(K, TEXT("grundfarbe"), FLinearColor::White));
			M->SetScalarParameterValue(TEXT("Einfaerben"), Num(K, TEXT("einfaerben"), 0.0));
			M->SetVectorParameterValue(TEXT("Glutfarbe"), Col(K, TEXT("glutfarbe"), FLinearColor(1.f, 0.35f, 0.05f)));
			M->SetScalarParameterValue(TEXT("Glut"), Num(K, TEXT("glut"), 0.0));
			SetPattern(M, K, 6.0, FLinearColor(0.f, 0.f, 8.f), 4.0);
			for (int32 i = 0; i < Weapon->GetNumMaterials(); ++i)
			{
				Weapon->SetMaterial(i, M);
			}
		}
		else
		{
			UE_LOG(LogPortalis, Warning, TEXT("[Waffe] Material fehlt: %s"), KlingeMat);
		}
	}

	// 2. DÃ¼nne HÃ¼lle aus demselben Modell, etwas grÃ¶ÃŸer: Flammen, Wind, Wasser
	if (const TSharedPtr<FJsonObject> A = Obj(P, TEXT("aura")))
	{
		if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, AuraMat))
		{
			UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, Owner);
			M->SetVectorParameterValue(TEXT("Farbe"), Col(A, TEXT("farbe"), FLinearColor(1.f, 0.4f, 0.05f)));
			M->SetScalarParameterValue(TEXT("Staerke"), Num(A, TEXT("staerke"), 3.0));
			M->SetScalarParameterValue(TEXT("Rand"), Num(A, TEXT("rand"), 0.6));
			M->SetScalarParameterValue(TEXT("Flackern"), Num(A, TEXT("flackern"), 0.6));
			SetPattern(M, A, 5.0, FLinearColor(0.f, 0.f, 20.f), 2.0);
			UStaticMeshComponent* Shell = NewObject<UStaticMeshComponent>(Owner, TEXT("PortalisWaffeHuelle"));
			Shell->SetStaticMesh(Weapon->GetStaticMesh());
			Shell->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Shell->SetCastShadow(false);
			Shell->SetupAttachment(Weapon);
			// Um die Mitte der Waffe vergrÃ¶ÃŸern, damit die HÃ¼lle die Klinge gleichmÃ¤ÃŸig umschlieÃŸt
			const float S = (float)Num(A, TEXT("groesse"), 1.12);
			const FVector Center = Weapon->GetStaticMesh()->GetBoundingBox().GetCenter();
			Shell->SetRelativeScale3D(FVector(S));
			Shell->SetRelativeLocation(Center * (1.f - S));
			for (int32 i = 0; i < Shell->GetNumMaterials(); ++i)
			{
				Shell->SetMaterial(i, M);
			}
			Shell->RegisterComponent();
			++Parts;
		}
	}

	// 3. Kleines Licht an der Klinge (ohne Schatten, sparsam)
	if (const TSharedPtr<FJsonObject> L = Obj(P, TEXT("licht")))
	{
		UPointLightComponent* Light = NewObject<UPointLightComponent>(Owner, TEXT("PortalisWaffeLicht"));
		Light->SetupAttachment(Weapon);
		Light->SetRelativeLocation(Weapon->GetStaticMesh()->GetBoundingBox().GetCenter());
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetIntensity((float)Num(L, TEXT("staerke"), 30.0));
		Light->SetLightColor(Col(L, TEXT("farbe"), FLinearColor::White));
		Light->SetAttenuationRadius((float)Num(L, TEXT("radius"), 250.0));
		Light->SetCastShadows(false);
		Light->RegisterComponent();
		++Parts;
	}

	// 4. Anbauteile entlang der lÃ¤ngsten Achse der Waffe (z. B. BlÃ¤tter und Ranken bei den Velthari)
	const TArray<TSharedPtr<FJsonValue>>* Extras = nullptr;
	if (P->TryGetArrayField(TEXT("anbauteile"), Extras))
	{
		const FBox Box = Weapon->GetStaticMesh()->GetBoundingBox();
		const FVector Size = Box.GetSize();
		const int32 Long = Size.X >= Size.Y && Size.X >= Size.Z ? 0 : (Size.Y >= Size.Z ? 1 : 2);
		const int32 Side = Long == 0 ? 1 : 0;
		for (const TSharedPtr<FJsonValue>& V : *Extras)
		{
			const TSharedPtr<FJsonObject> E = V->AsObject();
			FString Path;
			if (!E.IsValid() || !E->TryGetStringField(TEXT("mesh"), Path))
			{
				continue;
			}
			UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Path);
			if (!Mesh)
			{
				UE_LOG(LogPortalis, Warning, TEXT("[Waffe] Anbauteil fehlt: %s"), *Path);
				continue;
			}
			FVector Pos = Box.GetCenter();
			Pos[Long] = Box.Min[Long] + Size[Long] * (float)Num(E, TEXT("anteil"), 0.5);
			Pos[Side] += (float)Num(E, TEXT("seite"), 0.0);
			const FLinearColor R = Col(E, TEXT("drehung"), FLinearColor(0.f, 0.f, 0.f));
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner);
			C->SetStaticMesh(Mesh);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetCastShadow(false);
			C->SetupAttachment(Weapon);
			C->SetRelativeLocationAndRotation(Pos, FRotator(R.R, R.G, R.B));
			C->SetRelativeScale3D(FVector((float)Num(E, TEXT("skala"), 0.3)));
			C->RegisterComponent();
			++Parts;
		}
	}
	UE_LOG(LogPortalis, Display, TEXT("[Waffe] Element-Aussehen fÃ¼r %s (%d Zusatzteile)"), *PeopleId.ToString(), Parts);
}
