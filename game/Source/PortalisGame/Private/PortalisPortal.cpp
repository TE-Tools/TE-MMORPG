#include "PortalisPortal.h"
#include "PortalisHUD.h"
#include "PortalisLog.h"
#include "PortalisUnit.h"

#include "Animation/AnimSequenceBase.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "DefaultMovementSet/InstantMovementEffects/BasicInstantMovementEffects.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "ImageUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/ConfigCacheIni.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Paths.h"
#include "MoverComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "PortalisPortal"

namespace
{
	const TCHAR* TravelSection = TEXT("Portalis.Reise");

	void Tint(UNiagaraComponent* C, UNiagaraSystem* System, const FLinearColor& Color)
	{
		TArray<FNiagaraVariable> Params;
		System->GetExposedParameters().GetUserParameters(Params);
		for (const FNiagaraVariable& V : Params)
		{
			FString N = V.GetName().ToString();
			N.RemoveFromStart(TEXT("User."));
			if (!N.StartsWith(TEXT("Color")))
			{
				continue;
			}
			const FLinearColor Col = N.Contains(TEXT("Smoke")) ? FLinearColor(Color.R * 0.2f, Color.G * 0.2f, Color.B * 0.2f, 0.6f) : Color * 3.f;
			if (V.GetType() == FNiagaraTypeDefinition::GetColorDef()) { C->SetVariableLinearColor(FName(*N), Col); }
			else if (V.GetType() == FNiagaraTypeDefinition::GetVec3Def()) { C->SetVariableVec3(FName(*N), FVector(Col.R, Col.G, Col.B)); }
			else if (V.GetType() == FNiagaraTypeDefinition::GetVec4Def()) { C->SetVariableVec4(FName(*N), FVector4(Col.R, Col.G, Col.B, Col.A)); }
		}
	}

	void Burst(UWorld* World, const TCHAR* Path, const FVector& Where, const FRotator& Rot, float Scale, const FLinearColor& Color)
	{
		if (UNiagaraSystem* Sys = LoadObject<UNiagaraSystem>(nullptr, Path))
		{
			if (UNiagaraComponent* C = UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, Sys, Where, Rot, FVector(Scale), true, false))
			{
				Tint(C, Sys, Color);
				C->Activate(true);
			}
		}
	}
}

namespace
{
	FAutoConsoleCommandWithWorldAndArgs CmdReise(TEXT("portalis.Reise"), TEXT("Direkt in ein Gebiet reisen: portalis.Reise Glutkessel | Falkenrast"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (World && Args.Num() > 0)
			{
				GConfig->SetString(TravelSection, TEXT("Ankunft"), *Args[0], GGameUserSettingsIni);
				GConfig->Flush(false, GGameUserSettingsIni);
				UGameplayStatics::OpenLevel(World, FName(*Args[0]));
			}
		}));
}

// ---------------------------------------------------------------------------------------------
// Portal
// ---------------------------------------------------------------------------------------------

APortalisPortal::APortalisPortal()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Wurzel"));
	RootComponent = Root;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
	Window = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Fenster"));
	Window->SetupAttachment(Root);
	Window->SetStaticMesh(Plane.Object);
	// Fläche steht aufrecht, Blick entlang X; 2,6 m breit, 3,4 m hoch, unten 10 cm über dem Boden
	Window->SetRelativeLocationAndRotation(FVector(0, 0, 180.f), FRotator(0.f, 0.f, 90.f));
	Window->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
	Window->SetRelativeScale3D(FVector(3.4f, 2.6f, 1.f));
	Window->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Window->SetCastShadow(false);

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Durchgang"));
	Trigger->SetupAttachment(Root);
	Trigger->SetRelativeLocation(FVector(0, 0, 160.f));
	Trigger->InitBoxExtent(FVector(45.f, 110.f, 150.f));
	Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Trigger->SetGenerateOverlapEvents(true);

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Schild"));
	Label->SetupAttachment(Root);
	Label->SetRelativeLocation(FVector(0, 0, 385.f));
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(26.f);
	Label->SetTextRenderColor(FColor(255, 225, 150));

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Licht"));
	Light->SetupAttachment(Root);
	Light->SetRelativeLocation(FVector(80.f, 0, 180.f));
	Light->SetIntensity(6000.f);
	Light->SetAttenuationRadius(900.f);
	Light->SetCastShadows(false);
}

void APortalisPortal::Setup(const FPortalisPortalTarget& InTarget)
{
	Target = InTarget;
}

void APortalisPortal::BeginPlay()
{
	Super::BeginPlay();
	OpenedAt = GetWorld()->GetTimeSeconds();
	if (UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Portalis/Materialien/M_Portalis_Portal.M_Portalis_Portal")))
	{
		Mat = UMaterialInstanceDynamic::Create(Base, this);
		const FString File = FPaths::ProjectContentDir() / TEXT("Slate/Portal") / (Target.Image + TEXT(".jpg"));
		Image = FImageUtils::ImportFileAsTexture2D(File);
		if (Image)
		{
			Mat->SetTextureParameterValue(TEXT("Ziel"), Image);
		}
		else
		{
			UE_LOG(LogPortalis, Warning, TEXT("[Portal] Bild der Zielwelt fehlt: %s"), *File);
		}
		Mat->SetVectorParameterValue(TEXT("Rand"), Target.Rim);
		Mat->SetScalarParameterValue(TEXT("Offen"), 0.f);
		Window->SetMaterial(0, Mat);
	}
	else
	{
		UE_LOG(LogPortalis, Warning, TEXT("[Portal] Material fehlt – tools/editor-scripts/material_portal_bauen.py ausführen"));
	}
	Light->SetLightColor(Target.Rim);
	const FVector Base = GetActorLocation();
	Burst(GetWorld(), TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle1.NS_Free_Magic_Circle1"), Base + FVector(0, 0, 5), FRotator::ZeroRotator, 1.1f, Target.Rim);
	Burst(GetWorld(), TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Buff.NS_Free_Magic_Buff"), Base, FRotator::ZeroRotator, 1.3f, Target.Rim);
	UE_LOG(LogPortalis, Display, TEXT("[Portal] offen nach %s (%s) für %.0f s"), *Target.Name.ToString(), *Target.Map, OpenSeconds);
}

float APortalisPortal::GetRemaining() const
{
	return FMath::Max(0.f, OpenSeconds - float(GetWorld()->GetTimeSeconds() - OpenedAt));
}

void APortalisPortal::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Age = float(GetWorld()->GetTimeSeconds() - OpenedAt);
	const float Remaining = OpenSeconds - Age;
	if (Remaining <= 0.f)
	{
		Destroy();
		return;
	}
	// aufgehen (0,8 s) und am Ende zugehen (1 s)
	const float Open = FMath::Min(FMath::InterpEaseOut(0.f, 1.f, FMath::Clamp(Age / 0.8f, 0.f, 1.f), 2.f), FMath::Clamp(Remaining / 1.f, 0.f, 1.f));
	if (Mat)
	{
		Mat->SetScalarParameterValue(TEXT("Offen"), Open);
	}
	Light->SetIntensity(6000.f * Open * (0.85f + 0.15f * FMath::Sin(Age * 6.f)));
	Label->SetText(FText::Format(LOCTEXT("Schild", "Tor nach {0}  ·  {1} s"), Target.Name, FText::AsNumber(FMath::CeilToInt(Remaining))));
	// Schild zur Kamera drehen
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (PC->PlayerCameraManager)
		{
			const FVector ToCam = PC->PlayerCameraManager->GetCameraLocation() - Label->GetComponentLocation();
			Label->SetWorldRotation(FRotator(0.f, ToCam.Rotation().Yaw, 0.f));
		}
	}
	// Jeder Spieler darf hindurch, solange das Tor offen ist
	if (Open > 0.6f && !bTraveling)
	{
		TArray<AActor*> Inside;
		Trigger->GetOverlappingActors(Inside, APawn::StaticClass());
		for (AActor* A : Inside)
		{
			APawn* P = Cast<APawn>(A);
			if (P && P->IsPlayerControlled())
			{
				Travel(P);
				break;
			}
		}
	}
}

void APortalisPortal::Travel(APawn* Pawn)
{
	if (!Pawn->IsLocallyControlled())
	{
		return; // im Einzelspieler-Prototyp reist nur der eigene Spieler; später schickt der Server jeden einzeln
	}
	bTraveling = true;
	UE_LOG(LogPortalis, Display, TEXT("[Portal] Reise nach %s"), *Target.Map);
	GConfig->SetString(TravelSection, TEXT("Ankunft"), *Target.Map, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
	UGameplayStatics::OpenLevel(this, FName(*Target.Map));
}

// ---------------------------------------------------------------------------------------------
// Portalmagier(in)
// ---------------------------------------------------------------------------------------------

APortalisPortalNpc::APortalisPortalNpc()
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
}

void APortalisPortalNpc::Setup(const FText& InName, const FText& InTitle, const TCHAR* InLookClass, bool bInFireSkin, const FPortalisPortalTarget& InTarget)
{
	NpcName = InName;
	NpcTitle = InTitle;
	LookClass = InLookClass;
	bFireSkin = bInFireSkin;
	Target = InTarget;
}

void APortalisPortalNpc::BeginPlay()
{
	Super::BeginPlay();
	Unit->DisplayName = NpcName;
	Unit->Title = NpcTitle;
	Unit->Level = 30;
	Unit->MaxHealth = Unit->Health = 5000.f;
	if (UAnimSequenceBase* Idle = LoadObject<UAnimSequenceBase>(nullptr, TEXT("/Game/Characters/UEFN_Mannequin/Animations/Idle/M_Neutral_Stand_Idle_Loop.M_Neutral_Stand_Idle_Loop")))
	{
		Driver->PlayAnimation(Idle, true);
	}
	UClass* Cls = LookClass ? LoadClass<AActor>(nullptr, LookClass) : nullptr;
	if (Cls)
	{
		Driver->SetVisibility(false, false);   // unsichtbar, bleibt aber anklickbar
		FActorSpawnParameters P;
		P.Owner = this;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Look = GetWorld()->SpawnActor<AActor>(Cls, Driver->GetComponentTransform(), P);
		if (Look)
		{
			Look->AttachToComponent(Driver, FAttachmentTransformRules::SnapToTargetIncludingScale);
			Look->SetActorEnableCollision(false);
		}
	}
	InteractHandle = UPortalisUnitComponent::OnInteract.AddUObject(this, &APortalisPortalNpc::OnInteract);
}

void APortalisPortalNpc::EndPlay(const EEndPlayReason::Type Reason)
{
	UPortalisUnitComponent::OnInteract.Remove(InteractHandle);
	if (Look)
	{
		Look->Destroy();
	}
	Super::EndPlay(Reason);
}

void APortalisPortalNpc::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	APawn* Player = PC ? PC->GetPawn() : nullptr;

	// Feuerhaut (Ezhari) auf die nachgeladene Figur legen
	if (bFireSkin && Look && SkinChecks < 5)
	{
		++SkinChecks;
		if (UMaterialInterface* Skin = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Portalis/Materialien/M_Portalis_Ezhari_Haut.M_Portalis_Ezhari_Haut")))
		{
			UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Skin, this);
			MID->SetScalarParameterValue(TEXT("Glut"), 7.f);
			MID->SetVectorParameterValue(TEXT("RissFarbe"), FLinearColor(1.f, 0.42f, 0.06f));
			TArray<USkeletalMeshComponent*> Meshes;
			Look->GetComponents(Meshes);
			for (USkeletalMeshComponent* M : Meshes)
			{
				for (int32 i = 0; i < M->GetNumMaterials(); ++i) { M->SetMaterial(i, MID); }
			}
		}
	}

	// Ankunft durch ein Portal: Spieler vor die Magierin stellen, Blick zu ihr
	if (Player)
	{
		FString Arrival;
		GConfig->GetString(TEXT("Portalis.Reise"), TEXT("Ankunft"), Arrival, GGameUserSettingsIni);
		if (!Arrival.IsEmpty() && GetWorld()->GetMapName().EndsWith(Arrival))
		{
			GConfig->SetString(TEXT("Portalis.Reise"), TEXT("Ankunft"), TEXT(""), GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
			const FVector Spot = GetActorLocation() + GetActorForwardVector() * 650.f + GetActorRightVector() * 250.f + FVector(0, 0, 20.f);
			const FRotator Face = (GetActorLocation() - Spot).GetSafeNormal2D().Rotation();
			if (UMoverComponent* Mover = Player->FindComponentByClass<UMoverComponent>())
			{
				TSharedPtr<FTeleportEffect> T = MakeShared<FTeleportEffect>();
				T->TargetLocation = Spot;
				T->bUseActorRotation = false;
				T->TargetRotation = Face;
				Mover->QueueInstantMovementEffect(T);
			}
			else
			{
				Player->SetActorLocationAndRotation(Spot, Face);
			}
			Burst(GetWorld(), TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Buff.NS_Free_Magic_Buff"), Spot - FVector(0, 0, 90), FRotator::ZeroRotator, 1.2f, Target.Rim);
			if (UPortalisHUDSubsystem* Hud = GetWorld()->GetSubsystem<UPortalisHUDSubsystem>())
			{
				Hud->AddFloatingText(Unit, LOCTEXT("Willkommen", "Willkommen, Reisende!").ToString(), FLinearColor(1.f, 0.9f, 0.6f));
			}
			UE_LOG(LogPortalis, Display, TEXT("[Portal] angekommen bei %s"), *NpcName.ToString());
		}
	}
}

void APortalisPortalNpc::OnInteract(UPortalisUnitComponent* Who, APawn* Player)
{
	if (Who != Unit)
	{
		return;
	}
	UPortalisHUDSubsystem* Hud = GetWorld()->GetSubsystem<UPortalisHUDSubsystem>();
	if (Portal.IsValid())
	{
		if (Hud)
		{
			Hud->AddFloatingText(Unit, FText::Format(LOCTEXT("SchonOffen", "Das Tor steht noch {0} Sekunden offen."), FText::AsNumber(FMath::CeilToInt(Portal->GetRemaining()))).ToString(), FLinearColor(1.f, 0.9f, 0.6f));
		}
		return;
	}
	// Portal neben der Magierin, Fenster zeigt in ihre Blickrichtung
	const FVector Fwd = GetActorForwardVector().GetSafeNormal2D();
	const FVector Right = FVector::CrossProduct(FVector::UpVector, Fwd);
	FVector Where = GetActorLocation() + Fwd * 220.f - Right * 330.f;
	FHitResult Hit;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(PortalisPortalGround), false, this);
	if (Player) { Q.AddIgnoredActor(Player); }
	if (GetWorld()->LineTraceSingleByChannel(Hit, Where + FVector(0, 0, 300), Where - FVector(0, 0, 800), ECC_WorldStatic, Q))
	{
		Where = Hit.Location;
	}
	FActorSpawnParameters P;
	P.bDeferConstruction = true;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FTransform Xf(Fwd.Rotation(), Where);
	APortalisPortal* NewPortal = GetWorld()->SpawnActor<APortalisPortal>(APortalisPortal::StaticClass(), Xf, P);
	if (NewPortal)
	{
		NewPortal->Setup(Target);
		NewPortal->FinishSpawning(Xf);
		Portal = NewPortal;
	}
	if (Hud)
	{
		Hud->AddFloatingText(Unit, FText::Format(LOCTEXT("Offen", "Das Tor nach {0} ist offen – 30 Sekunden!"), Target.Name).ToString(), FLinearColor(1.f, 0.9f, 0.6f));
	}
}

#undef LOCTEXT_NAMESPACE
