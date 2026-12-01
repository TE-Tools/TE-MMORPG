// Erste Feuergestalt (Ezhari, docs/design/VOELKER-AUSSEHEN.md):
// „Glut unter einer Haut aus dunkler, rissiger Asche“, Flammenkamm statt Haaren, Glut leuchtet.
// Einschalten: portalis.Figur Ezhari (gilt ab dem nächsten Start), zurück: portalis.Figur Echo
#include "PortalisCombat.h"
#include "PortalisLog.h"

#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

namespace
{
	void CollectMeshes(AActor* Actor, TArray<USkeletalMeshComponent*>& Out, int32 Depth = 0)
	{
		if (!Actor || Depth > 3)
		{
			return;
		}
		TArray<USkeletalMeshComponent*> Mine;
		Actor->GetComponents(Mine);
		Out.Append(Mine);
		TArray<AActor*> Attached;
		Actor->GetAttachedActors(Attached);
		for (AActor* A : Attached)
		{
			CollectMeshes(A, Out, Depth + 1);
		}
	}

	void FireColors(UNiagaraComponent* C, UNiagaraSystem* System)
	{
		TArray<FNiagaraVariable> Params;
		System->GetExposedParameters().GetUserParameters(Params);
		for (const FNiagaraVariable& V : Params)
		{
			FString Name = V.GetName().ToString();
			Name.RemoveFromStart(TEXT("User."));
			if (!Name.StartsWith(TEXT("Color")))
			{
				continue;
			}
			FLinearColor Col(4.f, 1.1f, 0.15f);                                                 // Flammen: kräftiges Orange
			if (Name.Contains(TEXT("Smoke"))) { Col = FLinearColor(0.15f, 0.08f, 0.05f, 0.6f); }  // Rauch
			else if (Name.Contains(TEXT("Flash"))) { Col = FLinearColor(5.f, 2.2f, 0.5f); }       // helle Spitzen
			if (V.GetType() == FNiagaraTypeDefinition::GetColorDef()) { C->SetVariableLinearColor(FName(*Name), Col); }
			else if (V.GetType() == FNiagaraTypeDefinition::GetVec3Def()) { C->SetVariableVec3(FName(*Name), FVector(Col.R, Col.G, Col.B)); }
			else if (V.GetType() == FNiagaraTypeDefinition::GetVec4Def()) { C->SetVariableVec4(FName(*Name), FVector4(Col.R, Col.G, Col.B, Col.A)); }
		}
	}
}

void UPortalisCombatSubsystem::UpdateFireForm(APawn* Pawn)
{
	// Die Figur aus der Figurenauswahl wird nachgeladen: einige Sekunden lang jede Sekunde prüfen
	if (!bFireForm || !Pawn || FireFormChecks > 15)
	{
		return;
	}
	const double Time = GetWorld()->GetTimeSeconds();
	if (Time < FireFormNextCheck)
	{
		return;
	}
	FireFormNextCheck = Time + 1.0;
	++FireFormChecks;

	UMaterialInterface* Skin = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Portalis/Materialien/M_Portalis_Ezhari_Haut.M_Portalis_Ezhari_Haut"));
	if (!Skin)
	{
		UE_LOG(LogPortalis, Warning, TEXT("[Feuergestalt] Material fehlt – tools/editor-scripts/material_ezhari_bauen.py ausführen"));
		bFireForm = false;
		return;
	}
	TArray<USkeletalMeshComponent*> Meshes;
	CollectMeshes(Pawn, Meshes);
	const bool bLogDetails = Meshes.Num() != FireFormLastCount;
	FireFormLastCount = Meshes.Num();
	USkeletalMeshComponent* Visible = nullptr;
	for (USkeletalMeshComponent* M : Meshes)
	{
		if (!M->GetSkeletalMeshAsset())
		{
			continue;
		}
		for (int32 i = 0; i < M->GetNumMaterials(); ++i)
		{
			if (M->GetMaterial(i) != Skin)
			{
				M->SetMaterial(i, Skin);
			}
		}
		if (bLogDetails)
		{
			UE_LOG(LogPortalis, Display, TEXT("[Feuergestalt]   %s.%s Netz=%s sichtbar=%d versteckt=%d Materialien=%d erstes=%s"),
				*GetNameSafe(M->GetOwner()), *M->GetName(), *GetNameSafe(M->GetSkeletalMeshAsset()), M->IsVisible(), M->bHiddenInGame,
				M->GetNumMaterials(), *GetNameSafe(M->GetMaterial(0)));
		}
		if (M->IsVisible() && !M->bHiddenInGame && (!Visible || M->GetOwner() != Pawn))
		{
			Visible = M; // bevorzugt die nachgeladene Figur
		}
	}
	if (!Visible)
	{
		return;
	}
	// Flammenkamm am Kopf
	const FName Head = Visible->DoesSocketExist(TEXT("head")) ? FName(TEXT("head")) : NAME_None;
	// Vorerst aus: NS_Free_Magic_Aura ist ein einmaliger Ausbruch (Thomas sah beim Einloggen viel Feuer zur Seite, dann weg).
	// Ein dauerhaft brennender Flammenkamm braucht einen eigenen, schleifenden Effekt.
	static const bool bFlameCrest = false;
	if (bFlameCrest && (!FireFlame || FireFlame->GetAttachParent() != Visible))
	{
		if (FireFlame) { FireFlame->DestroyComponent(); }
		if (UNiagaraSystem* Sys = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Aura.NS_Free_Magic_Aura")))
		{
			FireFlame = UNiagaraFunctionLibrary::SpawnSystemAttached(Sys, Visible, Head, FVector(0, 0, 12), FRotator::ZeroRotator, FVector(0.22f),
				EAttachLocation::KeepRelativeOffset, false, ENCPoolMethod::None, true, true);
			if (FireFlame)
			{
				FireColors(FireFlame, Sys);
			}
		}
	}
	// E53 (Vorbild „Bund der vier Elemente“): kleine, dauerhaft brennende Flammen in beiden Händen
	// NS_Fire_Small_Simple (ElderboomVillage) brennt in einer Schleife – anders als die einmaligen Free-Magic-Ausbrüche
	auto HandFire = [Visible](TObjectPtr<UNiagaraComponent>& Comp, const TCHAR* Bone)
	{
		if (Comp && Comp->GetAttachParent() == Visible)
		{
			return;
		}
		if (Comp) { Comp->DestroyComponent(); }
		const FName Socket(Bone);
		if (!Visible->DoesSocketExist(Socket))
		{
			return;
		}
		if (UNiagaraSystem* Sys = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/ElderboomVillage/Particles/NS_Fire_Small_Simple.NS_Fire_Small_Simple")))
		{
			Comp = UNiagaraFunctionLibrary::SpawnSystemAttached(Sys, Visible, Socket, FVector(0, 0, 0), FRotator::ZeroRotator, FVector(0.055f),
				EAttachLocation::KeepRelativeOffset, false, ENCPoolMethod::None, true, true);
			if (Comp)
			{
				Comp->SetUsingAbsoluteRotation(true);   // Flammen brennen immer nach oben, egal wie die Hand steht
			}
		}
	};
	HandFire(FireHandL, TEXT("hand_l"));
	HandFire(FireHandR, TEXT("hand_r"));

	// Glutlicht in der Brust: die Figur leuchtet ihre Umgebung warm an
	if (!FireLight)
	{
		FireLight = NewObject<UPointLightComponent>(Visible->GetOwner());
		FireLight->SetupAttachment(Visible, Visible->DoesSocketExist(TEXT("spine_05")) ? FName(TEXT("spine_05")) : NAME_None);
		FireLight->SetIntensity(2500.f);
		FireLight->SetAttenuationRadius(450.f);
		FireLight->SetLightColor(FLinearColor(1.f, 0.38f, 0.08f));
		FireLight->SetCastShadows(false);
		FireLight->RegisterComponent();
	}
	UE_LOG(LogPortalis, Display, TEXT("[Feuergestalt] angewendet auf %s (%d Körperteile)"), *GetNameSafe(Visible->GetOwner()), Meshes.Num());
	if (Visible->GetOwner() != Pawn && FireFormChecks < 10)
	{
		FireFormChecks = 10; // nachgeladene Figur gefunden: noch ein paar Nachkontrollen, dann Schluss
	}
}
