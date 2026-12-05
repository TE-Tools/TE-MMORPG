// Wasser-Startgebiet „Die Gezeitenbucht“ (Nerai, Stufe 1–8) – Gelände, Meer, Fluss, unsichtbare Grenze, Wald.
// PC 2, 05.12.2026 (Aufgabe P2-24). Bauplan: content-data/zones/gezeitenbucht.json.
// Mitte (0, 0) = Maelis auf dem Riff in der Bucht. x = Unreal-X (Osten), y = Unreal-Y (Norden), Meter.
// Kompakt: alles Begehbare liegt innerhalb von rund 600 m. Meeresspiegel = 0 m. Land im Norden, die Bucht öffnet sich nach Süden.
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

namespace Gezeiten
{
	constexpr int32 QuadsPerSection = 127;
	constexpr int32 SectionsPerComponent = 2;
	constexpr float ZScale = 200.f;          // Höhenbereich ±256 m – reicht für Klippen und Randberge
	constexpr float SeaLevel = 0.f;          // m
	constexpr float BorderRadius = 600.f;    // m – unsichtbare Grenze ringsum

	const FVector2D Plaza(0.f, -20.f);           // Hauptplatz von Maelis (Riffplateau)
	const FVector2D TidePools(-215.f, 75.f);     // Gezeitentümpel am Klippenfuß
	const FVector2D GrottoMouth(-380.f, 135.f);  // Eingang der Grotte in der Westklippe
	const FVector2D StoneCircle(-200.f, 330.f);  // Steinkreis der Gezeiten (Golems)
	const FVector2D DeltaCenter(350.f, 200.f);   // Flussdelta im Osten

	struct FIsland { FVector2D C; float R; float H; };
	const TArray<FIsland> Islands = {
		{{-150.f, -140.f}, 24.f, 9.f},   // Leuchtturmfelsen
		{{-280.f, -250.f}, 18.f, 6.f},
		{{190.f, -260.f}, 20.f, 7.f},
		{{330.f, -120.f}, 15.f, 5.f},
		{{-40.f, -330.f}, 16.f, 6.f},
	};

	// Wege (Mittellinien in m)
	const TArray<TArray<FVector2D>> Roads = {
		{{0, 62}, {10, 200}, {0, 350}},                                   // Nordweg ins Hügelland
		{{-30, 66}, {-130, 78}, {-200, 80}},                              // Westweg → Gezeitentümpel
		{{40, 70}, {180, 110}, {300, 170}, {340, 260}},                   // Ostweg → Flussdelta
		{{-20, 80}, {-120, 200}, {-200, 330}},                            // Nordwestweg → Steinkreis
	};

	// Seitenarme im Delta (vom Fluss zur Küste)
	const TArray<TArray<FVector2D>> Branches = {
		{{372, 260}, {300, 180}, {268, 110}, {262, 70}},
		{{372, 260}, {410, 200}, {440, 150}},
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

	/** Küstenlinie: y der Wasserkante bei x. Nördlich davon Land. */
	float CoastY(float X) { return 55.f + 0.0006f * X * X + 10.f * FMath::Sin(X / 57.f); }
	/** Flussmitte (x in m) bei y. */
	float RiverX(float Y) { return 340.f + 35.f * FMath::Sin(Y / 150.f); }
	/** Wasserhöhe des Flusses: im Delta Meereshöhe, oberhalb von y = 300 m steigt er langsam an. */
	float RiverLevel(float Y) { return FMath::Max(0.f, (Y - 300.f) * 0.025f); }
	float RiverHalfWidth(float Y) { return 9.f + 4.f * Smooth(300.f, 150.f, Y); }

	float Height(float X, float Y, float Seed)
	{
		const FVector2D P(X, Y);
		const float D = Y - CoastY(X);   // > 0 an Land, < 0 im Meer
		const float Fine = Fbm(X / 30.f, Y / 30.f, 3, Seed + 2);
		const float R = P.Size();

		// 1) Land: im Osten flacher Sandstrand, dahinter Hügel; im Westen Steilküste
		const float LandD = FMath::Max(D, 0.f);
		const float Hills = 4.f + 34.f * Smooth(40.f, 260.f, LandD) * (0.55f + 0.9f * (Fbm(X / 220.f, Y / 220.f, 4, Seed) + 0.5f)) + 3.f * Fine;
		const float Soft = FMath::Lerp(0.6f + 0.05f * LandD, Hills, Smooth(25.f, 90.f, LandD));
		const float CliffTop = 26.f + 8.f * Fbm(X / 90.f, Y / 90.f, 3, Seed + 3) + 0.4f * Hills;
		const float Cliff = FMath::Lerp(-0.5f, CliffTop, Smooth(1.f, 22.f, LandD));
		float Land = FMath::Lerp(Soft, Cliff, 1.f - Smooth(-260.f, -150.f, X));
		// Randberge an den Landrändern (nur an Land)
		const float Edge = FMath::Max(FMath::Abs(X), Y);
		Land += 70.f * Smooth(470.f, 630.f, Edge) * (0.7f + 0.6f * (Fbm(X / 120.f, Y / 120.f, 2, Seed + 4) + 0.5f)) * Smooth(0.f, 40.f, LandD);

		// 2) Meer: flache Lagune (zum Waten, höchstens gut 2 m tief – Schwimmen gibt es noch nicht), Riffring, draußen steil auf −10 m
		const float S = FMath::Max(-D, 0.f);
		float Sea = -0.4f - 0.9f * Smooth(0.f, 50.f, S) - 0.8f * Smooth(60.f, 250.f, S) + 0.3f * Fine;
		{
			const float Ring = 1.f - Smooth(0.f, 35.f, FMath::Abs(R - 505.f));
			const float ReefTop = 0.2f + 2.5f * Fbm(X / 40.f, Y / 40.f, 3, Seed + 6);
			Sea = FMath::Lerp(Sea, ReefTop, Ring);
			Sea = FMath::Lerp(Sea, -10.f, Smooth(555.f, 600.f, R));
		}
		float Z = FMath::Lerp(Sea, Land, Smooth(-12.f, 6.f, D));

		// 3) Felsinseln
		for (const FIsland& I : Islands)
		{
			const float Di = FVector2D::Distance(P, I.C);
			const float Bump = I.H * (1.f - Smooth(I.R * 0.35f, I.R, Di)) + 1.2f * Fine - 1.5f * Smooth(I.R * 0.7f, I.R * 1.2f, Di);
			Z = FMath::Max(Z, Bump);
		}

		// 4) Maelis: flaches Riff (−0,7 m) um die Stadt, Riffplateau des Hauptplatzes auf 1,8 m
		{
			const float SeaOnly = 1.f - Smooth(-20.f, -5.f, D);
			const float Town = (1.f - Smooth(80.f, 110.f, FVector2D::Distance(P, FVector2D(0.f, -15.f)))) * SeaOnly;
			Z = FMath::Lerp(Z, -0.7f + 0.1f * Fine, Town);
			Z = FMath::Lerp(Z, 1.8f, 1.f - Smooth(28.f, 36.f, FVector2D::Distance(P, Plaza)));
			// Strandviertel (Markt, Gasthaus, Lehrer) nördlich der Brücke
			const float Beach = (1.f - Smooth(55.f, 75.f, FMath::Abs(X))) * Smooth(-4.f, 4.f, D) * (1.f - Smooth(60.f, 80.f, D));
			Z = FMath::Lerp(Z, 1.8f + 0.015f * LandD, Beach);
		}

		// 5) Gezeitentümpel: Felsplatten auf 0,6 m mit kleinen Becken (−0,4 m)
		{
			const float W = 1.f - Smooth(30.f, 45.f, FVector2D::Distance(P, TidePools));
			const float Pools = Smooth(0.08f, 0.16f, Fbm(X / 9.f, Y / 9.f, 2, Seed + 8));
			Z = FMath::Lerp(Z, FMath::Lerp(0.6f, -0.4f, Pools), W);
		}

		// 6) Felsband am Klippenfuß von den Tümpeln zur Grotte (0,9 m)
		{
			const float Dl = FMath::Abs(D - 2.f);
			const float Along = Smooth(-395.f, -380.f, X) * (1.f - Smooth(-215.f, -195.f, X));
			Z = FMath::Lerp(Z, 0.9f + 0.15f * Fine, (1.f - Smooth(4.f, 7.f, Dl)) * Along);
		}

		// 7) Grotte: Spalt in der Westklippe, Boden am Eingang −0,8 m, innen ein Felsabsatz auf 0,4 m
		{
			const float Dx = FMath::Abs(X - GrottoMouth.X);
			const float Inside = Smooth(GrottoMouth.Y - 15.f, GrottoMouth.Y - 5.f, Y) * (1.f - Smooth(GrottoMouth.Y + 50.f, GrottoMouth.Y + 58.f, Y));
			if (Dx < 11.f && Inside > 0.f)
			{
				const float Floor = FMath::Lerp(-0.8f, 0.4f, Smooth(GrottoMouth.Y + 22.f, GrottoMouth.Y + 32.f, Y));
				Z = FMath::Lerp(Z, FMath::Min(Z, Floor), Inside * (1.f - Smooth(8.f, 11.f, Dx)));
			}
		}

		// 8) Fluss und Delta im Osten
		{
			const float Dr = FMath::Abs(X - RiverX(Y));
			const float HalfW = RiverHalfWidth(Y);
			const float Level = RiverLevel(Y);
			const float OnLand = Smooth(-15.f, 5.f, D);
			const float Valley = Level + 1.2f + 0.5f * Fine;
			Z = FMath::Lerp(Z, FMath::Lerp(Valley, Z, Smooth(HalfW + 5.f, HalfW + 60.f, Dr)), OnLand);
			// Marschland auf 0,3 m
			const float Wd = (1.f - Smooth(80.f, 130.f, FMath::Abs(X - DeltaCenter.X))) * (1.f - Smooth(270.f, 330.f, Y)) * Smooth(-10.f, 10.f, D);
			Z = FMath::Lerp(Z, 0.3f + 0.25f * Fine, Wd);
			// Rinnen: Hauptarm und zwei Seitenarme
			float Dc = Dr / HalfW;
			for (const TArray<FVector2D>& B : Branches)
			{
				Dc = FMath::Min(Dc, DistToLine(P, B) / 5.f);
			}
			if (Dc < 1.f && D > -20.f)
			{
				Z = FMath::Min(Z, Level - 0.6f - 0.8f * (1.f - Dc * Dc));
			}
		}

		// 9) Steinkreis der Gezeiten: ebene Kuppe
		Z = FMath::Lerp(Z, 28.f + 0.3f * Fine, 1.f - Smooth(25.f, 45.f, FVector2D::Distance(P, StoneCircle)));
		return Z;
	}
}

float UPortalisWorldBuilder::GezeitenbuchtHeight(float X, float Y, int32 SeedInt) { return Gezeiten::Height(X, Y, (float)SeedInt); }
float UPortalisWorldBuilder::GezeitenbuchtRoadDistance(float X, float Y) { return Gezeiten::RoadDist(FVector2D(X, Y)); }
float UPortalisWorldBuilder::GezeitenbuchtRiverX(float Y) { return Gezeiten::RiverX(Y); }
float UPortalisWorldBuilder::GezeitenbuchtCoastY(float X) { return Gezeiten::CoastY(X); }

FString UPortalisWorldBuilder::BuildGezeitenbuchtTerrain(const FPortalisTerrainSettings& S)
{
	using namespace Gezeiten;
	TArray<FString> Log;
	auto Note = [&Log](const FString& Line) { UE_LOG(LogPortalis, Display, TEXT("[Gezeitenbucht] %s"), *Line); Log.Add(Line); };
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
			const float Z = Height(x - HalfM, y - HalfM, (float)S.Seed);
			HeightM[y * Size + x] = Z;
			Heights[y * Size + x] = (uint16)FMath::Clamp(FMath::RoundToInt(32768.f + Z * 100.f * 128.f / ZScale), 0, 65535);
			MinZ = FMath::Min(MinZ, Z);
			MaxZ = FMath::Max(MaxZ, Z);
		}
	}
	Note(FString::Printf(TEXT("Höhen berechnet: %d x %d m, %.1f bis %.1f m"), Size, Size, MinZ, MaxZ));

	// Bodenschichten (Set „kueste“): Wiese, Sand (Strand, Meeresgrund), Kiesweg, Fels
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
				const float Z = HeightM[Idx];
				float Rock = Smooth(30.f, 42.f, SlopeDeg);
				// Inseln, Riffring über Wasser, Gezeitentümpel und Grotte: Fels
				for (const FIsland& I : Islands)
				{
					Rock = FMath::Max(Rock, (1.f - Smooth(I.R * 0.8f, I.R * 1.1f, FVector2D::Distance(P, I.C))) * Smooth(-0.5f, 0.5f, Z));
				}
				Rock = FMath::Max(Rock, (1.f - Smooth(0.f, 35.f, FMath::Abs(P.Size() - 505.f))) * Smooth(-1.f, 0.f, Z));
				Rock = FMath::Max(Rock, 0.85f * (1.f - Smooth(30.f, 42.f, FVector2D::Distance(P, TidePools))));
				Rock = FMath::Max(Rock, 0.8f * (1.f - Smooth(15.f, 25.f, FVector2D::Distance(P, StoneCircle))));
				// Sand: Strand und Meeresgrund (unter 2,5 m), im Delta nur halb (Schlick und Gras)
				const float Delta = (1.f - Smooth(80.f, 130.f, FMath::Abs(P.X - DeltaCenter.X))) * (1.f - Smooth(270.f, 330.f, P.Y));
				float Dirt = (1.f - Smooth(1.5f, 3.5f, Z)) * (1.f - 0.5f * Delta);
				Dirt = FMath::Clamp(Dirt + 0.2f * Fbm(P.X / 20.f, P.Y / 20.f, 2, S.Seed + 40), 0.f, 1.f) * (1.f - Rock);
				float Path = 1.f - Smooth(2.2f, 4.0f, RoadDist(P));
				Path = FMath::Max(Path, 1.f - Smooth(26.f, 31.f, FVector2D::Distance(P, Plaza)));   // Hauptplatz
				Path *= (1.f - Rock);
				Dirt *= (1.f - Path);
				const float Grass = FMath::Max(0.f, 1.f - Rock - Dirt - Path);
				const float Sum = FMath::Max(Rock + Dirt + Path + Grass, 0.001f);
				const auto Byte = [Sum](float V) { return (uint8)FMath::Clamp(FMath::RoundToInt(255.f * V / Sum), 0, 255); };
				R.LayerData[Idx] = Byte(Rock);
				Di.LayerData[Idx] = Byte(Dirt);
				Pa.LayerData[Idx] = Byte(Path);
				G.LayerData[Idx] = (uint8)FMath::Clamp(255 - R.LayerData[Idx] - Di.LayerData[Idx] - Pa.LayerData[Idx], 0, 255);
			}
		}
		Layers = {G, Di, Pa, R};
		Note(TEXT("Bodenschichten: Wiese, Sand, Kiesweg, Fels"));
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
	Landscape->SetActorLabel(TEXT("Gelaende_Gezeitenbucht"));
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
	const float Sd = (float)S.Seed;
	Note(FString::Printf(TEXT("Gelände angelegt, Material %s"), *S.MaterialPath));
	Note(FString::Printf(TEXT("Hauptplatz %.1f m, Strandviertel %.1f m, Leuchtturmfels %.1f m, Tümpel %.1f m, Grotte %.1f m, Delta %.1f m, Steinkreis %.1f m"),
		Height(Plaza.X, Plaza.Y, Sd), Height(0.f, 80.f, Sd), Height(-150.f, -140.f, Sd), Height(TidePools.X, TidePools.Y, Sd),
		Height(GrottoMouth.X, GrottoMouth.Y + 20.f, Sd), Height(300.f, 200.f, Sd), Height(StoneCircle.X, StoneCircle.Y, Sd)));
	return FString::Join(Log, TEXT("\n"));
}

FString UPortalisWorldBuilder::BuildGezeitenbuchtWater(const FString& SeaMaterialPath, const FString& RiverMaterialPath, int32 Seed)
{
	using namespace Gezeiten;
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* SeaMat = LoadObject<UMaterialInterface>(nullptr, *SeaMaterialPath);
	UMaterialInterface* RiverMat = LoadObject<UMaterialInterface>(nullptr, *RiverMaterialPath);
	if (!World || !Plane || !Cube || !SeaMat)
	{
		return TEXT("FEHLER: Welt, Grundform oder Meer-Material fehlt");
	}
	if (!RiverMat)
	{
		RiverMat = SeaMat;
	}
	auto NoCollide = [](UStaticMeshComponent* C)
	{
		C->SetCollisionProfileName(TEXT("NoCollision"));
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetGenerateOverlapEvents(false);
		C->SetCanEverAffectNavigation(false);
	};

	// 1) Das Meer: eine große Fläche auf 0 m (16 km breit, reicht bis zum Horizont). Senken an Land (Tümpel, Grotte, Delta) liegen darunter.
	AStaticMeshActor* Sea = World->SpawnActor<AStaticMeshActor>(FVector(0.0, 0.0, SeaLevel * 100.f), FRotator::ZeroRotator);
	Sea->SetActorLabel(TEXT("Wasser_Meer"));
	UStaticMeshComponent* SeaComp = Sea->GetStaticMeshComponent();
	SeaComp->SetStaticMesh(Plane);
	SeaComp->SetMaterial(0, SeaMat);
	SeaComp->SetWorldScale3D(FVector(16000.f, 16000.f, 1.f));
	SeaComp->SetCastShadow(false);
	NoCollide(SeaComp);

	// 2) Fluss oberhalb des Deltas: Kette geneigter Flächen (steigt um 2,5 cm je Meter)
	int32 N = 0;
	for (float Y = 290.f; Y < 640.f; Y += 40.f)
	{
		const FVector2D A(RiverX(Y), Y), B(RiverX(Y + 40.f), Y + 40.f);
		const FVector2D C = (A + B) * 0.5f;
		const float Len = FVector2D::Distance(A, B);
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(B.Y - A.Y, B.X - A.X));
		const float Pitch = FMath::RadiansToDegrees(FMath::Atan2(RiverLevel(B.Y) - RiverLevel(A.Y), Len));
		AStaticMeshActor* Act = World->SpawnActor<AStaticMeshActor>(FVector(C.X * 100.f, C.Y * 100.f, (RiverLevel(C.Y) + 0.05f) * 100.f), FRotator(Pitch, Yaw, 0.f));
		Act->SetActorLabel(FString::Printf(TEXT("Wasser_Fluss_%d"), N++));
		UStaticMeshComponent* Comp = Act->GetStaticMeshComponent();
		Comp->SetStaticMesh(Plane);
		Comp->SetMaterial(0, RiverMat);
		Comp->SetWorldScale3D(FVector(Len + 10.f, 2.f * RiverHalfWidth(C.Y) + 10.f, 1.f));
		Comp->SetCastShadow(false);
		NoCollide(Comp);
	}

	// 3) Unsichtbare Grenze: Ring aus Quadern (im Spiel versteckt, blockiert alles) auf r = 600 m
	int32 Walls = 0;
	const int32 Segments = 96;
	const float SegLen = 2.f * PI * BorderRadius / Segments + 2.f;
	for (int32 i = 0; i < Segments; ++i)
	{
		const float A = 2.f * PI * (i + 0.5f) / Segments;
		const FVector2D P(BorderRadius * FMath::Cos(A), BorderRadius * FMath::Sin(A));
		const float Ground = Height(P.X, P.Y, (float)Seed);
		const float Bottom = FMath::Min(Ground, 0.f) - 12.f;
		const float Top = FMath::Max(Ground, 0.f) + 40.f;
		AStaticMeshActor* Wall = World->SpawnActor<AStaticMeshActor>(FVector(P.X * 100.f, P.Y * 100.f, (Bottom + Top) * 50.f),
			FRotator(0.f, FMath::RadiansToDegrees(A) + 90.f, 0.f));
		Wall->SetActorLabel(FString::Printf(TEXT("Grenze_%02d"), Walls++));
		UStaticMeshComponent* Comp = Wall->GetStaticMeshComponent();
		Comp->SetStaticMesh(Cube);
		Comp->SetWorldScale3D(FVector(SegLen, 2.f, Top - Bottom));   // Würfel = 1 m
		Comp->SetCollisionProfileName(TEXT("BlockAll"));
		Comp->SetCastShadow(false);
		Wall->SetActorHiddenInGame(true);
	}
	return FString::Printf(TEXT("Meer auf %.0f m, Fluss: %d Flächen, Grenze: %d Wandstücke auf r = %.0f m"), SeaLevel, N, Walls, BorderRadius);
}

FString UPortalisWorldBuilder::BuildGezeitenbuchtForest(const TArray<FString>& TreeMeshes, int32 MaxTrees, int32 Seed)
{
	using namespace Gezeiten;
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
	Forest->SetActorLabel(TEXT("Wald_Gezeitenbucht"));
	TArray<UHierarchicalInstancedStaticMeshComponent*> Comps;
	for (UStaticMesh* M : Meshes)
	{
		UHierarchicalInstancedStaticMeshComponent* H = NewObject<UHierarchicalInstancedStaticMeshComponent>(Forest, *FString::Printf(TEXT("Baeume_%s"), *M->GetName()));
		H->SetStaticMesh(M);
		H->SetMobility(EComponentMobility::Static);
		H->SetupAttachment(Root);
		H->InstanceEndCullDistance = 140000;
		H->InstanceStartCullDistance = 120000;
		H->SetCollisionProfileName(TEXT("BlockAll"));
		Forest->AddInstanceComponent(H);
		H->RegisterComponent();
		Comps.Add(H);
	}
	FRandomStream Rng(Seed + 91);
	TArray<TPair<int32, FTransform>> Candidates;
	for (float Py = -620.f; Py < 630.f; Py += 12.f)
	{
		for (float Px = -620.f; Px < 630.f; Px += 12.f)
		{
			const FVector2D P(Px + Rng.FRandRange(-5.f, 5.f), Py + Rng.FRandRange(-5.f, 5.f));
			const float D = P.Y - CoastY(P.X);
			if (D < 70.f || RoadDist(P) < 12.f || FVector2D::Distance(P, StoneCircle) < 55.f
				|| FMath::Abs(P.X - RiverX(P.Y)) < RiverHalfWidth(P.Y) + 18.f
				|| (FMath::Abs(P.X - GrottoMouth.X) < 25.f && P.Y < GrottoMouth.Y + 80.f))
			{
				continue;
			}
			const float Z = Height(P.X, P.Y, (float)Seed);
			if (Z < 5.f)
			{
				continue;
			}
			const float Zx = Height(P.X + 3.f, P.Y, (float)Seed), Zy = Height(P.X, P.Y + 3.f, (float)Seed);
			if (FMath::RadiansToDegrees(FMath::Atan(FVector2D(Zx - Z, Zy - Z).Size() / 3.f)) > 28.f)
			{
				continue;
			}
			// lockere Haine auf den Hügeln (≈ 30 %), zur Küste hin offen
			const float Mask = Fbm(P.X / 140.f, P.Y / 140.f, 3, Seed + 50);
			if (Rng.FRand() > Smooth(0.05f, 0.28f, Mask) * Smooth(70.f, 140.f, D))
			{
				continue;
			}
			const int32 Kind = Rng.RandRange(0, Comps.Num() - 1);
			const float Scale = Rng.FRandRange(1.1f, 1.9f);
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
