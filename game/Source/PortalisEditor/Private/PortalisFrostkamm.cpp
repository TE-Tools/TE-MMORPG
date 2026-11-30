// Frost-Startgebiet „Der Frostkamm“ (Rhimen) – Gelände, Eis und Wasser. Bauplan: docs/design/STARTGEBIETE.md
// Aufbau wie PortalisGlutkessel.cpp (Aufgabe P2-14, PC 2).
#include "PortalisWorldBuilder.h"
#include "PortalisLog.h"

#include "Editor.h"
#include "EngineUtils.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Landscape.h"
#include "LandscapeInfo.h"
#include "LandscapeLayerInfoObject.h"
#include "LandscapeProxy.h"
#include "Materials/MaterialInterface.h"

namespace Frost
{
	constexpr int32 QuadsPerSection = 127;
	constexpr int32 SectionsPerComponent = 2;
	constexpr float ZScale = 300.f;      // Höhenbereich ±768 m (Gipfel bis 700 m)
	constexpr float WaterLevel = 2.f;    // m – Gletscherbach
	constexpr float LakeIce = 2.4f;      // m – Oberfläche des gefrorenen Sees
	constexpr float SpringWater = 3.4f;  // m – heiße Quellen

	const FVector2D LakeCenter(450.f, 50.f);
	constexpr float LakeRX = 125.f, LakeRY = 90.f;     // Oval 250 × 180 m
	const FVector2D Icefall(-600.f, 300.f);
	const FVector2D Velmhir(-150.f, 0.f);
	const FVector2D Frostwald(-450.f, -450.f);
	const TArray<FVector> Springs = {{440, -430, 15}, {484, -462, 11}, {450, -500, 9}};  // x, y, Radius (etwas westlich des Bauplans, dort ist der Talboden flach)

	// Gletscherbach vom Eisfall in den See (Mittellinie in m)
	const TArray<FVector2D> Stream = {{-590, 300}, {-480, 286}, {-350, 252}, {-200, 214}, {-50, 182}, {100, 142}, {230, 102}, {335, 70}};

	// Wege (Mittellinien in m)
	const TArray<TArray<FVector2D>> Roads = {
		{{-60, 0}, {100, 18}, {250, 38}, {318, 48}},                                   // Velmhir → See
		{{-60, -30}, {-40, -200}, {-10, -380}, {0, -600}, {0, -800}, {0, -950}},        // → Moränen → Pass
		{{-40, -200}, {-250, -330}, {-450, -450}},                                      // → Frostwald
		{{-10, -380}, {250, -420}, {415, -440}},                                        // → Heiße Quellen
		{{-80, 120}, {-300, 215}, {-545, 292}},                                         // → Eisfall
		{{-40, 60}, {-10, 200}, {0, 350}, {10, 600}},                                   // → Gletscherzunge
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

	/** Grate: 1 an Kämmen, 0 in Mulden – für spitze Gipfel. */
	float Ridge(float X, float Y, float Seed)
	{
		return 1.f - FMath::Abs(Fbm(X, Y, 4, Seed)) * 2.2f;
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

	float ValleyCenterX(float Y) { return 40.f * FMath::Sin(Y / 380.f); }

	/** Talboden: 4 m im Süden, nach Norden bis 80 m ansteigend. */
	float FloorHeight(float X, float Y, float Seed)
	{
		return 4.f + 76.f * Smooth(250.f, 850.f, Y) + 1.5f * Fbm(X / 90.f, Y / 90.f, 3, Seed);
	}

	float StreamHalfWidth(const FVector2D& P, float Seed) { return 3.f + 1.f * (1.f + Fbm(P.X / 70.f, P.Y / 70.f, 2, Seed + 11)); } // 5–8 m breit

	/** Gletscherzunge: halbe Breite und Anteil (0 = außerhalb, 1 = Mitte). */
	float GlacierShape(float X, float Y, float& OutHalfW)
	{
		OutHalfW = 125.f + 45.f * Smooth(350.f, 800.f, Y);
		if (Y < 330.f)
		{
			return 0.f;
		}
		const float Dx = FMath::Abs(X - ValleyCenterX(Y)) / OutHalfW;
		return FMath::Max(0.f, 1.f - Dx * Dx) * Smooth(330.f, 372.f, Y);   // steile Gletscherstirn
	}

	float LakeR(const FVector2D& P)
	{
		return FMath::Sqrt(FMath::Square((P.X - LakeCenter.X) / LakeRX) + FMath::Square((P.Y - LakeCenter.Y) / LakeRY));
	}

	/** Moränenwälle quer zum Tal (0 … 1), mit Lücken für die Wege. */
	float Moraine(const FVector2D& P, float Seed)
	{
		const float D1 = FMath::Abs(P.Y - (-330.f + 25.f * FMath::Sin(P.X / 90.f)));
		const float D2 = FMath::Abs(P.Y - (-560.f + 30.f * FMath::Sin(P.X / 120.f + 1.f)));
		const float M = FMath::Max(0.55f * (1.f - Smooth(0.f, 38.f, D1)), 1.f - Smooth(0.f, 48.f, D2));
		return M * (0.75f + 0.25f * Fbm(P.X / 60.f, P.Y / 60.f, 2, Seed + 5)) * Smooth(6.f, 16.f, RoadDist(P));
	}

	bool GSkipSprings = false;

	/** Wasserstand einer heißen Quelle: etwas unter dem tiefsten Punkt des Beckenrands (zwischengespeichert je Seed). */
	float SpringLevel(int32 Index, int32 Seed)
	{
		static TMap<int32, TArray<float>> Cache;
		if (const TArray<float>* Found = Cache.Find(Seed))
		{
			return (*Found)[Index];
		}
		TArray<float> Levels;
		GSkipSprings = true;
		for (const FVector& S : Springs)
		{
			float Low = 1e9f;
			for (int32 k = 0; k < 16; ++k)
			{
				const float A = k * PI / 8.f;
				Low = FMath::Min(Low, UPortalisWorldBuilder::FrostkammHeight(S.X + FMath::Cos(A) * (S.Z + 5.f), S.Y + FMath::Sin(A) * (S.Z + 5.f), Seed));
			}
			Levels.Add(Low - 0.5f);
		}
		GSkipSprings = false;
		return Cache.Add(Seed, Levels)[Index];
	}
}

float UPortalisWorldBuilder::FrostkammHeight(float X, float Y, int32 SeedInt)
{
	using namespace Frost;
	const float Seed = (float)SeedInt;
	const FVector2D P(X, Y);
	const float Floor = FloorHeight(X, Y, Seed);
	const float Ax = FMath::Abs(X - ValleyCenterX(Y));

	// 1) U-förmiges Gletschertal (ca. 900 m breit), Gipfelkranz im Osten und Westen 500–700 m
	const float PeakH = 520.f + 170.f * FMath::Clamp(Ridge(X / 260.f, Y / 260.f, Seed + 1), 0.f, 1.f);
	const float WallT = Smooth(430.f, 920.f, Ax);
	float Z = Floor + (PeakH - Floor) * FMath::Pow(WallT, 2.1f);
	// Norden hinter dem Gletscher und Süden: ebenfalls Gipfel
	Z = FMath::Lerp(Z, FMath::Max(Z, PeakH * 0.95f), FMath::Pow(Smooth(800.f, 1010.f, Y), 1.6f));
	Z = FMath::Lerp(Z, FMath::Max(Z, PeakH * 0.8f), FMath::Pow(Smooth(-760.f, -1010.f, Y), 1.6f));
	Z += 28.f * Fbm(X / 70.f, Y / 70.f, 4, Seed + 2) * FMath::Max(WallT, Smooth(800.f, 1000.f, FMath::Abs(Y)));

	// 2) Gletscherzunge von (0, +700) bis (0, +350), 80–150 m, mit Spaltenfeld um (0, +600)
	{
		float HalfW = 0.f;
		const float G = GlacierShape(X, Y, HalfW);
		if (G > 0.f)
		{
			const float H = 24.f + 60.f * Smooth(350.f, 820.f, Y);
			float Zg = Floor + H * FMath::Sqrt(G) + 2.5f * Fbm(X / 50.f, Y / 50.f, 3, Seed + 14) * FMath::Sqrt(G);
			if (Y > 470.f && Y < 740.f && G > 0.12f)
			{
				const float Phase = (Y + 9.f * Fbm(X / 40.f, Y / 40.f, 2, Seed + 3)) / 27.f;
				const float D = FMath::Abs(FMath::Frac(Phase) - 0.5f) * 27.f;
				if (D < 1.6f && RoadDist(P) > 4.f)
				{
					Zg -= 6.f * (1.f - D / 1.6f) * Smooth(470.f, 520.f, Y) * (1.f - Smooth(700.f, 740.f, Y));
				}
			}
			Z = FMath::Max(Z, Zg);
		}
	}

	// 3) Eiswand hinter Velmhir: 60 m hohe Stufe westlich von x = −195 (die eigentliche Wand sind Eisblöcke)
	{
		const float Along = 1.f - Smooth(240.f, 330.f, FMath::Abs(Y));
		const float Step = 62.f * Smooth(-188.f, -206.f, X) * Along;
		Z = FMath::Max(Z, Floor + Step);
	}

	// 4) Terrassen von Velmhir am Fuß der Wand: oben +6 m (x < −120), unten +3 m, Treppe in der Mitte
	{
		const float InY = 1.f - Smooth(130.f, 160.f, FMath::Abs(Y));
		const float InX = Smooth(-30.f, -45.f, X) * (1.f - Smooth(-194.f, -197.f, X));
		if (InY * InX > 0.f)
		{
			const float Upper = Smooth(-115.f, -125.f, X);
			const float Stair = 1.f - Smooth(6.f, 9.f, FMath::Abs(Y));
			const float StairZ = FMath::Lerp(3.f, 6.f, Smooth(-100.f, -135.f, X));
			const float T = FMath::Lerp(3.f + 3.f * Upper, StairZ, Stair);
			Z = FMath::Lerp(Z, 4.f + T, InY * InX);
		}
	}

	// 5) Eisfall im Westen: 40 m hohe, fast senkrechte Kante bei x ≈ −635, davor ebener Talboden, dahinter ein Sims
	{
		const float InY = 1.f - Smooth(50.f, 150.f, FMath::Abs(Y - Icefall.Y));
		if (InY > 0.f && X > -780.f)
		{
			float Cut = Floor + 1.f + 41.f * Smooth(-631.f, -639.f, X);
			Cut = FMath::Lerp(Cut, Z, Smooth(-690.f, -775.f, X));
			Z = FMath::Lerp(Z, FMath::Min(Z, Cut), InY);
		}
	}

	// 6) Moränenhügel im Süden (10–40 m), Frostwald in einer windgeschützten Mulde
	Z += 34.f * Moraine(P, Seed) * (1.f - WallT);
	Z -= 7.f * (1.f - Smooth(70.f, 170.f, FVector2D::Distance(P, Frostwald)));

	// 7) Pass im Süden: Sattel auf 220 m
	{
		const float CenterX = 15.f * FMath::Sin(Y / 50.f);
		const float Across = FMath::Abs(X - CenterX);
		if (Y < -690.f && Across < 85.f)
		{
			const float PassZ = FMath::Lerp(Floor + 4.f, 220.f, Smooth(-700.f, -960.f, Y)) + 1.f * Fbm(X / 20.f, Y / 20.f, 2, Seed);
			const float W = 1.f - Smooth(16.f, 85.f, Across);
			Z = FMath::Lerp(Z, FMath::Min(Z, PassZ), W);
		}
	}

	// 8) Gefrorener See: Senke unter dem Eis, flaches Ufer
	{
		const float R = LakeR(P);
		if (R < 1.f)
		{
			Z = FMath::Min(Z, LakeIce - 0.6f - 4.5f * (1.f - R * R));
		}
		else if (R < 1.3f)
		{
			Z = FMath::Min(Z, FMath::Lerp(LakeIce + 0.4f, Z, Smooth(1.f, 1.3f, R)));
		}
	}

	// 9) Gletscherbach: 5–8 m breit, 1,5–3 m eingeschnitten
	{
		const float Ds = DistToLine(P, Stream);
		const float HalfW = StreamHalfWidth(P, Seed);
		if (Ds < HalfW)
		{
			Z = FMath::Min(Z, WaterLevel - 0.4f - 1.2f * (1.f - Ds / HalfW));
		}
		else if (Ds < HalfW + 6.f)
		{
			Z = FMath::Min(Z, FMath::Lerp(WaterLevel + 0.5f, Z, Smooth(HalfW, HalfW + 6.f, Ds)));
		}
	}

	// 10) Heiße Quellen: drei Becken; Wasserstand je Becken nach dem Gelände dort (sie liegen am Hangfuß)
	if (!GSkipSprings)
	{
		for (int32 i = 0; i < Springs.Num(); ++i)
		{
			const FVector& S = Springs[i];
			const float Level = SpringLevel(i, SeedInt);
			const float D = FVector2D::Distance(P, FVector2D(S.X, S.Y));
			if (D < S.Z)
			{
				Z = FMath::Min(Z, Level - 0.3f - 1.4f * (1.f - FMath::Square(D / S.Z)));
			}
			else if (D < S.Z + 5.f)
			{
				Z = FMath::Min(Z, FMath::Lerp(Level + 0.35f, Z, Smooth(S.Z, S.Z + 5.f, D)));
			}
		}
	}
	return Z;
}

FString UPortalisWorldBuilder::BuildFrostkammTerrain(const FPortalisTerrainSettings& S)
{
	using namespace Frost;
	TArray<FString> Log;
	auto Note = [&Log](const FString& Line) { UE_LOG(LogPortalis, Display, TEXT("[Frostkamm] %s"), *Line); Log.Add(Line); };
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
			const float Z = FrostkammHeight(x - HalfM, y - HalfM, S.Seed);
			HeightM[y * Size + x] = Z;
			Heights[y * Size + x] = (uint16)FMath::Clamp(FMath::RoundToInt(32768.f + Z * 100.f * 128.f / ZScale), 0, 65535);
			MinZ = FMath::Min(MinZ, Z);
			MaxZ = FMath::Max(MaxZ, Z);
		}
	}
	Note(FString::Printf(TEXT("Höhen berechnet: %d x %d m, %.0f bis %.0f m"), Size, Size, MinZ, MaxZ));

	// Bodenschichten: Schnee (Grund), Geröll (Moränen, Ufer, Quellen), festgetretener Schnee (Wege, Velmhir), Fels (steil)
	auto LoadLayer = [](const FString& Path) { return LoadObject<ULandscapeLayerInfoObject>(nullptr, *Path); };
	ULandscapeLayerInfoObject* LSnow = LoadLayer(S.GrassLayer);
	ULandscapeLayerInfoObject* LGravel = LoadLayer(S.DirtLayer);
	ULandscapeLayerInfoObject* LPath = LoadLayer(S.PathLayer);
	ULandscapeLayerInfoObject* LRock = LoadLayer(S.RockLayer);
	TArray<FLandscapeImportLayerInfo> Layers;
	if (LSnow && LGravel && LPath && LRock)
	{
		FLandscapeImportLayerInfo G(LSnow->GetLayerName()), Di(LGravel->GetLayerName()), Pa(LPath->GetLayerName()), R(LRock->GetLayerName());
		G.LayerInfo = LSnow; Di.LayerInfo = LGravel; Pa.LayerInfo = LPath; R.LayerInfo = LRock;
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

				// Fels nur an sehr steilen Stellen; oben bleibt Schnee in Rinnen und auf Simsen liegen
				const float SnowPatch = Smooth(-0.1f, 0.25f, Fbm(P.X / 45.f, P.Y / 45.f, 3, S.Seed + 13));
				const float Rock = Smooth(38.f, 56.f, SlopeDeg) * (1.f - 0.75f * SnowPatch * Smooth(60.f, 160.f, HeightM[Idx]));
				float Gravel = FMath::Max(Smooth(0.45f, 0.85f, Moraine(P, S.Seed)) * 0.75f * Smooth(-0.15f, 0.25f, Fbm(P.X / 35.f, P.Y / 35.f, 2, S.Seed + 15)),
					1.f - Smooth(StreamHalfWidth(P, S.Seed) + 1.5f, StreamHalfWidth(P, S.Seed) + 6.f, DistToLine(P, Stream)));
				for (const FVector& Sp : Springs)
				{
					Gravel = FMath::Max(Gravel, 1.f - Smooth(Sp.Z + 3.f, Sp.Z + 16.f, FVector2D::Distance(P, FVector2D(Sp.X, Sp.Y))));
				}
				Gravel = FMath::Max(Gravel, 0.8f * (1.f - Smooth(25.f, 60.f, FVector2D::Distance(P, FVector2D(-625.f, Icefall.Y)))));
				Gravel = Smooth(0.3f, 0.6f, Gravel + 0.2f * Fbm(P.X / 25.f, P.Y / 25.f, 2, S.Seed + 12)) * (1.f - Rock);
				const bool bCity = P.X > -197.f && P.X < -35.f && FMath::Abs(P.Y) < 150.f;
				float Path = FMath::Max(1.f - Smooth(2.5f, 4.5f, RoadDist(P)), bCity ? 1.f : 0.f);
				Path *= (1.f - Rock);
				Gravel *= (1.f - Path);
				const float Snow = FMath::Max(0.f, 1.f - Rock - Gravel - Path);
				const float Sum = Rock + Gravel + Path + Snow;
				const auto Byte = [Sum](float V) { return (uint8)FMath::Clamp(FMath::RoundToInt(255.f * V / Sum), 0, 255); };
				R.LayerData[Idx] = Byte(Rock);
				Di.LayerData[Idx] = Byte(Gravel);
				Pa.LayerData[Idx] = Byte(Path);
				G.LayerData[Idx] = (uint8)FMath::Clamp(255 - R.LayerData[Idx] - Di.LayerData[Idx] - Pa.LayerData[Idx], 0, 255);
			}
		}
		Layers = {G, Di, Pa, R};
		Note(TEXT("Bodenschichten: Schnee, Geröll, Weg, Fels"));
	}
	else
	{
		Note(TEXT("WARNUNG: Bodenschichten nicht gefunden"));
	}

	TMap<FGuid, TArray<uint16>> HeightData;
	HeightData.Add(FGuid(), MoveTemp(Heights));
	TMap<FGuid, TArray<FLandscapeImportLayerInfo>> LayerData;
	LayerData.Add(FGuid(), Layers);
	const FVector Location(-HalfM * 100.f, -HalfM * 100.f, 0.0);
	ALandscape* Landscape = World->SpawnActor<ALandscape>(Location, FRotator::ZeroRotator);
	Landscape->LandscapeMaterial = LoadObject<UMaterialInterface>(nullptr, *S.MaterialPath);
	Landscape->SetActorRelativeScale3D(FVector(100.f, 100.f, ZScale));
	Landscape->Import(FGuid::NewGuid(), 0, 0, Size - 1, Size - 1, SectionsPerComponent, QuadsPerSection, HeightData, TEXT(""),
		LayerData, ELandscapeImportAlphamapType::Additive, TArrayView<const FLandscapeLayer>());
	Landscape->SetActorLabel(TEXT("Gelaende_Frostkamm"));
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
	Note(FString::Printf(TEXT("Gelände angelegt: %s, Material %s"), *Landscape->GetName(), *S.MaterialPath));
	Note(FString::Printf(TEXT("Velmhir obere Terrasse %.1f m, Gletscherzunge bei (0, 600) %.1f m, See-Eis auf %.1f m, Pass %.1f m"),
		FrostkammHeight(-150, 0, S.Seed), FrostkammHeight(0, 600, S.Seed), LakeIce, FrostkammHeight(0, -950, S.Seed)));
	return FString::Join(Log, TEXT("\n"));
}

namespace Frost
{
	AStaticMeshActor* SpawnShape(UWorld* World, UStaticMesh* Mesh, UMaterialInterface* Mat, const FString& Label,
		const FVector& LocationM, const FRotator& Rot, const FVector& SizeM, bool bCollide)
	{
		AStaticMeshActor* A = World->SpawnActor<AStaticMeshActor>(LocationM * 100.f, Rot);
		A->SetActorLabel(Label);
		UStaticMeshComponent* C = A->GetStaticMeshComponent();
		C->SetStaticMesh(Mesh);
		C->SetMaterial(0, Mat);
		C->SetWorldScale3D(SizeM);   // Grundformen sind 1 × 1 × 1 m
		C->SetCollisionEnabled(bCollide ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		return A;
	}

	FVector TerrainNormal(float X, float Y, int32 Seed)
	{
		const float Dx = UPortalisWorldBuilder::FrostkammHeight(X + 2.f, Y, Seed) - UPortalisWorldBuilder::FrostkammHeight(X - 2.f, Y, Seed);
		const float Dy = UPortalisWorldBuilder::FrostkammHeight(X, Y + 2.f, Seed) - UPortalisWorldBuilder::FrostkammHeight(X, Y - 2.f, Seed);
		return FVector(-Dx / 4.f, -Dy / 4.f, 1.f).GetSafeNormal();
	}

	float SlopeDegAt(float X, float Y, int32 Seed)
	{
		return FMath::RadiansToDegrees(FMath::Acos(TerrainNormal(X, Y, Seed).Z));
	}
}

FString UPortalisWorldBuilder::BuildFrostkammIce(const FString& IceMaterialPath, const FString& WaterMaterialPath, const FString& SpringMaterialPath, int32 Seed)
{
	using namespace Frost;
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* Cone = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));
	UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	UMaterialInterface* Ice = LoadObject<UMaterialInterface>(nullptr, *IceMaterialPath);
	UMaterialInterface* Water = LoadObject<UMaterialInterface>(nullptr, *WaterMaterialPath);
	UMaterialInterface* SpringWaterMat = LoadObject<UMaterialInterface>(nullptr, *SpringMaterialPath);
	if (!World || !Cube || !Cylinder || !Cone || !Plane || !Ice || !Water)
	{
		return TEXT("FEHLER: Welt, Grundformen oder Eis-/Wasser-Material fehlt");
	}
	if (!SpringWaterMat)
	{
		SpringWaterMat = Water;
	}
	for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
	{
		if (It->GetActorLabel().StartsWith(TEXT("Eis_")) || It->GetActorLabel().StartsWith(TEXT("Wasser_")))
		{
			World->EditorDestroyActor(*It, true);
		}
	}
	FRandomStream Rng(Seed);
	TArray<FString> Log;

	// Gefrorener See: eine begehbare Eisplatte (20 cm), außerhalb des Ovals liegt sie unter dem Ufer
	SpawnShape(World, Cube, Ice, TEXT("Eis_See"), FVector(LakeCenter.X, LakeCenter.Y, LakeIce - 0.1f), FRotator::ZeroRotator,
		FVector(LakeRX * 2.f + 8.f, LakeRY * 2.f + 8.f, 0.2f), true);

	// Gletscherbach: eine Wasserfläche über dem Bachlauf; sichtbar nur, wo das Gelände tiefer liegt
	SpawnShape(World, Plane, Water, TEXT("Wasser_Gletscherbach"), FVector(-130.f, 185.f, WaterLevel), FRotator::ZeroRotator,
		FVector(960.f, 270.f, 1.f), false);
	for (int32 i = 0; i < Springs.Num(); ++i)
	{
		const FVector& Sp = Springs[i];
		SpawnShape(World, Plane, SpringWaterMat, FString::Printf(TEXT("Wasser_Quelle_%d"), i), FVector(Sp.X, Sp.Y, SpringLevel(i, Seed)), FRotator::ZeroRotator,
			FVector(Sp.Z * 2.f + 4.f, Sp.Z * 2.f + 4.f, 1.f), false);
	}

	// Eiswand hinter Velmhir: Blöcke 55–80 m hoch, Vorderseite bei x ≈ −186 (verdeckt die Geländestufe), dazwischen Pfeiler
	int32 Wall = 0;
	for (float Y = -290.f; Y <= 290.f; Y += 26.f)
	{
		const float H = 66.f + Rng.FRandRange(-8.f, 14.f) - 20.f * Smooth(210.f, 290.f, FMath::Abs(Y));
		const float Front = -186.f + Rng.FRandRange(-2.5f, 1.f);
		const float Depth = 22.f;
		const float Base = FloorHeight(Front, Y, Seed) - 4.f;
		SpawnShape(World, Cube, Ice, FString::Printf(TEXT("Eis_Wand_%d"), Wall++), FVector(Front - Depth * 0.5f, Y, Base + H * 0.5f),
			FRotator(Rng.FRandRange(-1.5f, 1.5f), Rng.FRandRange(-5.f, 5.f), 0.f), FVector(Depth, Rng.FRandRange(28.f, 36.f), H), true);
		if (Rng.FRand() < 0.45f)
		{
			// Eispfeiler vor der Wand (schräg, wie abgebrochene Eiszacken)
			const float Ph = H * Rng.FRandRange(0.55f, 0.9f);
			SpawnShape(World, Cube, Ice, FString::Printf(TEXT("Eis_Wand_%d"), Wall++), FVector(Front + 1.f, Y + Rng.FRandRange(-10.f, 10.f), Base + Ph * 0.5f),
				FRotator(Rng.FRandRange(-4.f, 4.f), Rng.FRandRange(0.f, 90.f), Rng.FRandRange(-4.f, 4.f)), FVector(Rng.FRandRange(5.f, 9.f), Rng.FRandRange(5.f, 9.f), Ph), true);
		}
	}
	Log.Add(FString::Printf(TEXT("Eiswand: %d Blöcke"), Wall));

	// Gletscher: steile blaue Eisstirn an der Zunge
	int32 Front = 0;
	for (float Dx = -165.f; Dx <= 165.f; Dx += 11.f)
	{
		const float X = ValleyCenterX(345.f) + Dx;
		float HalfW = 0.f;
		// Stirn dort, wo die Zunge anfängt (erste Stelle mit Gletscher)
		float Ys = 330.f;
		while (Ys < 450.f && GlacierShape(X, Ys, HalfW) < 0.35f)
		{
			Ys += 2.f;
		}
		if (Ys >= 450.f)
		{
			continue;
		}
		const float Top = FrostkammHeight(X, Ys + 6.f, Seed);
		const float Bottom = FloorHeight(X, Ys - 10.f, Seed) - 2.f;
		const float H = FMath::Max(4.f, Top - Bottom + Rng.FRandRange(0.f, 3.f));
		SpawnShape(World, Cube, Ice, FString::Printf(TEXT("Eis_Stirn_%d"), Front++), FVector(X, Ys - 2.f, Bottom + H * 0.5f),
			FRotator(Rng.FRandRange(-8.f, 4.f), Rng.FRandRange(-12.f, 12.f), Rng.FRandRange(-3.f, 3.f)), FVector(Rng.FRandRange(11.f, 15.f), Rng.FRandRange(10.f, 16.f), H), true);
	}

	// Gletscherspalten: blaues Eis im Spaltengrund (Spalten selbst sind ins Gelände geschnitten, siehe FrostkammHeight)
	int32 Cracks = 0;
	for (int32 k = 17; k <= 27; ++k)
	{
		const float Yc = 27.f * (k + 0.5f);
		if (Yc < 480.f || Yc > 735.f)
		{
			continue;
		}
		for (float Dx = -150.f; Dx <= 150.f; Dx += 14.f)
		{
			const float X = ValleyCenterX(Yc) + Dx;
			float HalfW = 0.f;
			if (GlacierShape(X, Yc, HalfW) < 0.15f || RoadDist(FVector2D(X, Yc)) < 5.f)
			{
				continue;
			}
			// genaue Spaltenmitte: tiefsten Punkt in der Nähe suchen
			float BestY = Yc, BestZ = 1e9f;
			for (float Dy = -12.f; Dy <= 12.f; Dy += 0.5f)
			{
				const float Zt = FrostkammHeight(X, Yc + Dy, Seed);
				const float Zr = FrostkammHeight(X, Yc + Dy + 4.f, Seed);
				if (Zt < BestZ && Zr - Zt > 2.f)
				{
					BestZ = Zt;
					BestY = Yc + Dy;
				}
			}
			if (BestZ > 1e8f)
			{
				continue;
			}
			SpawnShape(World, Cube, Ice, FString::Printf(TEXT("Eis_Spalte_%d"), Cracks++), FVector(X, BestY, BestZ - 0.6f),
				FRotator(0.f, Rng.FRandRange(-4.f, 4.f), 0.f), FVector(15.f, 3.4f, 1.6f), false);
		}
	}

	// Eistürme (Séracs) in Gruppen auf der Zunge – große blaue Eiszacken, halb im Schnee
	int32 Seracs = 0;
	for (int32 i = 0; i < 80 && Seracs < 52; ++i)
	{
		const float Y = Rng.FRandRange(390.f, 800.f);
		const float X = ValleyCenterX(Y) + Rng.FRandRange(-160.f, 160.f);
		float HalfW = 0.f;
		if (GlacierShape(X, Y, HalfW) < 0.25f || RoadDist(FVector2D(X, Y)) < 14.f || SlopeDegAt(X, Y, Seed) > 20.f)
		{
			continue;
		}
		const float Dir = Rng.FRandRange(0.f, 360.f);
		const int32 N = Rng.RandRange(3, 5);
		for (int32 j = 0; j < N; ++j)
		{
			const float Off = (j - N * 0.5f) * Rng.FRandRange(5.f, 8.f);
			const float Xj = X + FMath::Cos(FMath::DegreesToRadians(Dir)) * Off + Rng.FRandRange(-2.f, 2.f);
			const float Yj = Y + FMath::Sin(FMath::DegreesToRadians(Dir)) * Off + Rng.FRandRange(-2.f, 2.f);
			const float H = Rng.FRandRange(6.f, 14.f);
			const float W = Rng.FRandRange(5.f, 10.f);
			UStaticMesh* Shape = Rng.FRand() < 0.3f ? Cone : Cube;
			SpawnShape(World, Shape, Ice, FString::Printf(TEXT("Eis_Serac_%d"), Seracs++), FVector(Xj, Yj, FrostkammHeight(Xj, Yj, Seed) + H * 0.12f),
				FRotator(Rng.FRandRange(-7.f, 7.f), Dir + Rng.FRandRange(-20.f, 20.f), Rng.FRandRange(-7.f, 7.f)), FVector(W, W * Rng.FRandRange(0.5f, 0.9f), H), true);
		}
	}
	Log.Add(FString::Printf(TEXT("Gletscher: Eisstirn %d Blöcke, %d Spalten mit blauem Grund, %d Eistürme"), Front, Cracks, Seracs));

	// Eisfall: gefrorene Säulen an der 40-m-Kante (x ≈ −635), darunter ein gefrorenes Becken und Eisbrocken
	int32 Columns = 0;
	for (int32 i = 0; i < 22; ++i)
	{
		const float Y = Icefall.Y - 36.f + i * 3.4f + Rng.FRandRange(-1.f, 1.f);
		const float X = -634.f + Rng.FRandRange(-2.f, 2.f);
		const float Base = FloorHeight(-620.f, Y, Seed) - 0.5f;
		const float Top = FrostkammHeight(-642.f, Y, Seed) + 1.f;
		const float H = FMath::Max(6.f, Top - Base) * Rng.FRandRange(0.85f, 1.02f);
		const float D = Rng.FRandRange(3.f, 7.5f);
		SpawnShape(World, Cylinder, Ice, FString::Printf(TEXT("Eis_Fall_%d"), Columns++), FVector(X, Y, Base + H * 0.5f),
			FRotator(Rng.FRandRange(-3.f, 3.f), 0.f, Rng.FRandRange(-3.f, 3.f)), FVector(D, D, H), true);
	}
	SpawnShape(World, Cylinder, Ice, TEXT("Eis_Fall_Becken"), FVector(-612.f, Icefall.Y, FloorHeight(-612.f, Icefall.Y, Seed) + 0.15f), FRotator::ZeroRotator,
		FVector(34.f, 50.f, 0.5f), true);
	for (int32 i = 0; i < 14; ++i)
	{
		const float X = -618.f + Rng.FRandRange(-8.f, 22.f);
		const float Y = Icefall.Y + Rng.FRandRange(-34.f, 34.f);
		const float S = Rng.FRandRange(1.5f, 4.5f);
		SpawnShape(World, Cube, Ice, FString::Printf(TEXT("Eis_Brocken_%d"), i), FVector(X, Y, FrostkammHeight(X, Y, Seed) + S * 0.2f),
			FRotator(Rng.FRandRange(-30.f, 30.f), Rng.FRandRange(0.f, 360.f), Rng.FRandRange(-30.f, 30.f)), FVector(S, S * 0.8f, S * 0.7f), true);
	}
	Log.Add(FString::Printf(TEXT("Eisfall: %d Säulen, Becken, 14 Brocken; See-Eis auf %.1f m; Wasser: Bach und %d Quellen"), Columns, LakeIce, Springs.Num()));
	return FString::Join(Log, TEXT("\n"));
}

