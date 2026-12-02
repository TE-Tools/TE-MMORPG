// Die Hohe Mark (Akt I, Stufe 10–14) – Gelände, Fluss Varn, Wald. PC 2, 02.12.2026 (Thomas: „weiter“ → erstes gemeinsames Gebiet).
// Bauplan: content-data/zones/hohe-mark.json, docs/design/STORY.md „Kapitel 1: Die Hohe Mark“.
// Mitte (0, 0) = Brückenmarkt an der einzigen Brücke über den Varn. x = Unreal-X, y = Unreal-Y in Metern, 2 × 2 km.
#include "PortalisWorldBuilder.h"
#include "PortalisLog.h"

#include "Editor.h"
#include "EngineUtils.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Landscape.h"
#include "LandscapeInfo.h"
#include "LandscapeLayerInfoObject.h"
#include "LandscapeProxy.h"
#include "Materials/MaterialInterface.h"

namespace Hoch
{
	constexpr int32 QuadsPerSection = 127;
	constexpr int32 SectionsPerComponent = 2;
	constexpr float ZScale = 200.f;
	constexpr float WaterLevel = 4.f;

	const FVector2D Market(0.f, 0.f);
	const FVector2D MarketSquare(-75.f, 35.f);
	const FVector2D Ruin(-480.f, 600.f);        // Falkenwehr-Ruine
	const FVector2D NorthTower(120.f, 760.f);
	const FVector2D SouthTower(200.f, -760.f);
	const FVector2D Customs(600.f, -640.f);     // Zollfeste
	const FVector2D WillowBank(-62.f, -250.f);  // Weidenufer

	const TArray<TArray<FVector2D>> Roads = {
		{{-1010, -40}, {-600, -20}, {-300, 0}, {-30, 0}},          // Handelsstraße West (→ Falkenrast)
		{{30, 0}, {300, -10}, {600, 30}, {1010, 40}},               // Handelsstraße Ost
		{{-300, 0}, {-400, 300}, {-470, 560}},                      // → Falkenwehr-Ruine
		{{60, 140}, {95, 450}, {118, 720}},                         // → Nordwachturm
		{{60, -120}, {150, -450}, {196, -720}},                     // → Südwachturm
		{{300, -10}, {450, -300}, {585, -600}},                     // → Zollfeste
		{{-60, -30}, {-66, -230}},                                  // → Weidenufer
	};

	float Smooth(float A, float B, float X)
	{
		const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	float Fbm(float X, float Y, int32 Octaves, float Seed)
	{
		float Sum = 0.f, Amp = 0.5f, Freq = 1.f, Norm = 0.f;
		for (int32 i = 0; i < Octaves; ++i)
		{
			Sum += Amp * FMath::PerlinNoise2D(FVector2D(X * Freq + Seed * 13.1f, Y * Freq - Seed * 7.7f));
			Norm += Amp;
			Amp *= 0.5f;
			Freq *= 2.03f;
		}
		return Sum / Norm;
	}

	float DistToLine(const FVector2D& P, const TArray<FVector2D>& Line)
	{
		float Best = TNumericLimits<float>::Max();
		for (int32 i = 0; i + 1 < Line.Num(); ++i)
		{
			const FVector2D A = Line[i], B = Line[i + 1];
			const FVector2D AB = B - A;
			const float T = FMath::Clamp(FVector2D::DotProduct(P - A, AB) / AB.SizeSquared(), 0.f, 1.f);
			Best = FMath::Min(Best, FVector2D::Distance(P, A + AB * T));
		}
		return Best;
	}

	float RoadDist(const FVector2D& P)
	{
		float Best = TNumericLimits<float>::Max();
		for (const TArray<FVector2D>& R : Roads)
		{
			Best = FMath::Min(Best, DistToLine(P, R));
		}
		return Best;
	}

	float RiverX(float Y) { return 28.f * FMath::Sin(Y / 280.f) + 12.f * FMath::Sin(Y / 95.f + 1.f); }
	float RiverHalfWidth(float Y, float Seed) { return 16.f + 4.f * Fbm(Y / 150.f, 3.f, 2, Seed + 21); }   // 24–40 m breit
	float RiverDist(const FVector2D& P) { return FMath::Abs(P.X - RiverX(P.Y)); }
}

float UPortalisWorldBuilder::HoheMarkRiverX(float Y) { return Hoch::RiverX(Y); }
float UPortalisWorldBuilder::HoheMarkRoadDistance(float X, float Y) { return Hoch::RoadDist(FVector2D(X, Y)); }

float UPortalisWorldBuilder::HoheMarkHeight(float X, float Y, int32 SeedInt)
{
	using namespace Hoch;
	const float Seed = (float)SeedInt;
	const FVector2D P(X, Y);
	// 1) Hügelland 10–70 m mit Kuppen und Senken
	float Z = 14.f + 32.f * (Fbm(X / 260.f, Y / 260.f, 4, Seed) + 0.45f) + 6.f * Fbm(X / 70.f, Y / 70.f, 3, Seed + 1);
	Z = FMath::Max(Z, 8.f);
	// 2) Randberge ringsum, Lücken für den Fluss (Nord/Süd) und die Handelsstraße (West/Ost)
	const float Edge = FMath::Max(FMath::Abs(X), FMath::Abs(Y));
	float Rim = 110.f * FMath::Pow(Smooth(800.f, 1010.f, Edge), 1.3f) * (0.75f + 0.5f * Fbm(X / 120.f, Y / 120.f, 2, Seed + 3));
	Rim *= Smooth(60.f, 140.f, RiverDist(P));
	Rim *= Smooth(18.f, 60.f, RoadDist(P)) * 0.85f + 0.15f * (FMath::Abs(X) < 800.f ? 1.f : 0.f);
	Z += Rim;
	// 3) Kuppen der Questorte
	Z += 32.f * (1.f - Smooth(40.f, 150.f, FVector2D::Distance(P, Ruin)));
	Z += 26.f * (1.f - Smooth(25.f, 110.f, FVector2D::Distance(P, NorthTower)));
	Z += 26.f * (1.f - Smooth(25.f, 110.f, FVector2D::Distance(P, SouthTower)));
	Z += 22.f * (1.f - Smooth(30.f, 120.f, FVector2D::Distance(P, Customs)));
	// 4) Brückenmarkt: flach auf 9 m (Ø 300 m), Marktplatz eben
	Z = FMath::Lerp(Z, 9.f + 0.6f * Fbm(X / 40.f, Y / 40.f, 2, Seed + 4), 1.f - Smooth(140.f, 220.f, P.Size()));
	// 5) Flusstal des Varn: Aue 3–5 m über dem Wasser, Bett 2–3 m tief; am Weidenufer flaches Ufer
	{
		const float D = RiverDist(P);
		const float HalfW = RiverHalfWidth(Y, Seed);
		const float Aue = WaterLevel + 3.5f + 1.5f * Fbm(X / 50.f, Y / 50.f, 2, Seed + 5);
		const float Town = 1.f - Smooth(140.f, 220.f, P.Size());
		Z = FMath::Lerp(FMath::Lerp(Aue, 9.f, Town), Z, Smooth(HalfW + 8.f, HalfW + 90.f, D));
		if (D < HalfW)
		{
			Z = FMath::Min(Z, WaterLevel - 0.8f - 2.2f * (1.f - FMath::Square(D / HalfW)));
		}
		else if (D < HalfW + 8.f)
		{
			Z = FMath::Min(Z, FMath::Lerp(WaterLevel + 0.4f, Z, Smooth(HalfW, HalfW + 8.f, D)));
		}
	}
	return Z;
}

FString UPortalisWorldBuilder::BuildHoheMarkTerrain(const FPortalisTerrainSettings& S)
{
	using namespace Hoch;
	TArray<FString> Log;
	auto Note = [&Log](const FString& Line) { UE_LOG(LogPortalis, Display, TEXT("[HoheMark] %s"), *Line); Log.Add(Line); };
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!World)
	{
		return TEXT("FEHLER: keine Editor-Welt");
	}
	for (TActorIterator<ALandscapeProxy> It(World); It; ++It)
	{
		World->EditorDestroyActor(*It, true);
	}
	const int32 Size = S.ComponentsPerSide * QuadsPerSection * SectionsPerComponent + 1;
	const float HalfM = (Size - 1) * 0.5f;
	TArray<float> HeightM;
	TArray<uint16> Heights;
	HeightM.SetNumUninitialized(Size * Size);
	Heights.SetNumUninitialized(Size * Size);
	float MinZ = 1e9f, MaxZ = -1e9f;
	for (int32 y = 0; y < Size; ++y)
	{
		for (int32 x = 0; x < Size; ++x)
		{
			const float Z = HoheMarkHeight(x - HalfM, y - HalfM, S.Seed);
			HeightM[y * Size + x] = Z;
			Heights[y * Size + x] = (uint16)FMath::Clamp(FMath::RoundToInt(32768.f + Z * 100.f * 128.f / ZScale), 0, 65535);
			MinZ = FMath::Min(MinZ, Z);
			MaxZ = FMath::Max(MaxZ, Z);
		}
	}
	Note(FString::Printf(TEXT("Höhen berechnet: %d x %d m, %.0f bis %.0f m"), Size, Size, MinZ, MaxZ));

	// Bodenschichten (Set „erde“ wie Falkenrast): Wiese, Erde (Ufer, Marktplatzränder), Weg, Fels
	auto LoadLayer = [](const FString& Path) { return LoadObject<ULandscapeLayerInfoObject>(nullptr, *Path); };
	ULandscapeLayerInfoObject* LGrass = LoadLayer(S.GrassLayer);
	ULandscapeLayerInfoObject* LDirt = LoadLayer(S.DirtLayer);
	ULandscapeLayerInfoObject* LPath = LoadLayer(S.PathLayer);
	ULandscapeLayerInfoObject* LRock = LoadLayer(S.RockLayer);
	TArray<FLandscapeImportLayerInfo> Layers;
	if (LGrass && LDirt && LPath && LRock)
	{
		FLandscapeImportLayerInfo G(LGrass->GetLayerName()), Di(LDirt->GetLayerName()), Pa(LPath->GetLayerName()), R(LRock->GetLayerName());
		G.LayerInfo = LGrass; Di.LayerInfo = LDirt; Pa.LayerInfo = LPath; R.LayerInfo = LRock;
		for (FLandscapeImportLayerInfo* L : {&G, &Di, &Pa, &R})
		{
			L->LayerData.SetNumZeroed(Size * Size);
		}
		for (int32 y = 0; y < Size; ++y)
		{
			for (int32 x = 0; x < Size; ++x)
			{
				const int32 Idx = y * Size + x;
				const float Hx = HeightM[y * Size + FMath::Min(x + 1, Size - 1)] - HeightM[y * Size + FMath::Max(x - 1, 0)];
				const float Hy = HeightM[FMath::Min(y + 1, Size - 1) * Size + x] - HeightM[FMath::Max(y - 1, 0) * Size + x];
				const float SlopeDeg = FMath::RadiansToDegrees(FMath::Atan(FMath::Sqrt(Hx * Hx + Hy * Hy) * 0.5f));
				const FVector2D P(x - HalfM, y - HalfM);
				const float Rock = Smooth(32.f, 44.f, SlopeDeg);
				const float HalfW = RiverHalfWidth(P.Y, S.Seed);
				float Dirt = 1.f - Smooth(HalfW + 2.f, HalfW + 10.f, RiverDist(P));
				Dirt = FMath::Max(Dirt, 0.7f * (1.f - Smooth(30.f, 45.f, FVector2D::Distance(P, Ruin))));
				Dirt = FMath::Clamp(Dirt + 0.25f * Fbm(P.X / 25.f, P.Y / 25.f, 2, S.Seed + 40) - 0.1f, 0.f, 1.f) * (1.f - Rock);
				float Path = 1.f - Smooth(2.4f, 4.4f, RoadDist(P));
				Path = FMath::Max(Path, 1.f - Smooth(24.f, 30.f, FVector2D::Distance(P, MarketSquare)));   // Marktplatz
				Path = FMath::Max(Path, (1.f - Smooth(3.5f, 5.f, FMath::Abs(P.Y))) * (1.f - Smooth(140.f, 160.f, FMath::Abs(P.X))));   // Marktstraße
				Path *= (1.f - Rock);
				Dirt *= (1.f - Path);
				const float Grass = FMath::Max(0.f, 1.f - Rock - Dirt - Path);
				const float Sum = Rock + Dirt + Path + Grass;
				const auto Byte = [Sum](float V) { return (uint8)FMath::Clamp(FMath::RoundToInt(255.f * V / Sum), 0, 255); };
				R.LayerData[Idx] = Byte(Rock);
				Di.LayerData[Idx] = Byte(Dirt);
				Pa.LayerData[Idx] = Byte(Path);
				G.LayerData[Idx] = (uint8)FMath::Clamp(255 - R.LayerData[Idx] - Di.LayerData[Idx] - Pa.LayerData[Idx], 0, 255);
			}
		}
		Layers = {G, Di, Pa, R};
		Note(TEXT("Bodenschichten: Wiese, Erde, Weg, Fels"));
	}
	else
	{
		Note(TEXT("WARNUNG: Bodenschichten nicht gefunden"));
	}

	TMap<FGuid, TArray<uint16>> HeightData;
	HeightData.Add(FGuid(), MoveTemp(Heights));
	TMap<FGuid, TArray<FLandscapeImportLayerInfo>> LayerData;
	LayerData.Add(FGuid(), Layers);
	ALandscape* Landscape = World->SpawnActor<ALandscape>(FVector(-HalfM * 100.f, -HalfM * 100.f, 0.0), FRotator::ZeroRotator);
	Landscape->LandscapeMaterial = LoadObject<UMaterialInterface>(nullptr, *S.MaterialPath);
	Landscape->SetActorRelativeScale3D(FVector(100.f, 100.f, ZScale));
	Landscape->Import(FGuid::NewGuid(), 0, 0, Size - 1, Size - 1, SectionsPerComponent, QuadsPerSection, HeightData, TEXT(""),
		LayerData, ELandscapeImportAlphamapType::Additive, TArrayView<const FLandscapeLayer>());
	Landscape->SetActorLabel(TEXT("Gelaende_HoheMark"));
	if (ULandscapeInfo* Info = Landscape->GetLandscapeInfo())
	{
		Info->UpdateLayerInfoMap(Landscape);
		for (const FLandscapeImportLayerInfo& L : Layers)
		{
			Landscape->AddTargetLayer(L.LayerName, FLandscapeTargetLayerSettings(L.LayerInfo));
			const int32 Index = Info->GetLayerInfoIndex(L.LayerName);
			if (Index != INDEX_NONE)
			{
				Info->Layers[Index].LayerInfoObj = L.LayerInfo;
			}
		}
	}
	Note(FString::Printf(TEXT("Gelände angelegt, Material %s"), *S.MaterialPath));
	Note(FString::Printf(TEXT("Brückenmarkt %.1f m, Ruine %.1f m, Nordturm %.1f m, Südturm %.1f m, Zollfeste %.1f m, Weidenufer %.1f m"),
		HoheMarkHeight(-40, 10, S.Seed), HoheMarkHeight(Ruin.X, Ruin.Y, S.Seed), HoheMarkHeight(NorthTower.X, NorthTower.Y, S.Seed),
		HoheMarkHeight(SouthTower.X, SouthTower.Y, S.Seed), HoheMarkHeight(Customs.X, Customs.Y, S.Seed), HoheMarkHeight(WillowBank.X, WillowBank.Y, S.Seed)));
	return FString::Join(Log, TEXT("\n"));
}

FString UPortalisWorldBuilder::BuildHoheMarkWater(const FString& WaterMaterialPath)
{
	using namespace Hoch;
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	UMaterialInterface* Water = LoadObject<UMaterialInterface>(nullptr, *WaterMaterialPath);
	if (!World || !Plane || !Water)
	{
		return TEXT("FEHLER: Welt, Fläche oder Wasser-Material fehlt");
	}
	// Der Varn als Kette überlappender Flächen entlang der Flussmitte
	int32 N = 0;
	for (float Y = -1010.f; Y < 1010.f; Y += 80.f)
	{
		const FVector2D A(RiverX(Y), Y), B(RiverX(Y + 80.f), Y + 80.f);
		const FVector2D C = (A + B) * 0.5f;
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(B.Y - A.Y, B.X - A.X));
		const float W = 2.f * RiverHalfWidth(C.Y, 1410.f) + 14.f;
		AStaticMeshActor* Act = World->SpawnActor<AStaticMeshActor>(FVector(C.X * 100.f, C.Y * 100.f, WaterLevel * 100.f), FRotator(0.f, Yaw, 0.f));
		Act->SetActorLabel(FString::Printf(TEXT("Wasser_Varn_%d"), N++));
		UStaticMeshComponent* Comp = Act->GetStaticMeshComponent();
		Comp->SetStaticMesh(Plane);
		Comp->SetMaterial(0, Water);
		Comp->SetWorldScale3D(FVector(FVector2D::Distance(A, B) + 12.f, W, 1.f));
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	return FString::Printf(TEXT("Varn angelegt: %d Wasserflächen auf %.0f m"), N, WaterLevel);
}

FString UPortalisWorldBuilder::BuildHoheMarkForest(const TArray<FString>& TreeMeshes, int32 MaxTrees, int32 Seed)
{
	using namespace Hoch;
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!World)
	{
		return TEXT("FEHLER: keine Welt");
	}
	TArray<UStaticMesh*> Meshes;
	for (const FString& Path : TreeMeshes)
	{
		if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *Path)) { Meshes.Add(M); }
	}
	if (Meshes.Num() == 0)
	{
		return TEXT("FEHLER: keine Baummodelle gefunden");
	}
	AActor* Forest = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity);
	USceneComponent* Root = NewObject<USceneComponent>(Forest, TEXT("Wurzel"));
	Forest->SetRootComponent(Root);
	Forest->AddInstanceComponent(Root);
	Root->RegisterComponent();
	Forest->SetActorLabel(TEXT("Wald_HoheMark"));
	TArray<UHierarchicalInstancedStaticMeshComponent*> Comps;
	for (UStaticMesh* M : Meshes)
	{
		UHierarchicalInstancedStaticMeshComponent* H = NewObject<UHierarchicalInstancedStaticMeshComponent>(Forest, *FString::Printf(TEXT("Baeume_%s"), *M->GetName()));
		H->SetStaticMesh(M);
		H->SetMobility(EComponentMobility::Static);
		H->SetupAttachment(Root);
		H->InstanceEndCullDistance = 220000;
		H->InstanceStartCullDistance = 200000;
		H->SetCollisionProfileName(TEXT("BlockAll"));
		Forest->AddInstanceComponent(H);
		H->RegisterComponent();
		Comps.Add(H);
	}
	FRandomStream Rng(Seed + 77);
	TArray<TPair<int32, FTransform>> Candidates;
	for (float Py = -990.f; Py < 990.f; Py += 15.f)
	{
		for (float Px = -990.f; Px < 990.f; Px += 15.f)
		{
			const FVector2D P(Px + Rng.FRandRange(-6.f, 6.f), Py + Rng.FRandRange(-6.f, 6.f));
			if (P.Size() < 230.f || RoadDist(P) < 10.f || RiverDist(P) < RiverHalfWidth(P.Y, Seed) + 12.f
				|| FVector2D::Distance(P, Ruin) < 90.f || FVector2D::Distance(P, NorthTower) < 60.f || FVector2D::Distance(P, SouthTower) < 60.f
				|| FVector2D::Distance(P, Customs) < 70.f || FVector2D::Distance(P, WillowBank) < 40.f)
			{
				continue;
			}
			const float Z = HoheMarkHeight(P.X, P.Y, Seed);
			const float Zx = HoheMarkHeight(P.X + 3.f, P.Y, Seed), Zy = HoheMarkHeight(P.X, P.Y + 3.f, Seed);
			if (FMath::RadiansToDegrees(FMath::Atan(FVector2D(Zx - Z, Zy - Z).Size() / 3.f)) > 30.f)
			{
				continue;
			}
			// Wäldchen und offene Hügel im Wechsel (≈ 35 % Wald)
			const float Mask = Fbm(P.X / 170.f, P.Y / 170.f, 3, Seed + 50);
			if (Rng.FRand() > Smooth(0.02f, 0.25f, Mask))
			{
				continue;
			}
			const int32 Kind = Rng.RandRange(0, Comps.Num() - 1);
			const float Scale = Rng.FRandRange(1.4f, 2.4f);
			Candidates.Emplace(Kind, FTransform(FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f), FVector(P.X * 100.f, P.Y * 100.f, Z * 100.f - 50.f), FVector(Scale)));
		}
	}
	for (int32 i = Candidates.Num() - 1; i > 0; --i)
	{
		Candidates.Swap(i, Rng.RandRange(0, i));
	}
	const int32 Count = FMath::Min(MaxTrees, Candidates.Num());
	for (int32 i = 0; i < Count; ++i)
	{
		Comps[Candidates[i].Key]->AddInstance(Candidates[i].Value, true);
	}
	Forest->MarkPackageDirty();
	return FString::Printf(TEXT("Wald: %d Bäume von %d möglichen Plätzen"), Count, Candidates.Num());
}
