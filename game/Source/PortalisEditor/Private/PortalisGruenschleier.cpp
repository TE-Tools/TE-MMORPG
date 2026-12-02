// Natur-Startgebiet „Der Grünschleier“ (Velthari) – Gelände, Fluss mit Wasserfall, Moor, Riesenwald.
// Bauplan: docs/design/STARTGEBIETE.md, Aufgabe P2-15 (PC 2). Aufbau wie PortalisGlutkessel.cpp / PortalisFrostkamm.cpp.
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

namespace Gruen
{
	constexpr int32 QuadsPerSection = 127;
	constexpr int32 SectionsPerComponent = 2;
	constexpr float ZScale = 200.f;     // ±512 m reicht (Waldkamm bis 230 m)
	constexpr float UpperLevel = 20.f;  // m – Fluss oberhalb der Steilstufe
	constexpr float LowerLevel = 4.f;   // m – Fluss unterhalb, Moortümpel

	const FVector2D Falls(300.f, 401.f);
	const FVector2D Moor(550.f, -500.f);
	const FVector2D Clearing(-500.f, 0.f);
	const FVector2D Mushrooms(-400.f, -600.f);
	const FVector2D GateHill(-600.f, 600.f);
	const FVector2D TraderGlade(800.f, 100.f);
	// Steilstufe (Felskante) von (+100, +450) nach (+500, +350), nördlich davon 15 m höher
	const FVector2D StepA(100.f, 450.f), StepB(500.f, 350.f);

	// Fluss: oberer Lauf bis zum Wasserfall, unterer Lauf bis zur Südostecke (Mittellinien in m)
	const TArray<FVector2D> UpperRiver = {{300, 1030}, {312, 860}, {288, 700}, {306, 540}, {300, 403}};
	const TArray<FVector2D> LowerRiver = {{300, 399}, {326, 330}, {420, 200}, {560, 40}, {700, -150}, {820, -380}, {900, -560}, {990, -720}};

	// Wege (Mittellinien in m), Mitte (0, 0) = Lethwyn
	const TArray<TArray<FVector2D>> Roads = {
		{{-135, 0}, {-300, 12}, {-440, 0}},                                   // → Lichtung der Blüten
		{{90, 95}, {200, 250}, {262, 372}},                                    // → Wasserfall
		{{90, -95}, {300, -300}, {490, -455}},                                 // → Moor
		{{-95, -95}, {-250, -350}, {-375, -555}},                              // → Pilzhain
		{{135, 10}, {400, 55}, {560, 75}, {700, 95}, {800, 100}, {1010, 100}}, // → Furt → Händlerlichtung → Pass
		{{-95, 95}, {-300, 300}, {-545, 548}},                                 // → Verwurzelte Pforte
		{{262, 372}, {370, 300}, {440, 250}},                                  // Hängebrücke unter dem Wasserfall
	};
	// Furten: der Flussgrund liegt dort nur knapp unter der Wasserfläche
	const TArray<FVector2D> Fords = {{545, 68}, {304, 760}};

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

	float RiverHalfWidth(const FVector2D& P, float Seed) { return 6.f + 3.f * (1.f + Fbm(P.X / 120.f, P.Y / 120.f, 2, Seed + 21)); }   // 12–18 m breit

	/** Vorzeichenbehafteter Abstand zur Steilstufe (positiv = nördlich, oben) und Anteil entlang der Kante (0 außerhalb). */
	float StepSide(const FVector2D& P, float& OutAlong)
	{
		const FVector2D AB = StepB - StepA;
		const float T = FVector2D::DotProduct(P - StepA, AB) / AB.SizeSquared();
		OutAlong = Smooth(-0.45f, 0.f, T) * (1.f - Smooth(1.f, 1.45f, T));
		const FVector2D N(-AB.Y, AB.X);   // nach Norden zeigende Normale
		return FVector2D::DotProduct(P - StepA, N.GetSafeNormal());
	}

	/** Moortümpel: 0 außerhalb, 1 in der Mitte eines Tümpels. */
	float MoorPond(const FVector2D& P, float Seed)
	{
		const float D = FVector2D::Distance(P, Moor);
		if (D > 150.f)
		{
			return 0.f;
		}
		const float N = Fbm(P.X / 28.f, P.Y / 28.f, 3, Seed + 31);
		return Smooth(0.08f, 0.2f, N) * (1.f - Smooth(110.f, 150.f, D));
	}
}

float UPortalisWorldBuilder::GruenschleierHeight(float X, float Y, int32 SeedInt)
{
	using namespace Gruen;
	const float Seed = (float)SeedInt;
	const FVector2D P(X, Y);

	// 1) Hügelland 0–60 m: runde Hügel, viele Mulden
	float Z = 10.f + 26.f * (Fbm(X / 240.f, Y / 240.f, 4, Seed) + 0.45f) + 5.f * Fbm(X / 60.f, Y / 60.f, 3, Seed + 1);
	Z = FMath::Max(Z, 6.f);

	// 2) Steilstufe: nördlich der Kante 15 m höher (Felskante, über die der Fluss fällt)
	float Along = 0.f;
	const float Side = StepSide(P, Along);
	const float StepUp = 16.f * Smooth(-2.5f, 2.5f, Side) * Along + 16.f * Smooth(30.f, 260.f, Side) * (1.f - Along);
	Z += StepUp;

	// 3) Waldkamm im Norden (120–200 m), sonst Randberge ringsum (bewaldet, Felsen oben)
	Z += (130.f + 60.f * Fbm(X / 150.f, Y / 150.f, 3, Seed + 2)) * FMath::Pow(Smooth(620.f, 960.f, Y), 1.4f);
	const float Edge = FMath::Max(FMath::Abs(X), -Y);
	float Rim = 120.f * FMath::Pow(Smooth(800.f, 1010.f, Edge), 1.3f) * (0.75f + 0.5f * Fbm(X / 120.f, Y / 120.f, 2, Seed + 3));

	// 4) Ausgänge im Rand: Pass im Osten (Hohlweg auf 40 m), Flussschlucht im Südosten
	const float PassW = 1.f - Smooth(12.f, 40.f, FMath::Abs(Y - 100.f));
	Rim *= 1.f - PassW * Smooth(760.f, 820.f, X);
	const float DLower = DistToLine(P, LowerRiver);
	Rim *= Smooth(25.f, 80.f, DLower);
	Z += Rim;
	if (X > 800.f && PassW > 0.f)
	{
		const float Hollow = FMath::Lerp(Z, 40.f + 4.f * FMath::Abs(Fbm(Y / 10.f, X / 10.f, 2, Seed)), Smooth(800.f, 900.f, X));
		Z = FMath::Lerp(Z, Hollow, PassW);
	}

	// 5) Plätze: Lethwyn (Ø 300 m, 12 m), Lichtung der Blüten (Ø 120 m, 20 m), Händlerlichtung, Pilzhain-Senke
	Z = FMath::Lerp(Z, 12.f + 1.f * Fbm(X / 40.f, Y / 40.f, 2, Seed + 4), 1.f - Smooth(150.f, 230.f, P.Size()));
	Z = FMath::Lerp(Z, 20.f, 1.f - Smooth(62.f, 110.f, FVector2D::Distance(P, Clearing)));
	Z = FMath::Lerp(Z, FMath::Min(Z, 30.f), 1.f - Smooth(40.f, 90.f, FVector2D::Distance(P, TraderGlade)));
	Z -= 5.f * (1.f - Smooth(40.f, 110.f, FVector2D::Distance(P, Mushrooms)));

	// 6) Hügel der Verwurzelten Pforte (−600, +600)
	Z += 22.f * (1.f - Smooth(25.f, 95.f, FVector2D::Distance(P, GateHill)));

	// 7) Moor: flach knapp über dem Wasser, Tümpel und Bulten
	{
		const float D = FVector2D::Distance(P, Moor);
		const float W = 1.f - Smooth(120.f, 200.f, D);
		if (W > 0.f)
		{
			const float Bulten = 0.4f * FMath::Max(0.f, Fbm(P.X / 6.f, P.Y / 6.f, 2, Seed + 32));
			float Zm = LowerLevel + 0.45f + Bulten;
			Zm = FMath::Lerp(Zm, LowerLevel - 1.2f, MoorPond(P, Seed));
			Z = FMath::Lerp(Z, Zm, W);
		}
	}

	// 8) Flusstal: Talboden 3–6 m über dem Wasser, Bett 1,5–3 m tief; Becken unter dem Wasserfall
	{
		const float DU = DistToLine(P, UpperRiver);
		const float DL = DLower;
		const bool bUpper = DU < DL && Side > 0.f;
		const float D = bUpper ? DU : DL;
		const float Level = bUpper ? UpperLevel : LowerLevel;
		const float HalfW = RiverHalfWidth(P, Seed);
		const float Valley = Level + 3.5f + 1.5f * Fbm(X / 50.f, Y / 50.f, 2, Seed + 5);
		Z = FMath::Lerp(Valley, Z, Smooth(HalfW + 6.f, HalfW + 75.f, D));
		if (D < HalfW)
		{
			float Bed = Level - 1.6f - 1.4f * (1.f - FMath::Square(D / HalfW));
			for (const FVector2D& F : Fords)
			{
				Bed = FMath::Lerp(Bed, Level - 0.35f, 1.f - Smooth(8.f, 14.f, FVector2D::Distance(P, F)));
			}
			Z = FMath::Min(Z, Bed);
		}
		else if (D < HalfW + 6.f)
		{
			Z = FMath::Min(Z, FMath::Lerp(Level + 0.5f, Z, Smooth(HalfW, HalfW + 6.f, D)));
		}
		// Wasserfall-Becken: tief und rund, unterhalb der Kante
		const float DF = FVector2D::Distance(P, Falls + FVector2D(4.f, -16.f));
		if (DF < 20.f && Side < 0.f)
		{
			Z = FMath::Min(Z, LowerLevel - 5.f * (1.f - FMath::Square(DF / 20.f)) - 0.4f);
		}
	}
	return Z;
}

float UPortalisWorldBuilder::GruenschleierRoadDistance(float X, float Y)
{
	return Gruen::RoadDist(FVector2D(X, Y));
}

FString UPortalisWorldBuilder::BuildGruenschleierTerrain(const FPortalisTerrainSettings& S)
{
	using namespace Gruen;
	TArray<FString> Log;
	auto Note = [&Log](const FString& Line) { UE_LOG(LogPortalis, Display, TEXT("[Gruenschleier] %s"), *Line); Log.Add(Line); };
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
			const float Z = GruenschleierHeight(x - HalfM, y - HalfM, S.Seed);
			HeightM[y * Size + x] = Z;
			Heights[y * Size + x] = (uint16)FMath::Clamp(FMath::RoundToInt(32768.f + Z * 100.f * 128.f / ZScale), 0, 65535);
			MinZ = FMath::Min(MinZ, Z);
			MaxZ = FMath::Max(MaxZ, Z);
		}
	}
	Note(FString::Printf(TEXT("Höhen berechnet: %d x %d m, %.0f bis %.0f m"), Size, Size, MinZ, MaxZ));

	// Bodenschichten: Laub und Moos (Grund), Walderde (Ufer, Moor, Lethwyn-Wurzeln), Holzschnitzelweg, bemooster Fels
	auto LoadLayer = [](const FString& Path) { return LoadObject<ULandscapeLayerInfoObject>(nullptr, *Path); };
	ULandscapeLayerInfoObject* LLeaves = LoadLayer(S.GrassLayer);
	ULandscapeLayerInfoObject* LMud = LoadLayer(S.DirtLayer);
	ULandscapeLayerInfoObject* LPath = LoadLayer(S.PathLayer);
	ULandscapeLayerInfoObject* LRock = LoadLayer(S.RockLayer);
	TArray<FLandscapeImportLayerInfo> Layers;
	if (LLeaves && LMud && LPath && LRock)
	{
		FLandscapeImportLayerInfo G(LLeaves->GetLayerName()), Di(LMud->GetLayerName()), Pa(LPath->GetLayerName()), R(LRock->GetLayerName());
		G.LayerInfo = LLeaves; Di.LayerInfo = LMud; Pa.LayerInfo = LPath; R.LayerInfo = LRock;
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

				const float Rock = Smooth(34.f, 46.f, SlopeDeg);
				const float DRiver = FMath::Min(DistToLine(P, UpperRiver), DistToLine(P, LowerRiver));
				float Mud = FMath::Max(1.f - Smooth(RiverHalfWidth(P, S.Seed) + 2.f, RiverHalfWidth(P, S.Seed) + 12.f, DRiver),
					1.f - Smooth(110.f, 190.f, FVector2D::Distance(P, Moor)));
				Mud = FMath::Max(Mud, 0.6f * (1.f - Smooth(60.f, 100.f, FVector2D::Distance(P, Mushrooms))));
				Mud = FMath::Clamp(Mud + 0.3f * Fbm(P.X / 20.f, P.Y / 20.f, 2, S.Seed + 40) - 0.1f, 0.f, 1.f) * (1.f - Rock);
				// Nur noch die Wege; Stadtplatz und Lichtung sind Wiese (Thomas 01.12.: „alles grüne Wiese“)
				float Path = 1.f - Smooth(2.2f, 4.2f, RoadDist(P));
				// Stadt Lethwyn (Thomas 02.12.: „wie eine richtige Stadt, wo Häuser stehen keine Blumen“):
				// Stadtboden (r < 112 m) = Schicht „Erde“ (sieht grün aus, aber ohne Gras-/Blumenteppich), dazu Straßen:
				// Ringe bei 47 und 76 m, 8 Gassen zur Mitte bis 88 m (bei 90° nur bis vor das Gasthaus). Gleiche Formel in welt_gruenschleier_bauen.py.
				{
					const float R0 = P.Size();
					Mud = FMath::Max(Mud, 1.f - Smooth(108.f, 120.f, R0));
					float Street = FMath::Min(FMath::Abs(R0 - 47.f), FMath::Abs(R0 - 76.f));
					if (R0 > 8.f && R0 < 88.f)
					{
						for (int32 k = 0; k < 8; ++k)
						{
							const float A = FMath::DegreesToRadians(k * 45.f);
							if (k == 2 && R0 > 45.f) { continue; }   // Gasthaus
							const float Along = P.X * FMath::Cos(A) + P.Y * FMath::Sin(A);
							if (Along > 0.f)
							{
								Street = FMath::Min(Street, FMath::Abs(-P.X * FMath::Sin(A) + P.Y * FMath::Cos(A)));
							}
						}
					}
					if (R0 < 112.f)
					{
						Path = FMath::Max(Path, 1.f - Smooth(1.8f, 3.0f, Street));
					}
				}
				Path *= (1.f - Rock);
				Mud *= (1.f - Path);
				const float Leaves = FMath::Max(0.f, 1.f - Rock - Mud - Path);
				const float Sum = Rock + Mud + Path + Leaves;
				const auto Byte = [Sum](float V) { return (uint8)FMath::Clamp(FMath::RoundToInt(255.f * V / Sum), 0, 255); };
				R.LayerData[Idx] = Byte(Rock);
				Di.LayerData[Idx] = Byte(Mud);
				Pa.LayerData[Idx] = Byte(Path);
				G.LayerData[Idx] = (uint8)FMath::Clamp(255 - R.LayerData[Idx] - Di.LayerData[Idx] - Pa.LayerData[Idx], 0, 255);
			}
		}
		Layers = {G, Di, Pa, R};
		Note(TEXT("Bodenschichten: Laub, Walderde, Weg, Fels"));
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
	Landscape->SetActorLabel(TEXT("Gelaende_Gruenschleier"));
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
	Note(FString::Printf(TEXT("Lethwyn %.1f m, Lichtung %.1f m, oben am Wasserfall %.1f m, unten %.1f m, Moor %.1f m, Pass %.1f m"),
		GruenschleierHeight(0, 0, S.Seed), GruenschleierHeight(Clearing.X, Clearing.Y, S.Seed), GruenschleierHeight(300, 440, S.Seed),
		GruenschleierHeight(330, 340, S.Seed), GruenschleierHeight(Moor.X, Moor.Y, S.Seed), GruenschleierHeight(950, 100, S.Seed)));
	return FString::Join(Log, TEXT("\n"));
}

namespace Gruen
{
	AStaticMeshActor* Shape(UWorld* World, UStaticMesh* Mesh, UMaterialInterface* Mat, const FString& Label,
		const FVector& LocationM, const FRotator& Rot, const FVector& SizeM, bool bCollide)
	{
		AStaticMeshActor* A = World->SpawnActor<AStaticMeshActor>(LocationM * 100.f, Rot);
		A->SetActorLabel(Label);
		UStaticMeshComponent* C = A->GetStaticMeshComponent();
		C->SetStaticMesh(Mesh);
		C->SetMaterial(0, Mat);
		C->SetWorldScale3D(SizeM);
		C->SetCollisionEnabled(bCollide ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		return A;
	}
}

FString UPortalisWorldBuilder::BuildGruenschleierWater(const FString& WaterMaterialPath, const FString& FallMaterialPath, int32 Seed)
{
	using namespace Gruen;
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Water = LoadObject<UMaterialInterface>(nullptr, *WaterMaterialPath);
	UMaterialInterface* Fall = LoadObject<UMaterialInterface>(nullptr, *FallMaterialPath);
	if (!World || !Plane || !Cube || !Water)
	{
		return TEXT("FEHLER: Welt, Fläche oder Wasser-Material fehlt");
	}
	if (!Fall)
	{
		Fall = Water;
	}
	for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
	{
		if (It->GetActorLabel().StartsWith(TEXT("Wasser_")))
		{
			World->EditorDestroyActor(*It, true);
		}
	}
	// Oberer Lauf: Fläche nur nördlich der Kante; unterer Lauf und Moor: eine Fläche über dem Südosten
	Shape(World, Plane, Water, TEXT("Wasser_Fluss_oben"), FVector(300.f, 716.f, UpperLevel), FRotator::ZeroRotator, FVector(170.f, 620.f, 1.f), false);
	Shape(World, Plane, Water, TEXT("Wasser_Fluss_unten"), FVector(640.f, -170.f, LowerLevel), FRotator::ZeroRotator, FVector(760.f, 1150.f, 1.f), false);

	// Wasserfall: drei leicht versetzte, senkrechte Flächen mit fließendem Material, 16 m hoch
	const float Top = UpperLevel + 0.2f, Bottom = LowerLevel - 0.5f;
	for (int32 i = 0; i < 3; ++i)
	{
		const float Off = -1.5f + i * 1.5f;
		Shape(World, Cube, Fall, FString::Printf(TEXT("Wasser_Fall_%d"), i), FVector(Falls.X + Off * 0.6f, Falls.Y - 1.2f - i * 0.8f, (Top + Bottom) * 0.5f),
			FRotator(0.f, -14.f + i * 3.f, 0.f), FVector(13.f - i * 2.f, 0.3f, Top - Bottom), false);
	}
	// Gischt am Fuß: flache, helle Scheibe auf dem Becken
	Shape(World, Cube, Fall, TEXT("Wasser_Gischt"), FVector(Falls.X + 2.f, Falls.Y - 7.f, LowerLevel + 0.03f), FRotator(0.f, -14.f, 0.f), FVector(13.f, 7.f, 0.1f), false);
	return FString::Printf(TEXT("Wasser angelegt: Fluss oben %.0f m, unten und Moor %.0f m, Wasserfall %.0f m hoch"), UpperLevel, LowerLevel, Top - Bottom);
}

FString UPortalisWorldBuilder::BuildGruenschleierForest(const TArray<FString>& TreeMeshes, int32 MaxTrees, int32 Seed)
{
	using namespace Gruen;
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!World)
	{
		return TEXT("FEHLER: keine Welt");
	}
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		if (It->GetActorLabel() == TEXT("Wald_Gruenschleier"))
		{
			World->EditorDestroyActor(*It, true);
		}
	}
	TArray<UStaticMesh*> Meshes;
	for (const FString& P : TreeMeshes)
	{
		if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *P))
		{
			Meshes.Add(M);
		}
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
	Forest->SetActorLabel(TEXT("Wald_Gruenschleier"));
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
	const float Spacing = 16.f;
	for (float Py = -990.f; Py < 990.f; Py += Spacing)
	{
		for (float Px = -990.f; Px < 990.f; Px += Spacing)
		{
			const FVector2D P(Px + Rng.FRandRange(-6.f, 6.f), Py + Rng.FRandRange(-6.f, 6.f));
			if (P.Size() < 175.f || FVector2D::Distance(P, Clearing) < 80.f || FVector2D::Distance(P, TraderGlade) < 55.f
				|| FVector2D::Distance(P, Mushrooms) < 70.f || FVector2D::Distance(P, GateHill) < 45.f || FVector2D::Distance(P, Falls) < 45.f)
			{
				continue;
			}
			if (RoadDist(P) < 9.f)
			{
				continue;
			}
			const float DRiver = FMath::Min(DistToLine(P, UpperRiver), DistToLine(P, LowerRiver));
			if (DRiver < RiverHalfWidth(P, Seed) + 9.f)
			{
				continue;
			}
			const float DMoor = FVector2D::Distance(P, Moor);
			if (DMoor < 150.f && Rng.FRand() < 0.85f)
			{
				continue;   // im Moor nur vereinzelte Bäume
			}
			const float Z = GruenschleierHeight(P.X, P.Y, Seed);
			const float Zx = GruenschleierHeight(P.X + 3.f, P.Y, Seed), Zy = GruenschleierHeight(P.X, P.Y + 3.f, Seed);
			const float Slope = FMath::RadiansToDegrees(FMath::Atan(FVector2D(Zx - Z, Zy - Z).Size() / 3.f));
			if (Slope > 30.f || Z < LowerLevel + 0.4f)
			{
				continue;
			}
			// Waldmaske: sehr dicht (≈ 60 %), mit kleinen natürlichen Lücken
			const float Mask = Fbm(P.X / 140.f, P.Y / 140.f, 3, Seed + 50) + 0.35f;
			if (Rng.FRand() > Smooth(0.f, 0.35f, Mask))
			{
				continue;
			}
			const int32 Kind = Rng.RandRange(0, Comps.Num() - 1);
			const float Scale = Rng.FRandRange(2.0f, 3.1f);   // Riesenbäume 30–50 m
			Candidates.Emplace(Kind, FTransform(FRotator(Rng.FRandRange(-2.f, 2.f), Rng.FRandRange(0.f, 360.f), Rng.FRandRange(-2.f, 2.f)),
				FVector(P.X * 100.f, P.Y * 100.f, Z * 100.f - 60.f), FVector(Scale)));
		}
	}
	for (int32 i = Candidates.Num() - 1; i > 0; --i)
	{
		Candidates.Swap(i, Rng.RandRange(0, i));
	}
	int32 Placed = 0;
	for (int32 i = 0; i < FMath::Min(MaxTrees, Candidates.Num()); ++i)
	{
		Comps[Candidates[i].Key]->AddInstance(Candidates[i].Value, true);
		++Placed;
	}
	Forest->MarkPackageDirty();
	return FString::Printf(TEXT("Riesenwald: %d Bäume von %d möglichen Plätzen, %d Arten"), Placed, Candidates.Num(), Comps.Num());
}
