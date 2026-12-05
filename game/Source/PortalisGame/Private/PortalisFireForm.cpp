// Volksgestalt der Spielfigur (docs/design/VOELKER-AUSSEHEN.md; Thomas, 01.12.: „Feuer-Menschen mehr wie Feuer, Wasser mehr Wasser“):
//  Ezhari  – Aschehaut mit Glutrissen, Flammen in den Händen, warmes Glutlicht
//  Aeren   – blasse Wolkenhaut mit Windlinien, kühles Licht
//  Velthari – Rindenhaut mit Leuchtadern, grünes Licht
//  Nerai   – Perlmutt-/Seehaut mit Strömungslinien, Wasserlicht
//  Menschen – eigene Haut, Kristall-Amulett leuchtet (Erde zeigt sich in der Kultur, E53)
// Farben, Stärke, Größe und Effekte wählt man bei der Charaktererstellung (PortalisCharacters::GetLook).
// Alle Völker nutzen das Material M_Portalis_Ezhari_Haut mit seinen Parametern HautFarbe, RissFarbe, Glut.
#include "PortalisCharacters.h"
#include "PortalisCombat.h"
#include "PortalisElementHair.h"
#include "PortalisLog.h"
#include "PortalisPlayerInfo.h"
#include "Engine/World.h"

#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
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

	const FPortalisCharacterDef& Char = PortalisCharacters::Active();
	FName People = Char.PeopleId;
	FString FigureName = Char.Figure;
	GConfig->GetString(*PortalisCharacters::Section(), TEXT("Figur"), FigureName, GGameUserSettingsIni);
	if (FigureName.Equals(TEXT("Ezhari"), ESearchCase::IgnoreCase)) { People = TEXT("ezhari"); }   // alter Test-Schalter portalis.Figur Ezhari
	const FPortalisLookOptions& Opt = PortalisCharacters::LookOptions(People);
	const FPortalisLook Look = PortalisCharacters::GetLook(Char.Id);
	const bool bFire = People == FName(TEXT("ezhari"));
	const FLinearColor GlowCol = Opt.Glows.Num() ? Opt.Glows[FMath::Clamp(Look.Glow, 0, Opt.Glows.Num() - 1)].Value : FLinearColor(1.f, 0.6f, 0.2f);

	// Haut (nicht bei Menschen): eine Material-Instanz mit den gewählten Farben
	if (Opt.bSkinMaterial && !PeopleSkin)
	{
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Portalis/Materialien/M_Portalis_Ezhari_Haut.M_Portalis_Ezhari_Haut"));
		if (!Base)
		{
			UE_LOG(LogPortalis, Warning, TEXT("[Volksgestalt] Material fehlt – tools/editor-scripts/material_ezhari_bauen.py ausführen"));
			bFireForm = false;
			return;
		}
		PeopleSkin = UMaterialInstanceDynamic::Create(Base, this);
		PeopleSkin->SetScalarParameterValue(TEXT("Glut"), Opt.GlowLevels[FMath::Clamp(Look.Strength, 0, 2)]);
		PeopleSkin->SetVectorParameterValue(TEXT("RissFarbe"), GlowCol);
		if (Opt.Skins.Num())
		{
			PeopleSkin->SetVectorParameterValue(TEXT("HautFarbe"), Opt.Skins[FMath::Clamp(Look.Skin, 0, Opt.Skins.Num() - 1)].Value);
		}
	}

	// Bekleidete Gestalt (Thomas, 05.12.: „die Rüstung der Charaktere sehen, die an ist; Feuer dann nur an Händen und wo keine
	// Rüstung ist“): Hat die Figur noch keine angehängte Gestalt, Echo/Twinblast/Kellan an die Grundpuppe hängen (wie bei den NPCs).
	// Normalerweise hängt der Sandkasten-Charakter die Gestalt selbst an (Figurenwahl DDCvar.VisualOverride, nach einigen
	// Sekunden). Nur wenn das ausbleibt (z. B. im Mehrspieler ohne Sandkasten-Spielmodus), hängen wir sie selbst an.
	{
		TArray<AActor*> Attached;
		Pawn->GetAttachedActors(Attached);
		bool bHasLook = false;
		for (AActor* A : Attached)
		{
			TArray<USkeletalMeshComponent*> Parts;
			A->GetComponents(Parts);
			bHasLook |= A != PlayerDress && Parts.Num() > 0;
		}
		if (bHasLook && PlayerDress)
		{
			PlayerDress->Destroy();   // die eigene Gestalt des Sandkastens ist doch noch gekommen
			PlayerDress = nullptr;
		}
		if (bHasLook || PlayerDress || FireFormChecks < 8)
		{
			bHasLook = true;   // nichts anhängen
		}
		USkeletalMeshComponent* Base = nullptr;
		TArray<USkeletalMeshComponent*> Own;
		Pawn->GetComponents(Own);
		for (USkeletalMeshComponent* M : Own)
		{
			if (M->GetSkeletalMeshAsset() && (!Base || M->IsVisible()))
			{
				Base = M;
			}
		}
		UClass* Cls = LoadClass<AActor>(nullptr, APortalisPlayerInfo::DressedLookClassFor(FigureName, Char.bFemale));
		if (!bHasLook && Base && Cls)
		{
			FActorSpawnParameters P;
			P.Owner = Pawn;
			P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			PlayerDress = GetWorld()->SpawnActor<AActor>(Cls, Base->GetComponentTransform(), P);
			if (PlayerDress)
			{
				Base->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
				Base->SetVisibility(false, false);
				PlayerDress->AttachToComponent(Base, FAttachmentTransformRules::SnapToTargetIncludingScale);
				PlayerDress->SetActorEnableCollision(false);
				UE_LOG(LogPortalis, Display, TEXT("[Volksgestalt] bekleidete Gestalt %s für %s"), *Cls->GetName(), *Char.Name.ToString());
			}
		}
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
		// Volkshaut nur auf nackte Haut der Gestalt; ohne angehängte Gestalt (nur Grundpuppe) wie früher überall
		const bool bOnlySkin = M->GetOwner() != Pawn;
		for (int32 i = 0; PeopleSkin && M->IsVisible() && i < M->GetNumMaterials(); ++i)
		{
			if (M->GetMaterial(i) != PeopleSkin && (!bOnlySkin || APortalisPlayerInfo::IsSkinSlot(M, i)))
			{
				M->SetMaterial(i, PeopleSkin);
			}
		}
		if (bOnlySkin && M->IsVisible())
		{
			// Haare im Volks-Element (E71); Test: -PortalisElementVolk=nerai zeigt die Haare eines anderen Volkes
			FString TestPeople;
			const bool bTest = FParse::Value(FCommandLine::Get(), TEXT("PortalisElementVolk="), TestPeople) && !TestPeople.IsEmpty();
			PortalisElementHair::Paint(M, bTest ? FName(*TestPeople) : People);
		}
		if (bLogDetails)
		{
			UE_LOG(LogPortalis, Display, TEXT("[Volksgestalt]   %s.%s Netz=%s sichtbar=%d versteckt=%d Materialien=%d erstes=%s"),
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

	// Größe (klein/mittel/groß) einmal je sichtbarer Figur
	if (ScaledMesh.Get() != Visible)
	{
		ScaledMesh = Visible;
		const float Scale = PortalisCharacters::HeightScale(Look.Height);
		if (!FMath::IsNearlyEqual(Scale, 1.f))
		{
			Visible->SetRelativeScale3D(Visible->GetRelativeScale3D() * Scale);
		}
	}

	// E53 (Vorbild „Bund der vier Elemente“): kleine, dauerhaft brennende Flammen in beiden Händen – nur Ezhari
	// NS_Fire_Small_Simple (ElderboomVillage) brennt in einer Schleife – anders als die einmaligen Free-Magic-Ausbrüche
	// Eigene Element-Effekte (P2-33, Bilder: tools/assets/effekt_bilder_malen.py): /Game/Portalis/Effekte/NS_Portalis_<Element>_Hand
	// und _Aura. Gibt es sie (PC 2 baut sie), werden sie angehängt und mit der Leuchtfarbe gefärbt (Niagara-Benutzerparameter „Farbe“).
	const TCHAR* Element = bFire ? TEXT("Feuer") : People == FName(TEXT("rhimen")) ? TEXT("Luft") : People == FName(TEXT("velthari")) ? TEXT("Natur")
		: People == FName(TEXT("nerai")) ? TEXT("Wasser") : TEXT("Erde");
	auto LoadEffect = [Element](const TCHAR* Part) -> UNiagaraSystem*
	{
		const FString Path = FString::Printf(TEXT("/Game/Portalis/Effekte/NS_Portalis_%s_%s.NS_Portalis_%s_%s"), Element, Part, Element, Part);
		return LoadObject<UNiagaraSystem>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	};
	auto Attach = [Visible, GlowCol](TObjectPtr<UNiagaraComponent>& Comp, UNiagaraSystem* Sys, const TCHAR* Bone, float Scale, bool bUpright)
	{
		if (!Sys || (Comp && Comp->GetAttachParent() == Visible))
		{
			return;
		}
		if (Comp) { Comp->DestroyComponent(); }
		const FName Socket(Bone);
		if (!Visible->DoesSocketExist(Socket))
		{
			return;
		}
		Comp = UNiagaraFunctionLibrary::SpawnSystemAttached(Sys, Visible, Socket, FVector(0, 0, 0), FRotator::ZeroRotator, FVector(Scale),
			EAttachLocation::KeepRelativeOffset, false, ENCPoolMethod::None, true, true);
		if (Comp)
		{
			Comp->SetUsingAbsoluteRotation(bUpright);   // z. B. Flammen brennen immer nach oben, egal wie die Hand steht
			Comp->SetVariableLinearColor(TEXT("Farbe"), GlowCol);
		}
	};
	// Dauerflammen an den Händen sind vorerst aus (Thomas 05.12.: Element „nur Hände und wo keine Rüstung ist“). Die vorhandenen
	// Effekte (NS_Fire_Small_Simple, NS_Portalis_<Element>_Hand) lassen sich nicht verkleinern und brannten als Säule bis über
	// den Kopf. Hände, Arme und Gesicht zeigen das Element über die Volkshaut. Eigene kleine Handflamme: docs/design/IDEEN.md.
	(void)Attach;
	(void)LoadEffect;
	if (Look.bEffects && false)
	{
		// Körper-Aura entfällt (Thomas 05.12.: Element „nur Hände und wo keine Rüstung ist“)
	}

	// Licht in der Brust (bei Menschen: das Amulett) in der gewählten Farbe
	if (!FireLight && Look.bEffects)
	{
		const float Strength = Look.Strength == 0 ? 0.5f : (Look.Strength == 2 ? 1.6f : 1.f);
		float Intensity = 1200.f, Radius = 350.f;
		if (bFire) { Intensity = 2500.f; Radius = 450.f; }
		else if (!Opt.bSkinMaterial) { Intensity = 500.f; Radius = 220.f; }
		FireLight = NewObject<UPointLightComponent>(Visible->GetOwner());
		FireLight->SetupAttachment(Visible, Visible->DoesSocketExist(TEXT("spine_05")) ? FName(TEXT("spine_05")) : NAME_None);
		FireLight->SetIntensity(Intensity * Strength);
		FireLight->SetAttenuationRadius(Radius);
		FireLight->SetLightColor(GlowCol);
		FireLight->SetCastShadows(false);
		FireLight->RegisterComponent();
	}
	UE_LOG(LogPortalis, Display, TEXT("[Volksgestalt] %s angewendet auf %s (%d Körperteile)"), *People.ToString(), *GetNameSafe(Visible->GetOwner()), Meshes.Num());
	if (Visible->GetOwner() != Pawn && FireFormChecks < 10)
	{
		FireFormChecks = 10; // nachgeladene Figur gefunden: noch ein paar Nachkontrollen, dann Schluss
	}
}
