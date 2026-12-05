#include "PortalisNpc.h"
#include "PortalisElementHair.h"
#include "PortalisHUD.h"
#include "PortalisLog.h"
#include "PortalisNpcLook.h"
#include "PortalisUnit.h"
#include "PortalisQuests.h"
#include "PortalisQuestUi.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/TextRenderComponent.h"
#include "Components/InstancedStaticMeshComponent.h"

#include "Animation/AnimSequenceBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "PortalisNpc"

namespace
{
	TSharedPtr<FJsonObject> ReadJson(const FString& Relative)
	{
		FString Text;
		const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../content-data") / Relative);
		if (!FFileHelper::LoadFileToString(Text, *File))
		{
			return nullptr;
		}
		TSharedPtr<FJsonObject> Obj;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
		return FJsonSerializer::Deserialize(Reader, Obj) ? Obj : nullptr;
	}
}

APortalisNpc::APortalisNpc()
{
	PrimaryActorTick.bCanEverTick = true;
	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Kapsel"));
	Capsule->InitCapsuleSize(36.f, 90.f);
	Capsule->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Capsule->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	RootComponent = Capsule;

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> Mannequin(TEXT("/Game/Characters/UEFN_Mannequin/Meshes/SKM_UEFN_Mannequin.SKM_UEFN_Mannequin"));
	Driver = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Puppe"));
	Driver->SetupAttachment(Capsule);
	Driver->SetSkeletalMesh(Mannequin.Object);
	Driver->SetRelativeLocationAndRotation(FVector(0, 0, -90.f), FRotator(0, -90.f, 0));
	Driver->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Driver->SetCollisionResponseToAllChannels(ECR_Ignore);
	Driver->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);   // anklickbar
	Driver->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Driver->bSuppressNotifyEventDispatch = true;

	Unit = CreateDefaultSubobject<UPortalisUnitComponent>(TEXT("Einheit"));
	Unit->bHostile = false;
	Unit->bInteractable = true;

	// Questzeichen über dem Kopf (P2-19): großes gelbes „!“ oder „?“
	Marker = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Questzeichen"));
	Marker->SetupAttachment(Capsule);
	Marker->SetRelativeLocation(FVector(0, 0, 215.f));   // über dem Namensschild
	Marker->SetHorizontalAlignment(EHTA_Center);
	Marker->SetVerticalAlignment(EVRTA_TextCenter);
	Marker->SetWorldSize(110.f);
	Marker->SetTextRenderColor(FColor(255, 215, 40));
	Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Marker->SetText(FText::GetEmpty());
}

void APortalisNpc::Setup(FName InId, const TCHAR* InLookClass, EPortalisNpcSkin InSkin)
{
	Id = InId;
	LookClass = InLookClass;
	Skin = InSkin;
}

APortalisNpc* APortalisNpc::SpawnAt(UWorld* World, FName InId, const FVector2D& Meters, float Yaw, const TCHAR* InLookClass, EPortalisNpcSkin InSkin)
{
	if (!World)
	{
		return nullptr;
	}
	return SpawnAt(World, InId, Meters, Yaw, InLookClass, InSkin, -100000.f);
}

APortalisNpc* APortalisNpc::SpawnAt(UWorld* World, FName InId, const FVector2D& Meters, float Yaw, const TCHAR* InLookClass, EPortalisNpcSkin InSkin, float FloorMeters)
{
	if (!World)
	{
		return nullptr;
	}
	FVector L(Meters.X * 100.f, Meters.Y * 100.f, 0.f);
	if (FloorMeters > -1000.f)
	{
		// Oben in einem Baumhaus (P2-40): ab 2 m über dem gewünschten Boden nach unten, erste Fläche
		FHitResult Hit;
		FCollisionQueryParams Q1(SCENE_QUERY_STAT(PortalisNpcFloor), false);
		const FVector From(L.X, L.Y, FloorMeters * 100.f + 200.f);
		L = World->LineTraceSingleByChannel(Hit, From, From - FVector(0, 0, 1500.f), ECC_WorldStatic, Q1) ? Hit.Location : FVector(L.X, L.Y, FloorMeters * 100.f);
		const FTransform Xf(FRotator(0.f, Yaw, 0.f), L + FVector(0, 0, 92.f));
		FActorSpawnParameters P;
		P.bDeferConstruction = true;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		APortalisNpc* N = World->SpawnActor<APortalisNpc>(APortalisNpc::StaticClass(), Xf, P);
		if (N)
		{
			N->Setup(InId, InLookClass, InSkin);
			N->FinishSpawning(Xf);
		}
		return N;
	}
	// Strahl von oben (hohe Orte mit abdecken); Baumkronen und andere Pflanzen-Instanzen überspringen, sonst steht die Figur im Baum
	// Alle Flächen von oben nach unten sammeln, bis das Gelände kommt. Genommen wird das Gelände – außer es liegt knapp
	// darüber (≤ 1,5 m) ein begehbarer Boden (Platz, Stufe, Plattform). Dächer, Baumkronen, Mauerkronen fallen so weg.
	FCollisionQueryParams Q(SCENE_QUERY_STAT(PortalisNpcGround), false);
	TArray<FVector> Above;
	bool bTerrain = false;
	for (int32 Try = 0; Try < 10; ++Try)
	{
		FHitResult Hit;
		if (!World->LineTraceSingleByChannel(Hit, L + FVector(0, 0, 60000.f), L - FVector(0, 0, 60000.f), ECC_WorldStatic, Q) || !Hit.GetActor())
		{
			break;
		}
		static UClass* LandscapeClass = FindObject<UClass>(nullptr, TEXT("/Script/Landscape.LandscapeProxy"));   // ohne Modul-Abhängigkeit
		if (LandscapeClass && Hit.GetActor()->IsA(LandscapeClass))
		{
			float Z = Hit.Location.Z;
			for (const FVector& A : Above)
			{
				if (A.Z > Z && A.Z - Hit.Location.Z <= 60.f)
				{
					Z = A.Z;
				}
			}
			L = FVector(L.X, L.Y, Z);
			bTerrain = true;
			break;
		}
		Above.Add(Hit.Location);
		Q.AddIgnoredActor(Hit.GetActor());
	}
	if (!bTerrain && Above.Num() > 0)
	{
		L = Above[0];   // kein Gelände (z. B. Instanz): oberste Fläche wie bisher
	}
	const FTransform Xf(FRotator(0.f, Yaw, 0.f), L + FVector(0, 0, 92.f));
	FActorSpawnParameters P;
	P.bDeferConstruction = true;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	APortalisNpc* N = World->SpawnActor<APortalisNpc>(APortalisNpc::StaticClass(), Xf, P);
	if (N)
	{
		N->Setup(InId, InLookClass, InSkin);
		N->FinishSpawning(Xf);
	}
	return N;
}

void APortalisNpc::LoadTexts()
{
	FText Name = FText::FromName(Id), Title;
	if (const TSharedPtr<FJsonObject> Npc = ReadJson(FString::Printf(TEXT("npcs/%s.json"), *Id.ToString())))
	{
		Name = FText::FromString(Npc->GetStringField(TEXT("name")));
		FString T;
		if (Npc->TryGetStringField(TEXT("title"), T))
		{
			Title = FText::FromString(T);
		}
	}
	Unit->DisplayName = Name;
	Unit->Title = Title;
	if (const TSharedPtr<FJsonObject> Dialog = ReadJson(FString::Printf(TEXT("dialogs/%s.json"), *Id.ToString())))
	{
		for (const TCHAR* Field : {TEXT("greetings"), TEXT("rumors")})
		{
			const TArray<TSharedPtr<FJsonValue>>* Arr = nullptr;
			if (!Dialog->TryGetArrayField(Field, Arr))
			{
				continue;
			}
			for (const TSharedPtr<FJsonValue>& V : *Arr)
			{
				const TSharedPtr<FJsonObject>* O = nullptr;
				FString Text;
				// Begrüßungen mit Bedingung („after“ eine Quest) gibt es erst mit dem Questsystem
				if (V->TryGetObject(O) && !(*O)->HasField(TEXT("when")) && (*O)->TryGetStringField(TEXT("text"), Text))
				{
					Lines.Add(Text);
				}
			}
		}
	}
	if (Lines.Num() == 0)
	{
		Lines.Add(LOCTEXT("Hallo", "Sei gegrüßt.").ToString());
	}
}

void APortalisNpc::BeginPlay()
{
	Super::BeginPlay();
	LoadTexts();
	Unit->Level = 10;
	Unit->MaxHealth = Unit->Health = 2000.f;
	HomeYaw = GetActorRotation().Yaw;
	if (UAnimSequenceBase* Idle = LoadObject<UAnimSequenceBase>(nullptr, TEXT("/Game/Characters/UEFN_Mannequin/Animations/Idle/M_Neutral_Stand_Idle_Loop.M_Neutral_Stand_Idle_Loop")))
	{
		Driver->PlayAnimation(Idle, true);
	}
	UClass* Cls = LookClass ? LoadClass<AActor>(nullptr, LookClass) : nullptr;
	if (Cls)
	{
		Driver->SetVisibility(false, false);
		FActorSpawnParameters P;
		P.Owner = this;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Look = GetWorld()->SpawnActor<AActor>(Cls, Driver->GetComponentTransform(), P);
		if (Look)
		{
			Look->AttachToComponent(Driver, FAttachmentTransformRules::SnapToTargetIncludingScale);
			Look->SetActorEnableCollision(false);
			// Eigenes Aussehen je Figur (Kleidung, Haare, Haut, Größe), fest aus der Id; Block "aussehen" in der NPC-Datei hat Vorrang
			TSharedPtr<FJsonObject> Over;
			const TSharedPtr<FJsonObject>* Aus = nullptr;
			if (const TSharedPtr<FJsonObject> Npc = ReadJson(FString::Printf(TEXT("npcs/%s.json"), *Id.ToString())); Npc && Npc->TryGetObjectField(TEXT("aussehen"), Aus))
			{
				Over = *Aus;
			}
			const FPortalisNpcLookRoll Roll = PortalisNpcLook::Roll(Id.ToString(), false, Over);
			PortalisNpcLook::Apply(Look, Roll, Skin == EPortalisNpcSkin::Normal);
			Driver->SetRelativeScale3D(FVector(Roll.Height));
			Unit->HeightCm *= Roll.Height;
		}
	}
	// Steckt die Figur in einem Haus oder einer Wand? (Thomas 05.12.: NPC stand im Haus, Quest nicht annehmbar) → Warnung im Protokoll
	{
		TArray<FOverlapResult> Overlaps;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(PortalisNpcInWall), false, this);
		if (Look)
		{
			Q.AddIgnoredActor(Look);
		}
		static UClass* LandscapeClass = FindObject<UClass>(nullptr, TEXT("/Script/Landscape.LandscapeProxy"));
		GetWorld()->OverlapMultiByChannel(Overlaps, GetActorLocation() + FVector(0, 0, 20.f), FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeCapsule(25.f, 60.f), Q);
		for (const FOverlapResult& O : Overlaps)
		{
			const AActor* A = O.GetActor();
			if (A && !(LandscapeClass && A->IsA(LandscapeClass)) && O.Component.IsValid() && O.Component->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block)
			{
				UE_LOG(LogPortalis, Warning, TEXT("[Figur] %s steckt in %s (%s) – Platz verschieben!"), *Id.ToString(), *A->GetName(), *O.Component->GetName());
				break;
			}
		}
	}
	InteractHandle = UPortalisUnitComponent::OnInteract.AddUObject(this, &APortalisNpc::OnInteract);
	UE_LOG(LogPortalis, Display, TEXT("[Figur] %s (%s) bei %s, %d Sätze"), *Unit->DisplayName.ToString(), *Id.ToString(), *GetActorLocation().ToCompactString(), Lines.Num());
}

void APortalisNpc::EndPlay(const EEndPlayReason::Type Reason)
{
	UPortalisUnitComponent::OnInteract.Remove(InteractHandle);
	if (Look)
	{
		Look->Destroy();
	}
	Super::EndPlay(Reason);
}

void APortalisNpc::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Haut der Völker auf die nachgeladene Figur legen (Material mit Parametern Glut/RissFarbe/HautFarbe)
	if (Skin != EPortalisNpcSkin::Normal && SkinChecks < 5)
	{
		++SkinChecks;
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Portalis/Materialien/M_Portalis_Ezhari_Haut.M_Portalis_Ezhari_Haut"));
		if (Base)
		{
			UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, this);
			const bool bFrost = Skin == EPortalisNpcSkin::Rhimen;
			if (Skin == EPortalisNpcSkin::Ezhari)
			{
				// Ezhari (PC 1): Aschehaut mit glühenden Rissen, Hautfarbe = Vorgabe des Materials
				MID->SetScalarParameterValue(TEXT("Glut"), 7.f);
				MID->SetVectorParameterValue(TEXT("RissFarbe"), FLinearColor(1.f, 0.42f, 0.06f));
			}
			else if (Skin == EPortalisNpcSkin::Nerai)
			{
				// Nerai (Wasser, P2-24): blaue Haut mit schimmernden Schuppenlinien in hellem Türkis
				MID->SetScalarParameterValue(TEXT("Glut"), 3.f);
				MID->SetVectorParameterValue(TEXT("RissFarbe"), FLinearColor(0.55f, 0.95f, 1.f));
				MID->SetVectorParameterValue(TEXT("HautFarbe"), FLinearColor(0.10f, 0.38f, 0.55f));
			}
			else
			{
				// Aeren (Luft, E51/E53; früher Rhimen-Eis): blasse Haut mit feinen, hellen Windlinien in Türkis-Weiß
				MID->SetScalarParameterValue(TEXT("Glut"), bFrost ? 2.2f : 1.5f);
				MID->SetVectorParameterValue(TEXT("RissFarbe"), bFrost ? FLinearColor(0.62f, 1.f, 0.92f) : FLinearColor(0.5f, 0.95f, 0.35f));
				MID->SetVectorParameterValue(TEXT("HautFarbe"), bFrost ? FLinearColor(0.72f, 0.74f, 0.76f) : FLinearColor(0.16f, 0.13f, 0.07f));
			}
			TArray<USkeletalMeshComponent*> Meshes;
			if (Look)
			{
				Look->GetComponents(Meshes);
			}
			else
			{
				Meshes.Add(Driver);
			}
			// Nur Haut färben, Kleidung bleibt (Thomas 01.12.: „keine Figuren als Cyborg, alle sollen etwas anhaben“).
			// Erkannt am Namen des Materialplatzes bzw. Materials; ohne eigenes Aussehen (Puppe) wie bisher alles.
			// („body“/„hand“ bewusst nicht: „lowerbody“ ist bei Twinblast die Hose, „teethandtongue“ enthält „hand“)
			static const TCHAR* SkinWords[] = { TEXT("skin"), TEXT("head"), TEXT("face"), TEXT("haut"), TEXT("_arms") };
			for (USkeletalMeshComponent* M : Meshes)
			{
				const TArray<FName> Slots = M->GetMaterialSlotNames();
				for (int32 i = 0; i < M->GetNumMaterials(); ++i)
				{
					FString Key = Slots.IsValidIndex(i) ? Slots[i].ToString() : FString();
					if (const UMaterialInterface* Old = M->GetMaterial(i))
					{
						Key += TEXT(" ") + Old->GetName();
					}
					Key = Key.ToLower();
					bool bSkin = !Look;
					for (const TCHAR* W : SkinWords)
					{
						bSkin |= Key.Contains(W);
					}
					if (SkinChecks == 1)
					{
						UE_LOG(LogPortalis, Display, TEXT("[Figur] %s Platz %d: %s → %s"), *Id.ToString(), i, *Key, bSkin ? TEXT("Haut") : TEXT("Kleidung"));
					}
					if (bSkin)
					{
						M->SetMaterial(i, MID);
					}
				}
			}
		}
	}

	MarkerTimer -= DeltaSeconds;
	if (MarkerTimer <= 0.f)
	{
		MarkerTimer = 0.5f;
		UpdateMarker();
		// Haare im Volks-Element (E71): Volk aus der Haut der Figur (Reihenfolge wie EPortalisNpcSkin; 4 = Nerai, P2-24)
		static const TCHAR* const SkinPeople[] = { TEXT("mensch"), TEXT("rhimen"), TEXT("velthari"), TEXT("ezhari"), TEXT("nerai") };
		const int32 SkinIndex = (int32)Skin;
		if (Look && SkinIndex > 0 && SkinIndex < UE_ARRAY_COUNT(SkinPeople))
		{
			PortalisElementHair::PaintActor(Look, SkinPeople[SkinIndex]);
		}
	}

	// Zum Spieler drehen, wenn er nah ist; sonst zurück in die Ausgangsrichtung
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APawn* Player = PC ? PC->GetPawn() : nullptr;
	float GoalYaw = HomeYaw;
	if (Player && FVector::Dist2D(Player->GetActorLocation(), GetActorLocation()) < 700.f)
	{
		GoalYaw = (Player->GetActorLocation() - GetActorLocation()).GetSafeNormal2D().Rotation().Yaw;
	}
	const FRotator Now = GetActorRotation();
	SetActorRotation(FMath::RInterpTo(Now, FRotator(0.f, GoalYaw, 0.f), DeltaSeconds, 3.f));
}

void APortalisNpc::OnInteract(UPortalisUnitComponent* Who, APawn* Player)
{
	if (Who != Unit || Lines.Num() == 0)
	{
		return;
	}
	// Questsystem (P2-19): Hat die Figur Quests (anbieten oder abgeben), öffnet sich das Gespräch statt der Sprechblase
	if (UPortalisQuestUiSubsystem* Ui = GetWorld()->GetSubsystem<UPortalisQuestUiSubsystem>())
	{
		if (Ui->OpenTalk(Id, Unit->DisplayName))
		{
			UpdateMarker();
			return;
		}
	}
	if (UPortalisHUDSubsystem* Hud = GetWorld()->GetSubsystem<UPortalisHUDSubsystem>())
	{
		Hud->AddFloatingText(Unit, Lines[NextLine % Lines.Num()], FLinearColor(1.f, 0.93f, 0.75f));
	}
	++NextLine;
}

void APortalisNpc::UpdateMarker()
{
	// Gelbes „!“ = Quest verfügbar, „?“ = Quest abgeben (wie gewohnt), sonst nichts
	const UPortalisQuestSubsystem* Q = GetGameInstance() ? GetGameInstance()->GetSubsystem<UPortalisQuestSubsystem>() : nullptr;
	const UPortalisQuestUiSubsystem* Ui = GetWorld()->GetSubsystem<UPortalisQuestUiSubsystem>();
	const int32 M = Q && Ui ? Q->MarkerFor(Id, Ui->PlayerLevel()) : 0;
	if (M != LastMarker)
	{
		LastMarker = M;
		UE_LOG(LogPortalis, Display, TEXT("[Figur] %s: Questzeichen %s"), *Id.ToString(), M == 2 ? TEXT("?") : M == 1 ? TEXT("!") : TEXT("keins"));
	}
	Marker->SetText(FText::FromString(M == 2 ? TEXT("?") : M == 1 ? TEXT("!") : TEXT("")));
	// Immer zur Kamera drehen
	if (const APlayerController* PC = GetWorld()->GetFirstPlayerController(); PC && PC->PlayerCameraManager)
	{
		const FVector ToCam = PC->PlayerCameraManager->GetCameraLocation() - Marker->GetComponentLocation();
		Marker->SetWorldRotation(FRotator(0.f, ToCam.Rotation().Yaw, 0.f));
	}
}

#undef LOCTEXT_NAMESPACE
