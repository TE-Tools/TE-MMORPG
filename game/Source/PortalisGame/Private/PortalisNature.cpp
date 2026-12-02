#include "PortalisNature.h"
#include "PortalisLog.h"

#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Camera/PlayerCameraManager.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"

namespace
{
	TAutoConsoleVariable<bool> CVarNature(TEXT("portalis.Naturzauber"), true,
		TEXT("Blumenwiesen, Schmetterlinge und Feen im Grünschleier (Thomas 01.12.)"));

	constexpr int32 NumButterflies = 36;   // Bildrate (02.12.): vorher 60
	constexpr int32 NumFairies = 16;        // vorher 24
	constexpr int32 WingsPerFlyer = 4;
	constexpr float ButterflyFar = 4500.f;   // weiter weg → taucht woanders neu auf
	constexpr float FairyFar = 4000.f;

	const FLinearColor StemGreen(0.10f, 0.42f, 0.06f);
	const FLinearColor LeafGreen(0.16f, 0.55f, 0.08f);

	UClass* LandscapeClass()
	{
		static UClass* C = FindObject<UClass>(nullptr, TEXT("/Script/Landscape.LandscapeProxy"));
		return C;
	}
}

bool UPortalisNatureSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	return Super::ShouldCreateSubsystem(Outer);
}

void UPortalisNatureSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	bActive = false;
	if (!InWorld.IsGameWorld() || !CVarNature.GetValueOnGameThread())
	{
		return;
	}
	const bool bMap = InWorld.GetMapName().Contains(TEXT("Gruenschleier"));
	if (!bMap && !FParse::Param(FCommandLine::Get(), TEXT("PortalisNaturzauber")))
	{
		return;
	}

	Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Portalis/Materialien/M_Portalis_Instanzfarbe.M_Portalis_Instanzfarbe"));
	if (!Material)
	{
		UE_LOG(LogPortalis, Warning, TEXT("[Natur] M_Portalis_Instanzfarbe fehlt (material_natur_bauen.py) – Blumen ohne Farbe"));
		Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	}
	Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (!Sphere || !Cylinder)
	{
		return;
	}

	// Gelände-Grenzen
	Bounds = FBox(ForceInit);
	if (UClass* LC = LandscapeClass())
	{
		for (TActorIterator<AActor> It(&InWorld); It; ++It)
		{
			if (It->IsA(LC))
			{
				Bounds += It->GetComponentsBoundingBox();
			}
		}
	}
	if (!Bounds.IsValid)
	{
		UE_LOG(LogPortalis, Warning, TEXT("[Natur] kein Gelände gefunden"));
		return;
	}

	FActorSpawnParameters P;
	P.ObjectFlags |= RF_Transient;
	Holder = InWorld.SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, P);
	USceneComponent* Root = NewObject<USceneComponent>(Holder, TEXT("Wurzel"));
	Holder->SetRootComponent(Root);
	Root->RegisterComponent();
#if WITH_EDITOR
	Holder->SetActorLabel(TEXT("Naturzauber"));
#endif

	auto Make = [this, Root](auto* Comp, UStaticMesh* Mesh, int32 CullEnd)
	{
		Comp->SetStaticMesh(Mesh);
		Comp->SetMaterial(0, Material);
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Comp->SetCanEverAffectNavigation(false);
		Comp->SetCastShadow(false);
		Comp->SetNumCustomDataFloats(4);
		if (CullEnd > 0)
		{
			Comp->SetCullDistances(CullEnd * 3 / 4, CullEnd);
		}
		Comp->SetupAttachment(Root);
		Comp->RegisterComponent();
		return Comp;
	};
	SmallPetals = Make(NewObject<UHierarchicalInstancedStaticMeshComponent>(Holder, TEXT("Blueten")), Sphere, 6000);
	SmallStems = Make(NewObject<UHierarchicalInstancedStaticMeshComponent>(Holder, TEXT("Stiele")), Cylinder, 4000);
	BigPetals = Make(NewObject<UHierarchicalInstancedStaticMeshComponent>(Holder, TEXT("Riesenblueten")), Sphere, 25000);
	BigStems = Make(NewObject<UHierarchicalInstancedStaticMeshComponent>(Holder, TEXT("Riesenstiele")), Cylinder, 25000);
	Bodies = Make(NewObject<UInstancedStaticMeshComponent>(Holder, TEXT("Koerper")), Sphere, 0);
	Wings = Make(NewObject<UInstancedStaticMeshComponent>(Holder, TEXT("Fluegel")), Sphere, 0);

	const double T0 = FPlatformTime::Seconds();
	BuildMeadows(InWorld);

	// Flieger anlegen (Flügel-Instanzen bleiben in fester Reihenfolge: Flieger i → Flügel 4i..4i+3)
	Rand.Initialize(4711);
	Flyers.SetNum(NumButterflies + NumFairies);
	FVector Around = Bounds.GetCenter();
	for (TActorIterator<APlayerStart> It(&InWorld); It; ++It)
	{
		Around = It->GetActorLocation();
		break;
	}
	TArray<FTransform> Zero;
	Zero.Init(FTransform(FQuat::Identity, Around, FVector(0.01f)), Flyers.Num());
	Bodies->AddInstances(Zero, false, true, false);
	TArray<FTransform> ZeroW;
	ZeroW.Init(FTransform(FQuat::Identity, Around, FVector(0.01f)), Flyers.Num() * WingsPerFlyer);
	Wings->AddInstances(ZeroW, false, true, false);
	static const FLinearColor FairyColors[] = {
		FLinearColor(1.f, 0.85f, 0.35f), FLinearColor(1.f, 0.45f, 0.85f), FLinearColor(0.45f, 0.95f, 1.f),
		FLinearColor(0.75f, 0.55f, 1.f), FLinearColor(0.6f, 1.f, 0.55f) };
	for (int32 i = 0; i < Flyers.Num(); ++i)
	{
		FFlyer& F = Flyers[i];
		F.bFairy = i >= NumButterflies;
		F.Phase = Rand.FRandRange(0.f, 6.28f);
		F.Size = F.bFairy ? Rand.FRandRange(0.9f, 1.2f) : Rand.FRandRange(1.3f, 2.1f);
		F.Color = F.bFairy ? FairyColors[Rand.RandHelper(UE_ARRAY_COUNT(FairyColors))] : PickColor(Rand);
		// Körper: Feen sind leuchtende Lichtkugeln, Schmetterlinge dunkel mit etwas Farbe
		SetColor(Bodies, i, F.bFairy ? F.Color : FLinearColor(0.05f, 0.03f, 0.02f), F.bFairy ? 30.f : 0.f);
		for (int32 w = 0; w < WingsPerFlyer; ++w)
		{
			const bool bHind = w >= 2;
			FLinearColor WC = F.bFairy ? FLinearColor::LerpUsingHSV(FLinearColor::White, F.Color, 0.35f)
			                           : (bHind ? F.Color * 0.75f : F.Color);
			SetColor(Wings, i * WingsPerFlyer + w, WC, F.bFairy ? 2.5f : 0.45f);
		}
		Respawn(F, Around, true);
	}
	Bodies->MarkRenderStateDirty();
	Wings->MarkRenderStateDirty();

	bActive = true;
	UE_LOG(LogPortalis, Display, TEXT("[Natur] %d Blumenwiesen, %d Blüten-/%d Stiel-Teile, %d Riesenblumen-Teile, %d Schmetterlinge, %d Feen (%.0f ms)"),
		MeadowCenters.Num(), SmallPetals->GetInstanceCount(), SmallStems->GetInstanceCount(),
		BigPetals->GetInstanceCount() + BigStems->GetInstanceCount(), NumButterflies, NumFairies,
		(FPlatformTime::Seconds() - T0) * 1000.0);
}

bool UPortalisNatureSubsystem::GroundAt(float X, float Y, FVector& Out, bool bLandscapeOnly) const
{
	const UWorld* W = GetWorld();
	FHitResult Hit;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(PortalisNature), false);
	if (Holder)
	{
		Q.AddIgnoredActor(Holder);
	}
	if (!W->LineTraceSingleByChannel(Hit, FVector(X, Y, Bounds.Max.Z + 20000.f), FVector(X, Y, Bounds.Min.Z - 5000.f), ECC_WorldStatic, Q))
	{
		return false;
	}
	if (bLandscapeOnly)
	{
		const AActor* A = Hit.GetActor();
		if (!A || !LandscapeClass() || !A->IsA(LandscapeClass()) || Hit.ImpactNormal.Z < 0.8f)
		{
			return false;
		}
	}
	Out = Hit.ImpactPoint;
	return true;
}

FLinearColor UPortalisNatureSubsystem::PickColor(FRandomStream& Rng) const
{
	// Kitschig bunt: kräftiges Rosa, Pink, Lila, Himmelblau, Sonnengelb, Orange, Rot, Türkis, Weiß
	static const FLinearColor Palette[] = {
		FLinearColor(1.f, 0.18f, 0.55f), FLinearColor(0.95f, 0.08f, 0.85f), FLinearColor(0.55f, 0.18f, 1.f),
		FLinearColor(0.18f, 0.55f, 1.f), FLinearColor(1.f, 0.82f, 0.05f), FLinearColor(1.f, 0.42f, 0.06f),
		FLinearColor(1.f, 0.07f, 0.12f), FLinearColor(0.08f, 0.9f, 0.78f), FLinearColor(1.f, 1.f, 1.f),
		FLinearColor(1.f, 0.55f, 0.75f) };
	return Palette[Rng.RandHelper(UE_ARRAY_COUNT(Palette))];
}

void UPortalisNatureSubsystem::SetColor(UInstancedStaticMeshComponent* C, int32 Index, const FLinearColor& Color, float Glow)
{
	const float V[4] = {Color.R, Color.G, Color.B, Glow};
	C->SetCustomData(Index, TArrayView<const float>(V, 4), false);
}

void UPortalisNatureSubsystem::AddFlower(const FVector& G, float Pc, float S, const FLinearColor& Color, bool bBig, FRandomStream& Rng)
{
	FBatch& PB = bBig ? BigPetalBatch : SmallPetalBatch;
	FBatch& SB = bBig ? BigStemBatch : SmallStemBatch;
	// Kopf leicht geneigt
	const FRotator Tilt(Rng.FRandRange(-12.f, 12.f), Rng.FRandRange(0.f, 360.f), Rng.FRandRange(-12.f, 12.f));
	const FVector Top = G + Tilt.RotateVector(FVector(0, 0, S));
	const float D = FMath::Max(1.2f, Pc * 0.12f);
	SB.Add(FTransform(Tilt, (G + Top) * 0.5f, FVector(D / 100.f, D / 100.f, S / 100.f)), StemGreen, 0.f);
	// Blätter am Stiel
	const int32 Leaves = bBig ? 3 : 1;
	for (int32 l = 0; l < Leaves; ++l)
	{
		const float Yaw = Rng.FRandRange(0.f, 360.f);
		const FVector Dir = FRotator(0, Yaw, 0).Vector();
		const FVector At = FMath::Lerp(G, Top, Rng.FRandRange(0.15f, 0.55f)) + Dir * Pc * 0.45f;
		SB.Add(FTransform(FRotator(28.f, Yaw, 0), At, FVector(Pc * 1.0f, Pc * 0.35f, Pc * 0.06f) / 100.f), LeafGreen, 0.f);
	}
	// Mitte und Blütenblätter
	const bool bWhiteHeart = Color.B > 0.9f && Color.R < 0.5f;
	PB.Add(FTransform(Tilt, Top + FVector(0, 0, Pc * 0.08f), FVector(Pc * 0.55f, Pc * 0.55f, Pc * 0.3f) / 100.f),
		bWhiteHeart ? FLinearColor(1.f, 1.f, 0.9f) : FLinearColor(1.f, 0.72f, 0.05f), 0.6f);
	const int32 N = bBig ? 7 : 5;
	const float Shade = Rng.FRandRange(0.85f, 1.f);
	for (int32 k = 0; k < N; ++k)
	{
		const float Yaw = 360.f * k / N + Rng.FRandRange(-8.f, 8.f);
		const FQuat Q = Tilt.Quaternion() * FRotator(18.f, Yaw, 0).Quaternion();
		const FVector At = Top + Q.RotateVector(FVector(Pc * 0.5f, 0, 0));
		PB.Add(FTransform(Q, At, FVector(Pc, Pc * 0.55f, Pc * 0.12f) / 100.f), Color * Shade, bBig ? 0.5f : 0.35f);
	}
}

void UPortalisNatureSubsystem::Flush(UInstancedStaticMeshComponent* C, FBatch& B)
{
	if (B.Transforms.Num() == 0)
	{
		return;
	}
	C->AddInstances(B.Transforms, false, true, false);
	C->SetCustomData(0, B.Transforms.Num() - 1, B.Custom, true);
	B = FBatch();
}

void UPortalisNatureSubsystem::BuildMeadows(UWorld& World)
{
	FRandomStream Rng(1207);
	MeadowCenters.Reset();
	const FBox Inner = Bounds.ExpandBy(FVector(-Bounds.GetExtent().X * 0.06f, -Bounds.GetExtent().Y * 0.06f, 0));

	auto Meadow = [&](const FVector2D& C, float Radius, int32 Count)
	{
		FVector G;
		if (!GroundAt(C.X, C.Y, G, true))
		{
			return;
		}
		MeadowCenters.Add(G);
		const FLinearColor A = PickColor(Rng);
		const FLinearColor B = PickColor(Rng);
		for (int32 k = 0; k < Count; ++k)
		{
			const float Ang = Rng.FRandRange(0.f, 2.f * PI);
			const float Dist = Radius * FMath::Sqrt(Rng.FRand());
			FVector P;
			if (GroundAt(C.X + FMath::Cos(Ang) * Dist, C.Y + FMath::Sin(Ang) * Dist, P, true))
			{
				const float Pc = Rng.FRandRange(12.f, 20.f);
				AddFlower(P, Pc, Rng.FRandRange(30.f, 70.f), Rng.FRand() < 0.7f ? A : B, false, Rng);
			}
		}
	};

	// Vorzeigewiesen rund um den Startpunkt (Thomas soll den Kitsch sofort sehen)
	for (TActorIterator<APlayerStart> It(&World); It; ++It)
	{
		const FVector S = It->GetActorLocation();
		for (int32 i = 0; i < 12; ++i)
		{
			const float Ang = 2.f * PI * i / 12.f + 0.2f;
			const float R = Rng.FRandRange(900.f, 2600.f);
			Meadow(FVector2D(S.X + FMath::Cos(Ang) * R, S.Y + FMath::Sin(Ang) * R), Rng.FRandRange(250.f, 450.f), 26);
		}
		for (int32 i = 0; i < 8; ++i)
		{
			const float Ang = 2.f * PI * i / 8.f;
			FVector G;
			if (GroundAt(S.X + FMath::Cos(Ang) * 2200.f, S.Y + FMath::Sin(Ang) * 2200.f, G, true))
			{
				AddFlower(G, Rng.FRandRange(40.f, 70.f), Rng.FRandRange(120.f, 200.f), PickColor(Rng), true, Rng);
			}
		}
		break;
	}
	// Wiesen über die ganze Welt
	for (int32 i = 0; i < 520; ++i)
	{
		Meadow(FVector2D(Rng.FRandRange(Inner.Min.X, Inner.Max.X), Rng.FRandRange(Inner.Min.Y, Inner.Max.Y)),
			Rng.FRandRange(200.f, 750.f), Rng.RandRange(8, 22));
	}
	// Riesenblumen: einzeln verstreut und am Rand mancher Wiesen
	for (int32 i = 0; i < 160; ++i)
	{
		FVector G;
		FVector2D C(Rng.FRandRange(Inner.Min.X, Inner.Max.X), Rng.FRandRange(Inner.Min.Y, Inner.Max.Y));
		if (MeadowCenters.Num() > 0 && Rng.FRand() < 0.5f)
		{
			const FVector& M = MeadowCenters[Rng.RandHelper(MeadowCenters.Num())];
			C = FVector2D(M.X, M.Y) + FVector2D(Rng.FRandRange(-600.f, 600.f), Rng.FRandRange(-600.f, 600.f));
		}
		if (GroundAt(C.X, C.Y, G, true))
		{
			AddFlower(G, Rng.FRandRange(40.f, 90.f), Rng.FRandRange(120.f, 260.f), PickColor(Rng), true, Rng);
		}
	}
	Flush(SmallPetals, SmallPetalBatch);
	Flush(SmallStems, SmallStemBatch);
	Flush(BigPetals, BigPetalBatch);
	Flush(BigStems, BigStemBatch);
}

void UPortalisNatureSubsystem::Respawn(FFlyer& F, const FVector& Around, bool bFirst)
{
	// Schmetterlinge bevorzugt an einer Blumenwiese in der Nähe, aber nicht direkt vor der Kamera
	FVector2D C(Around.X, Around.Y);
	bool bFound = false;
	if (!F.bFairy && MeadowCenters.Num() > 0)
	{
		const float MinD = bFirst ? 0.f : 1500.f;
		TArray<int32, TInlineAllocator<64>> Near;
		for (int32 i = 0; i < MeadowCenters.Num() && Near.Num() < 64; ++i)
		{
			const float D = FVector::Dist2D(MeadowCenters[i], Around);
			if (D > MinD && D < 3500.f)
			{
				Near.Add(i);
			}
		}
		if (Near.Num() > 0)
		{
			const FVector& M = MeadowCenters[Near[Rand.RandHelper(Near.Num())]];
			C = FVector2D(M.X + Rand.FRandRange(-300.f, 300.f), M.Y + Rand.FRandRange(-300.f, 300.f));
			bFound = true;
		}
	}
	if (!bFound)
	{
		const float Ang = Rand.FRandRange(0.f, 2.f * PI);
		const float R = bFirst ? Rand.FRandRange(300.f, 3000.f) : Rand.FRandRange(1500.f, 3200.f);
		C = FVector2D(Around.X + FMath::Cos(Ang) * R, Around.Y + FMath::Sin(Ang) * R);
	}
	FVector G;
	if (!GroundAt(C.X, C.Y, G, false))
	{
		G = FVector(C.X, C.Y, Around.Z);
	}
	F.GroundZ = G.Z;
	F.Pos = G + FVector(0, 0, F.bFairy ? Rand.FRandRange(150.f, 380.f) : Rand.FRandRange(40.f, 180.f));
	F.Target = F.Pos;
	F.Vel = FVector::ZeroVector;
	F.Rest = 0.f;
}

void UPortalisNatureSubsystem::Tick(float DeltaSeconds)
{
	UWorld* W = GetWorld();
	if (!W || !Holder)
	{
		return;
	}
	const float Dt = FMath::Min(DeltaSeconds, 0.1f);
	Time += Dt;
	FVector Cam = Bounds.GetCenter();
	if (APlayerController* PC = W->GetFirstPlayerController())
	{
		if (PC->PlayerCameraManager)
		{
			Cam = PC->PlayerCameraManager->GetCameraLocation();
		}
	}

	TArray<FTransform> BodyT;
	TArray<FTransform> WingT;
	BodyT.Reserve(Flyers.Num());
	WingT.Reserve(Flyers.Num() * WingsPerFlyer);
	int32 Respawns = 0;
	for (FFlyer& F : Flyers)
	{
		const float Far = F.bFairy ? FairyFar : ButterflyFar;
		if (FVector::Dist2D(F.Pos, Cam) > Far && Respawns < 6)
		{
			Respawn(F, Cam, false);
			++Respawns;
		}

		// Neues Ziel, wenn erreicht
		if (F.Rest > 0.f)
		{
			F.Rest -= Dt;
			F.Vel = FVector::ZeroVector;
			if (F.Rest <= 0.f)
			{
				F.Rest = 0.f;
				F.Target = F.Pos;   // nächstes Bild: neues Ziel
			}
		}
		else
		{
			const FVector ToT = F.Target - F.Pos;
			if (F.Rest < 0.f && ToT.SizeSquared() < FMath::Square(45.f))
			{
				F.Rest = Rand.FRandRange(1.5f, 4.f);
			}
			else if (ToT.SizeSquared() < FMath::Square(F.bFairy ? 60.f : 35.f))
			{
				const float Wander = F.bFairy ? 900.f : 450.f;
				FVector G;
				const float X = F.Pos.X + Rand.FRandRange(-Wander, Wander), Y = F.Pos.Y + Rand.FRandRange(-Wander, Wander);
				if (GroundAt(X, Y, G, false))
				{
					F.GroundZ = G.Z;
				}
				else
				{
					G = FVector(X, Y, F.GroundZ);
				}
				if (!F.bFairy && Rand.FRand() < 0.3f)
				{
					F.Target = G + FVector(0, 0, 40.f);   // landet kurz auf einer Blüte
					F.Rest = -1.f;                        // Markierung: beim Ankommen ausruhen
				}
				else
				{
					F.Target = G + FVector(0, 0, F.bFairy ? Rand.FRandRange(140.f, 420.f) : Rand.FRandRange(50.f, 220.f));
				}
			}
			const float Speed = F.bFairy ? 230.f : 160.f;
			FVector Desired = ToT.GetSafeNormal() * Speed;
			if (F.bFairy)
			{
				// weiche Spirale und Auf und Ab
				Desired += FVector(FMath::Cos(Time * 2.1f + F.Phase), FMath::Sin(Time * 2.1f + F.Phase), 0) * 90.f;
				Desired.Z += FMath::Sin(Time * 1.7f + F.Phase) * 70.f;
			}
			else
			{
				// Zickzack wie ein echter Schmetterling
				const FVector Side = FVector::CrossProduct(Desired.GetSafeNormal(), FVector::UpVector);
				Desired += Side * FMath::Sin(Time * 3.3f + F.Phase) * 110.f;
				Desired.Z += FMath::Sin(Time * 5.7f + F.Phase * 2.f) * 70.f;
			}
			F.Vel = FMath::Lerp(F.Vel, Desired, FMath::Min(1.f, Dt * 3.f));
			F.Pos += F.Vel * Dt;
			F.Pos.Z = FMath::Max(F.Pos.Z, F.GroundZ + 20.f);
		}

		// Aussehen
		if (F.Vel.SizeSquared2D() > 100.f)
		{
			F.Yaw = F.Vel.Rotation().Yaw;
		}
		const FTransform Body(FRotator(0.f, F.Yaw, 0.f), F.Pos);
		float Flap;
		if (F.bFairy)
		{
			Flap = 15.f + 30.f * FMath::Sin(Time * 2.f * PI * 12.f + F.Phase);
			BodyT.Add(FTransform(FQuat::Identity, F.Pos, FVector(0.07f * F.Size * (1.f + 0.12f * FMath::Sin(Time * 6.f + F.Phase)))));
		}
		else
		{
			Flap = F.Rest > 0.f ? 10.f + 35.f * (0.5f + 0.5f * FMath::Sin(Time * 2.f + F.Phase))
			                    : 5.f + 60.f * (0.5f + 0.5f * FMath::Sin(Time * 2.f * PI * 7.f + F.Phase));
			BodyT.Add(FTransform(Body.GetRotation(), F.Pos, FVector(0.045f, 0.011f, 0.011f) * F.Size));
		}
		for (int32 w = 0; w < WingsPerFlyer; ++w)
		{
			const float S = (w % 2 == 0) ? 1.f : -1.f;
			const bool bHind = w >= 2;
			// Größe der Flügel in cm: Länge (vorn–hinten) und Spannweite einer Seite
			float Len, Span, Fwd, Rise;
			if (F.bFairy)
			{
				Len = bHind ? 3.5f : 4.5f; Span = bHind ? 7.f : 10.f; Fwd = bHind ? -1.5f : 1.f; Rise = bHind ? 10.f : 30.f;
			}
			else
			{
				Len = bHind ? 3.f : 4.f; Span = bHind ? 3.6f : 5.f; Fwd = bHind ? -1.6f : 0.9f; Rise = 0.f;
			}
			Len *= F.Size; Span *= F.Size; Fwd *= F.Size;
			const FQuat Q = FQuat(FVector::ForwardVector, FMath::DegreesToRadians(S * (Flap + Rise)))
				* FQuat(FVector::UpVector, FMath::DegreesToRadians(S * (bHind ? -25.f : 15.f)));
			const FVector Local = FVector(Fwd, 0, 0) + Q.RotateVector(FVector(0, S * Span * 0.5f, 0));
			const FTransform WingLocal(Q, Local, FVector(Len, Span, 0.25f * F.Size) / 100.f);
			WingT.Add(WingLocal * Body);
		}
	}
	Bodies->BatchUpdateInstancesTransforms(0, BodyT, true, true, true);
	Wings->BatchUpdateInstancesTransforms(0, WingT, true, true, true);
}
