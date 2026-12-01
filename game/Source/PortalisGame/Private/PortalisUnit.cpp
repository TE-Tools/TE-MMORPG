#include "PortalisUnit.h"

#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Misc/Paths.h"
#include "PortalisLog.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "PortalisUnit"

FPortalisDamageEvent UPortalisUnitComponent::OnDamage;
FPortalisInteractEvent UPortalisUnitComponent::OnInteract;

namespace
{
	double UnitNow(const UObject* O)
	{
		const UWorld* W = O ? O->GetWorld() : nullptr;
		return W ? W->GetTimeSeconds() : 0.0;
	}
}

UPortalisUnitComponent::UPortalisUnitComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.1f;
}

bool UPortalisUnitComponent::IsStunned() const { return UnitNow(this) < StunnedUntil; }
bool UPortalisUnitComponent::IsSlowed() const { return UnitNow(this) < SlowedUntil; }
bool UPortalisUnitComponent::IsInCombat() const { return UnitNow(this) - LastCombatTime < 6.0; }

void UPortalisUnitComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const double T = UnitNow(this);
	if (bTrainingDummy && T - LastCombatTime > 8.0 && Health < MaxHealth)
	{
		Health = MaxHealth; // Übungspuppe steht wieder heil da
	}
	// Mana füllt sich langsam auf (im Kampf langsamer); Wut sinkt außerhalb des Kampfes langsam
	if (bResourceRegenerates)
	{
		Resource = FMath::Min(MaxResource, Resource + (IsInCombat() ? 1.2f : 4.f) * DeltaTime);
	}
	else if (MaxResource > 0.f && !IsInCombat() && Resource > 0.f)
	{
		Resource = FMath::Max(0.f, Resource - 2.f * DeltaTime);
	}
}

void UPortalisUnitComponent::ApplyDamage(float Amount, bool bCritical)
{
	if (!IsAlive() && Amount > 0.f)
	{
		return;
	}
	if (Amount > 0.f && Absorb > 0.f)
	{
		// Lichtschild fängt Schaden ab, solange er hält
		if (UnitNow(this) < AbsorbUntil)
		{
			const float Taken = FMath::Min(Absorb, Amount);
			Absorb -= Taken;
			Amount -= Taken;
		}
		else
		{
			Absorb = 0.f;
		}
	}
	Health = FMath::Clamp(Health - Amount, bTrainingDummy ? 1.f : 0.f, MaxHealth);
	LastCombatTime = UnitNow(this);
	OnDamage.Broadcast(this, Amount, bCritical);
}

bool UPortalisUnitComponent::IsRooted() const
{
	return UnitNow(this) < RootedUntil;
}

void UPortalisUnitComponent::ApplyMeleeDamage(float Amount, UPortalisUnitComponent* Attacker)
{
	if (!IsAlive())
	{
		return;
	}
	const double T = UnitNow(this);
	const float Parry = ParryChance + (T < ParryBoostUntil ? 0.5f : 0.f);
	if (FMath::FRand() < Parry)
	{
		LastAvoidTime = T;
		LastCombatTime = T;
		OnDamage.Broadcast(this, 0.f, false);   // „0“ = pariert
		return;
	}
	if (T < BlockAllUntil || FMath::FRand() < BlockChance)
	{
		Amount *= 0.6f;
		LastAvoidTime = T;
	}
	ApplyDamage(Amount * DamageTakenMult, false);
	if (Attacker && Attacker->IsAlive() && T < ThornsUntil && ThornsDamage > 0.f)
	{
		Attacker->ApplyDamage(ThornsDamage, false);
	}
}

void UPortalisUnitComponent::AddResource(float Amount)
{
	Resource = FMath::Clamp(Resource + Amount, 0.f, MaxResource);
	LastCombatTime = UnitNow(this);
}

FVector UPortalisUnitComponent::GetHeadLocation() const
{
	const AActor* Owner = GetOwner();
	if (!Owner)
	{
		return FVector::ZeroVector;
	}
	FVector Origin, Extent;
	Owner->GetActorBounds(true, Origin, Extent);
	return FVector(Owner->GetActorLocation().X, Owner->GetActorLocation().Y, Origin.Z + FMath::Max(Extent.Z, HeightCm * 0.5f) + 25.f);
}

UPortalisUnitComponent* UPortalisUnitComponent::Find(const AActor* Actor)
{
	return Actor ? Actor->FindComponentByClass<UPortalisUnitComponent>() : nullptr;
}

// ---------------------------------------------------------------------------------------------

APortalisTrainingDummy::APortalisTrainingDummy()
{
	PrimaryActorTick.bCanEverTick = false;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Pfahl"));
	RootComponent = Body;
	Body->SetStaticMesh(Cylinder.Object);
	Body->SetRelativeScale3D(FVector(0.35f, 0.35f, 1.6f)); // 1,6 m hoch, Mitte bei 80 cm
	Body->SetCollisionProfileName(TEXT("BlockAll"));

	Arms = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Arme"));
	Arms->SetupAttachment(Body);
	Arms->SetStaticMesh(Cube.Object);
	Arms->SetRelativeLocation(FVector(0, 0, 25.f));
	Arms->SetRelativeScale3D(FVector(0.4f / 0.35f, 1.4f / 0.35f, 0.12f / 1.6f));
	Arms->SetCollisionProfileName(TEXT("BlockAll"));

	Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Kopf"));
	Head->SetupAttachment(Body);
	Head->SetStaticMesh(Sphere.Object);
	Head->SetRelativeLocation(FVector(0, 0, 64.f));
	Head->SetRelativeScale3D(FVector(0.42f / 0.35f, 0.42f / 0.35f, 0.42f / 1.6f * 1.1f));
	Head->SetCollisionProfileName(TEXT("BlockAll"));

	Unit = CreateDefaultSubobject<UPortalisUnitComponent>(TEXT("Einheit"));
	Unit->DisplayName = LOCTEXT("Puppe", "Übungspuppe");
	Unit->Level = 1;
	Unit->MaxHealth = Unit->Health = 500.f;
	Unit->bHostile = true;
	Unit->bTrainingDummy = true;
	Unit->HeightCm = 200.f;
}

void APortalisTrainingDummy::BeginPlay()
{
	Super::BeginPlay();
	auto Tint = [this](UStaticMeshComponent* C, const FLinearColor& Color)
	{
		if (UMaterialInstanceDynamic* M = C->CreateDynamicMaterialInstance(0))
		{
			M->SetVectorParameterValue(TEXT("Color"), Color);
		}
	};
	Tint(Body, FLinearColor(0.16f, 0.09f, 0.04f));  // dunkles Holz
	Tint(Arms, FLinearColor(0.2f, 0.12f, 0.05f));
	Tint(Head, FLinearColor(0.55f, 0.43f, 0.18f));  // Stroh
}

// ---------------------------------------------------------------------------------------------

namespace
{
	const TCHAR* AnimBase = TEXT("/Game/Characters/UEFN_Mannequin/Animations/");

	UAnimSequenceBase* LoadAnim(const FString& Relative)
	{
		const FString Name = FPaths::GetBaseFilename(Relative);
		return LoadObject<UAnimSequenceBase>(nullptr, *(FString(AnimBase) + Relative + TEXT(".") + Name));
	}
}

APortalisHumanEnemy::APortalisHumanEnemy()
{
	PrimaryActorTick.bCanEverTick = true;
	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Kapsel"));
	Capsule->InitCapsuleSize(38.f, 90.f);
	Capsule->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	RootComponent = Capsule;

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> Mannequin(TEXT("/Game/Characters/UEFN_Mannequin/Meshes/SKM_UEFN_Mannequin.SKM_UEFN_Mannequin"));
	Driver = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Puppe"));
	Driver->SetupAttachment(Capsule);
	Driver->SetSkeletalMesh(Mannequin.Object);
	Driver->SetRelativeLocationAndRotation(FVector(0, 0, -90.f), FRotator(0, -90.f, 0));
	Driver->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Driver->SetHiddenInGame(true);                      // nur Bewegungsquelle, Kellan ist sichtbar
	Driver->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Driver->bSuppressNotifyEventDispatch = true; // keine Schrittgeräusche aus den Animationen (waren überall zu hören)

	Unit = CreateDefaultSubobject<UPortalisUnitComponent>(TEXT("Einheit"));
	Unit->DisplayName = LOCTEXT("Bandit", "Bandit");
	Unit->Level = 2;
	Unit->MaxHealth = Unit->Health = 180.f;
	Unit->bHostile = true;
	Unit->HeightCm = 185.f;
}

void APortalisHumanEnemy::BeginPlay()
{
	Super::BeginPlay();
	SpawnYaw = GetActorRotation().Yaw;
	IdleAnim = LoadAnim(TEXT("Idle/M_Neutral_Stand_Idle_Loop"));
	HitAnim = LoadAnim(TEXT("Interactions/Shoves/M_relaxed_ragdoll_shove_stand_F_V_"));
	DeathAnim = LoadAnim(TEXT("Interactions/Takedowns/M_relaxed_takedown_stand_F_V_"));
	Play(IdleAnim, true);

	if (UClass* KellanClass = LoadClass<AActor>(nullptr, TEXT("/Game/MetaHumans/Kellan/BP_Kellan.BP_Kellan_C")))
	{
		FActorSpawnParameters P;
		P.Owner = this;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Look = GetWorld()->SpawnActor<AActor>(KellanClass, Driver->GetComponentTransform(), P);
		if (Look)
		{
			Look->AttachToComponent(Driver, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
			Look->SetActorEnableCollision(false);
		}
	}
	else
	{
		Driver->SetHiddenInGame(false); // ohne Kellan wenigstens die Puppe zeigen
		UE_LOG(LogPortalis, Warning, TEXT("Bandit: BP_Kellan fehlt"));
	}
	DamageHandle = UPortalisUnitComponent::OnDamage.AddUObject(this, &APortalisHumanEnemy::OnDamage);
}

void APortalisHumanEnemy::EndPlay(const EEndPlayReason::Type Reason)
{
	UPortalisUnitComponent::OnDamage.Remove(DamageHandle);
	if (Look)
	{
		Look->Destroy();
	}
	Super::EndPlay(Reason);
}

void APortalisHumanEnemy::Play(UAnimSequenceBase* Anim, bool bLoop)
{
	if (Anim)
	{
		Driver->PlayAnimation(Anim, bLoop);
	}
}

void APortalisHumanEnemy::OnDamage(UPortalisUnitComponent* Target, float Amount, bool bCritical)
{
	if (Target != Unit || bDead)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	if (!Unit->IsAlive())
	{
		bDead = true;
		RespawnAt = Now + 12.0;
		Play(DeathAnim, false);
		Capsule->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		return;
	}
	if (HitAnim && Now > BackToIdleAt - 0.4)
	{
		Play(HitAnim, false);
		BackToIdleAt = Now + FMath::Min(HitAnim->GetPlayLength(), 1.3f);
	}
}

void APortalisHumanEnemy::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Now = GetWorld()->GetTimeSeconds();
	if (bDead)
	{
		if (Now > RespawnAt)
		{
			bDead = false;
			Unit->Health = Unit->MaxHealth;
			Unit->StunnedUntil = Unit->SlowedUntil = 0.0;
			Capsule->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
			SetActorRotation(FRotator(0.f, SpawnYaw, 0.f));
			Play(IdleAnim, true);
		}
		return;
	}
	if (BackToIdleAt > 0.0 && Now > BackToIdleAt)
	{
		BackToIdleAt = 0.0;
		Play(IdleAnim, true);
	}
	// Im Kampf zum Spieler drehen
	if (Unit->IsInCombat())
	{
		const APlayerController* PC = GetWorld()->GetFirstPlayerController();
		if (const APawn* Pawn = PC ? PC->GetPawn() : nullptr)
		{
			const float Yaw = (Pawn->GetActorLocation() - GetActorLocation()).Rotation().Yaw;
			SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.f, Yaw, 0.f), DeltaSeconds, 4.f));
		}
	}
}

#undef LOCTEXT_NAMESPACE
