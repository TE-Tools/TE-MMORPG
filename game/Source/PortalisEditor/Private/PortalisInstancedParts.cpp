// Instanz-Gruppen für Weltskripte (PC 2): viele gleiche Bauteile als ein Bauteil mit vielen Instanzen.
// Spart Zeichenaufrufe – Lethwyn hatte ~19 000 einzelne StaticMeshActors (42 FPS).
#include "PortalisWorldBuilder.h"
#include "PortalisLog.h"
#include "Editor.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

FString UPortalisWorldBuilder::SpawnInstancedParts(const FString& MeshPath, const FString& MaterialPath, const TArray<FTransform>& Transforms,
	bool bCollide, bool bShadow, const FString& Label, float CullDistance)
{
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *MeshPath);
	if (!World || !Mesh || Transforms.Num() == 0)
	{
		return FString::Printf(TEXT("FEHLER: %s – keine Welt, kein Modell oder keine Teile"), *Label);
	}
	UMaterialInterface* Mat = MaterialPath.IsEmpty() ? nullptr : LoadObject<UMaterialInterface>(nullptr, *MaterialPath);

	AActor* Holder = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity);
	USceneComponent* Root = NewObject<USceneComponent>(Holder, TEXT("Wurzel"));
	Holder->SetRootComponent(Root);
	Holder->AddInstanceComponent(Root);
	Root->RegisterComponent();
	Holder->SetActorLabel(Label);

	UHierarchicalInstancedStaticMeshComponent* H = NewObject<UHierarchicalInstancedStaticMeshComponent>(Holder, TEXT("Teile"));
	H->SetMobility(EComponentMobility::Static);
	H->SetupAttachment(Root);
	H->SetStaticMesh(Mesh);
	if (Mat)
	{
		H->SetMaterial(0, Mat);
	}
	H->SetCastShadow(bShadow);
	if (CullDistance > 0.f)
	{
		H->InstanceStartCullDistance = FMath::RoundToInt(CullDistance * 0.85f);
		H->InstanceEndCullDistance = FMath::RoundToInt(CullDistance);
	}
	if (bCollide)
	{
		H->SetCollisionProfileName(TEXT("BlockAll"));
	}
	else
	{
		H->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		H->SetCanEverAffectNavigation(false);
	}
	Holder->AddInstanceComponent(H);
	H->RegisterComponent();
	H->AddInstances(Transforms, false, true);
	return FString::Printf(TEXT("%s: %d Teile"), *Label, Transforms.Num());
}
