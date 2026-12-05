#include "PortalisPlayerInfo.h"
#include "PortalisElementHair.h"

#include "PortalisCharacters.h"
#include "PortalisLog.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

APortalisPlayerInfo::APortalisPlayerInfo()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;   // Namen und Aussehen aller Spieler der Zone sind für jeden sichtbar
	SetReplicatingMovement(false);
	SetNetUpdateFrequency(4.f);
}

void APortalisPlayerInfo::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APortalisPlayerInfo, Body);
	DOREPLIFETIME(APortalisPlayerInfo, CharName);
	DOREPLIFETIME(APortalisPlayerInfo, People);
	DOREPLIFETIME(APortalisPlayerInfo, Figure);
	DOREPLIFETIME(APortalisPlayerInfo, bFemale);
	DOREPLIFETIME(APortalisPlayerInfo, Skin);
	DOREPLIFETIME(APortalisPlayerInfo, Glow);
	DOREPLIFETIME(APortalisPlayerInfo, Strength);
	DOREPLIFETIME(APortalisPlayerInfo, bReady);
}

const TCHAR* APortalisPlayerInfo::LookClassFor(const FString& FigureName, bool bInFemale)
{
	if (FigureName.Equals(TEXT("Echo"), ESearchCase::IgnoreCase)) { return TEXT("/Game/Blueprints/RetargetedCharacters/BP_Echo.BP_Echo_C"); }
	if (FigureName.Equals(TEXT("Twinblast"), ESearchCase::IgnoreCase)) { return TEXT("/Game/Blueprints/RetargetedCharacters/BP_Twinblast.BP_Twinblast_C"); }
	if (FigureName.Equals(TEXT("Kellan"), ESearchCase::IgnoreCase)) { return TEXT("/Game/MetaHumans/Kellan/BP_Kellan.BP_Kellan_C"); }
	if (FigureName.Equals(TEXT("Manny"), ESearchCase::IgnoreCase)) { return TEXT("/Game/Blueprints/RetargetedCharacters/BP_Manny.BP_Manny_C"); }
	if (FigureName.Equals(TEXT("UE4"), ESearchCase::IgnoreCase)) { return TEXT("/Game/Blueprints/RetargetedCharacters/BP_UE4_Mannequin.BP_UE4_Mannequin_C"); }
	if (FigureName.Equals(TEXT("Quinn"), ESearchCase::IgnoreCase) || FigureName.Equals(TEXT("Ezhari"), ESearchCase::IgnoreCase))
	{
		return TEXT("/Game/Blueprints/RetargetedCharacters/BP_Quinn.BP_Quinn_C");
	}
	return bInFemale ? TEXT("/Game/Blueprints/RetargetedCharacters/BP_Quinn.BP_Quinn_C") : TEXT("/Game/Blueprints/RetargetedCharacters/BP_Twinblast.BP_Twinblast_C");
}

const TCHAR* APortalisPlayerInfo::DressedLookClassFor(const FString& FigureName, bool bInFemale)
{
	if (FigureName.Equals(TEXT("Echo"), ESearchCase::IgnoreCase) || FigureName.Equals(TEXT("Twinblast"), ESearchCase::IgnoreCase)
		|| FigureName.Equals(TEXT("Kellan"), ESearchCase::IgnoreCase))
	{
		return LookClassFor(FigureName, bInFemale);
	}
	return LookClassFor(bInFemale ? TEXT("Echo") : TEXT("Twinblast"), bInFemale);
}

bool APortalisPlayerInfo::IsSkinSlot(const USkeletalMeshComponent* Mesh, int32 Slot)
{
	// („body“/„hand“ bewusst nicht: „lowerbody“ ist bei Twinblast die Hose, „teethandtongue“ enthält „hand“)
	static const TCHAR* SkinWords[] = { TEXT("skin"), TEXT("head"), TEXT("face"), TEXT("haut"), TEXT("_arms") };
	const TArray<FName> Slots = Mesh->GetMaterialSlotNames();
	FString Key = Slots.IsValidIndex(Slot) ? Slots[Slot].ToString() : FString();
	if (const UMaterialInterface* Old = Mesh->GetMaterial(Slot))
	{
		Key += TEXT(" ") + Old->GetName();
	}
	Key = Key.ToLower();
	for (const TCHAR* W : SkinWords)
	{
		if (Key.Contains(W))
		{
			return true;
		}
	}
	return false;
}

void APortalisPlayerInfo::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (HasAuthority())
	{
		// Server: die Figur kann wechseln (Wiederbeleben, Neu-Erscheinen)
		APawn* Now = Owner_PC.IsValid() ? Owner_PC->GetPawn() : nullptr;
		if (Body != Now)
		{
			Body = Now;
		}
		return;
	}

	// Spieler-Rechner: Aussehen anziehen, sobald Angaben und Figur da sind
	if (!bReady || !Body)
	{
		return;
	}
	if (DressedPawn.Get() != Body)
	{
		Dress(Body);
	}
	SkinTimer -= DeltaSeconds;
	if (SkinTimer <= 0.f && SkinTries < 10)
	{
		SkinTimer = 1.f;
		PaintSkin();
	}
	// Namensschild zur Kamera drehen
	if (Tag)
	{
		if (const APlayerController* PC = World->GetFirstPlayerController(); PC && PC->PlayerCameraManager)
		{
			const FVector Cam = PC->PlayerCameraManager->GetCameraLocation();
			const FVector At = Tag->GetComponentLocation();
			Tag->SetWorldRotation((Cam - At).GetSafeNormal2D().Rotation());
			Tag->SetVisibility(FVector::Dist(Cam, At) < 6000.f);
		}
	}
}

void APortalisPlayerInfo::Dress(APawn* Pawn)
{
	DressedPawn = Pawn;
	SkinTries = 0;
	SkinTimer = 0.f;
	if (Look)
	{
		Look->Destroy();
		Look = nullptr;
	}
	if (Tag)
	{
		Tag->DestroyComponent();
		Tag = nullptr;
	}

	// Sichtbares Körpernetz der Figur (beim Sandkasten-Charakter „SkeletalMesh“, die Grundpuppe)
	USkeletalMeshComponent* Base = nullptr;
	TArray<USkeletalMeshComponent*> Meshes;
	Pawn->GetComponents(Meshes);
	for (USkeletalMeshComponent* M : Meshes)
	{
		if (M->GetSkeletalMeshAsset() && (!Base || M->IsVisible()))
		{
			Base = M;
		}
	}
	// Hat die Figur schon eine angehängte Gestalt (z. B. vom Sandkasten selbst), nichts doppelt anziehen
	TArray<AActor*> Attached;
	Pawn->GetAttachedActors(Attached);
	bool bHasLook = false;
	for (AActor* A : Attached)
	{
		TArray<USkeletalMeshComponent*> Parts;
		A->GetComponents(Parts);
		bHasLook |= Parts.Num() > 0;
	}

	const bool bLocal = Pawn->IsLocallyControlled();
	if (Base && !bHasLook)
	{
		if (UClass* Cls = LoadClass<AActor>(nullptr, DressedLookClassFor(Figure, bFemale)))
		{
			Base->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
			Base->SetVisibility(false, false);
			FActorSpawnParameters P;
			P.Owner = this;
			P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Look = GetWorld()->SpawnActor<AActor>(Cls, Base->GetComponentTransform(), P);
			if (Look)
			{
				Look->AttachToComponent(Base, FAttachmentTransformRules::SnapToTargetIncludingScale);
				Look->SetActorEnableCollision(false);
			}
		}
	}

	// Name über dem Kopf – nur bei Mitspielern
	if (!bLocal)
	{
		Tag = NewObject<UTextRenderComponent>(this);
		Tag->SetupAttachment(Pawn->GetRootComponent());
		Tag->RegisterComponent();
		Tag->SetRelativeLocation(FVector(0, 0, 115.f));
		Tag->SetHorizontalAlignment(EHTA_Center);
		Tag->SetVerticalAlignment(EVRTA_TextCenter);
		Tag->SetWorldSize(26.f);
		Tag->SetTextRenderColor(FColor(120, 200, 255));
		Tag->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Tag->SetText(FText::FromString(CharName));
	}
	UE_LOG(LogPortalis, Display, TEXT("[Mehrspieler] %s %s: Volk %s, Figur %s%s"), bLocal ? TEXT("ich") : TEXT("Mitspieler"), *CharName,
		*People.ToString(), *Figure, bHasLook ? TEXT(" (Gestalt war schon da)") : TEXT(""));
}

void APortalisPlayerInfo::PaintSkin()
{
	++SkinTries;
	// Eigene Figur färbt PortalisFireForm.cpp; hier nur die Mitspieler
	if (!DressedPawn.IsValid() || DressedPawn->IsLocallyControlled())
	{
		return;
	}
	PortalisElementHair::PaintActor(Look, People);   // Haare im Volks-Element (E71)
	const FPortalisLookOptions& Opt = PortalisCharacters::LookOptions(People);
	if (!Opt.bSkinMaterial)
	{
		return;
	}
	if (!SkinMaterial)
	{
		UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Portalis/Materialien/M_Portalis_Ezhari_Haut.M_Portalis_Ezhari_Haut"));
		if (!Mat)
		{
			return;
		}
		SkinMaterial = UMaterialInstanceDynamic::Create(Mat, this);
		SkinMaterial->SetScalarParameterValue(TEXT("Glut"), Opt.GlowLevels[FMath::Clamp(Strength, 0, 2)]);
		if (Opt.Glows.Num())
		{
			SkinMaterial->SetVectorParameterValue(TEXT("RissFarbe"), Opt.Glows[FMath::Clamp(Glow, 0, Opt.Glows.Num() - 1)].Value);
		}
		if (Opt.Skins.Num())
		{
			SkinMaterial->SetVectorParameterValue(TEXT("HautFarbe"), Opt.Skins[FMath::Clamp(Skin, 0, Opt.Skins.Num() - 1)].Value);
		}
	}
	// Nur Haut färben, Kleidung bleibt (wie bei den Figuren der Welt, PortalisNpc.cpp)
	TArray<USkeletalMeshComponent*> Meshes;
	if (Look)
	{
		Look->GetComponents(Meshes);
	}
	for (USkeletalMeshComponent* M : Meshes)
	{
		for (int32 i = 0; i < M->GetNumMaterials(); ++i)
		{
			if (M->GetMaterial(i) != SkinMaterial && IsSkinSlot(M, i))
			{
				M->SetMaterial(i, SkinMaterial);
			}
		}
	}
}
void APortalisPlayerInfo::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Look)
	{
		Look->Destroy();
	}
	if (Tag)
	{
		Tag->DestroyComponent();
	}
	// Grundpuppe wieder zeigen, falls die Figur bleibt
	if (APawn* P = DressedPawn.Get())
	{
		TArray<USkeletalMeshComponent*> Meshes;
		P->GetComponents(Meshes);
		for (USkeletalMeshComponent* M : Meshes)
		{
			M->SetVisibility(true, false);
		}
	}
	Super::EndPlay(Reason);
}
