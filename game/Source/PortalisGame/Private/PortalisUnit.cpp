#include "PortalisUnit.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "PortalisUnit"

FPortalisDamageEvent UPortalisUnitComponent::OnDamage;

namespace
{
	double Now(const UObject* O)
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

bool UPortalisUnitComponent::IsStunned() const { return Now(this) < StunnedUntil; }
bool UPortalisUnitComponent::IsSlowed() const { return Now(this) < SlowedUntil; }
bool UPortalisUnitComponent::IsInCombat() const { return Now(this) - LastCombatTime < 6.0; }

void UPortalisUnitComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const double T = Now(this);
	if (bTrainingDummy && T - LastCombatTime > 8.0 && Health < MaxHealth)
	{
		Health = MaxHealth; // Übungspuppe steht wieder heil da
	}
	// Wut sinkt außerhalb des Kampfes langsam
	if (MaxResource > 0.f && !IsInCombat() && Resource > 0.f)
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
	Health = FMath::Clamp(Health - Amount, bTrainingDummy ? 1.f : 0.f, MaxHealth);
	LastCombatTime = Now(this);
	OnDamage.Broadcast(this, Amount, bCritical);
}

void UPortalisUnitComponent::AddResource(float Amount)
{
	Resource = FMath::Clamp(Resource + Amount, 0.f, MaxResource);
	LastCombatTime = Now(this);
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

#undef LOCTEXT_NAMESPACE
