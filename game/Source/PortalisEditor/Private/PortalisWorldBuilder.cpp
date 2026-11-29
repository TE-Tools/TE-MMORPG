#include "PortalisWorldBuilder.h"
#include "PortalisLog.h"

#include "Editor.h"
#include "EngineUtils.h"
#include "Landscape.h"
#include "LandscapeInfo.h"
#include "LandscapeLayerInfoObject.h"
#include "LandscapeProxy.h"
#include "Materials/MaterialInterface.h"
#include "Math/UnrealMathUtility.h"
#include "WaterBodyComponent.h"
#include "WaterBodyLakeActor.h"
#include "WaterBodyRiverActor.h"
#include "WaterSplineComponent.h"
#include "WaterSplineMetadata.h"
#include "WaterZoneActor.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace
{
	constexpr int32 QuadsPerSection = 127;
	constexpr int32 SectionsPerComponent = 2;
	constexpr float CmPerQuad = 100.f;   // 1 m Raster
	constexpr float ZScale = 100.f;      // Höhenbereich ±256 m

	float Smooth(float A, float B, float X)
	{
		const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	/** Mehrere Rauschlagen übereinander (fraktales Rauschen), Ergebnis grob in [-1, 1]. */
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

	uint16 ToHeight(float Meters)
	{
		const float Cm = Meters * 100.f;
		return (uint16)FMath::Clamp(FMath::RoundToInt(32768.f + Cm * 128.f / ZScale), 0, 65535);
	}

	UWorld* EditorWorld()
	{
		return GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	}
}

float UPortalisWorldBuilder::RiverCenterX(const FPortalisTerrainSettings& S, float Y)
{
	return S.RiverOffsetX + 55.f * FMath::Sin(Y / 170.f) + 22.f * FMath::Sin(Y / 61.f + 1.3f);
}

float UPortalisWorldBuilder::GetTerrainHeight(float XCm, float YCm)
{
	UWorld* World = EditorWorld();
	if (!World)
	{
		return -1e9f;
	}
	for (TActorIterator<ALandscapeProxy> It(World); It; ++It)
	{
		if (TOptional<float> H = It->GetHeightAtLocation(FVector(XCm, YCm, 0.0)))
		{
			return H.GetValue();
		}
	}
	return -1e9f;
}

FString UPortalisWorldBuilder::BuildFalkenrastTerrain(const FPortalisTerrainSettings& S)
{
	TArray<FString> Log;
	auto Note = [&Log](const FString& Line) { UE_LOG(LogPortalis, Display, TEXT("[Gelaende] %s"), *Line); Log.Add(Line); };

	UWorld* World = EditorWorld();
	if (!World)
	{
		return TEXT("FEHLER: keine Editor-Welt");
	}

	// 1) Alten Dorfboden vermessen (1-m-Raster), damit Häuser nach dem Tausch nicht schweben
	ALandscapeProxy* Old = nullptr;
	for (TActorIterator<ALandscapeProxy> It(World); It; ++It)
	{
		Old = *It;
		break;
	}
	const float SampleRadius = S.VillageCoreRadius + S.VillageBlend;
	const int32 SampleN = FMath::CeilToInt(SampleRadius) * 2 + 1;
	TArray<float> OldHeights;            // Meter, Weltkoordinate Z
	TArray<bool> OldValid;
	OldHeights.SetNumZeroed(SampleN * SampleN);
	OldValid.SetNumZeroed(SampleN * SampleN);
	int32 ValidCount = 0;
	if (Old)
	{
		for (int32 j = 0; j < SampleN; ++j)
		{
			for (int32 i = 0; i < SampleN; ++i)
			{
				const float X = S.VillageCenterCm.X + (i - SampleN / 2) * 100.f;
				const float Y = S.VillageCenterCm.Y + (j - SampleN / 2) * 100.f;
				if (TOptional<float> H = Old->GetHeightAtLocation(FVector(X, Y, 0.0)))
				{
					OldHeights[j * SampleN + i] = H.GetValue() / 100.f;
					OldValid[j * SampleN + i] = true;
					++ValidCount;
				}
			}
		}
		// Median der Bodenhöhe im Dorfkern; deutlich höhere Punkte sind Kulissenberge und werden verworfen
		TArray<float> Core;
		for (int32 k = 0; k < OldHeights.Num(); ++k)
		{
			if (OldValid[k]) { Core.Add(OldHeights[k]); }
		}
		Core.Sort();
		const float Median = Core.Num() ? Core[Core.Num() / 2] : 0.f;
		int32 Dropped = 0;
		for (int32 k = 0; k < OldHeights.Num(); ++k)
		{
			if (OldValid[k] && OldHeights[k] > Median + 2.5f) { OldValid[k] = false; --ValidCount; ++Dropped; }
		}
		Note(FString::Printf(TEXT("Alter Dorfboden vermessen: %d Punkte, Median %.1f m, %d Kulissenpunkte verworfen"), ValidCount, Median, Dropped));
		World->EditorDestroyActor(Old, true);
		Note(TEXT("Altes Gelände entfernt"));
	}
	else
	{
		Note(TEXT("Kein altes Gelände gefunden"));
	}

	// 2) Höhen berechnen
	const int32 QuadsPerComponent = QuadsPerSection * SectionsPerComponent;
	const int32 Size = S.ComponentsPerSide * QuadsPerComponent + 1;
	const float HalfM = (Size - 1) * 0.5f;    // Meter von der Mitte zum Rand
	TArray<uint16> Heights;
	TArray<float> HeightM;
	Heights.SetNumUninitialized(Size * Size);
	HeightM.SetNumUninitialized(Size * Size);

	for (int32 y = 0; y < Size; ++y)
	{
		for (int32 x = 0; x < Size; ++x)
		{
			const float Px = x - HalfM;   // Meter relativ zur Dorfmitte
			const float Py = y - HalfM;
			const float D = FMath::Sqrt(Px * Px + Py * Py);

			// Grundform: sanfte Wellen nahe am Dorf, Hügel weiter draußen
			const float Gentle = 2.5f * Fbm(Px / 140.f, Py / 140.f, 3, S.Seed);
			const float Rolling = 9.f * Fbm(Px / 210.f, Py / 210.f, 4, S.Seed + 5) * Smooth(70.f, 200.f, D);
			const float HillNoise = FMath::Max(0.f, Fbm(Px / 330.f, Py / 330.f, 5, S.Seed + 1) + 0.15f);
			const float Hills = S.HillHeight * HillNoise * HillNoise * 2.2f * Smooth(110.f, 450.f, D);
			float Z = Gentle + Rolling + Hills;

			// Randberge: natürliche Grenze des Gebiets
			const float Edge = FMath::Min(HalfM - FMath::Abs(Px), HalfM - FMath::Abs(Py));
			const float Ridge = 1.f - Smooth(0.f, 330.f, Edge);
			Z += S.MountainHeight * Ridge * Ridge * (0.65f + 0.35f * Fbm(Px / 120.f, Py / 120.f, 4, S.Seed + 2));

			// Flusstal von Nord nach Süd östlich des Dorfes
			const float Dr = FMath::Abs(Px - RiverCenterX(S, Py));
			const float HalfW = S.RiverWidth * 0.5f;
			const float Valley = 1.f - Smooth(HalfW, HalfW + 70.f, Dr);
			Z = FMath::Lerp(Z, S.RiverWaterLevel + 1.2f, Valley);
			if (Dr < HalfW)
			{
				const float T = Dr / HalfW;
				Z = FMath::Min(Z, S.RiverWaterLevel - S.RiverDepth * (1.f - T * T) + 0.4f);
			}

			// Seebecken
			const float Dl = FVector2D(Px - S.LakeOffset.X, Py - S.LakeOffset.Y).Size();
			const float Shore = 1.f - Smooth(S.LakeRadius, S.LakeRadius + 60.f, Dl);
			Z = FMath::Lerp(Z, S.LakeWaterLevel + 1.f, Shore);
			if (Dl < S.LakeRadius)
			{
				const float T = Dl / S.LakeRadius;
				Z = FMath::Min(Z, S.LakeWaterLevel - S.LakeDepth * (1.f - T * T) + 0.3f);
			}

			// Dorfboden übernehmen
			if (D < SampleRadius && ValidCount > 0)
			{
				const int32 i = FMath::RoundToInt(Px) + SampleN / 2;
				const int32 j = FMath::RoundToInt(Py) + SampleN / 2;
				if (i >= 0 && j >= 0 && i < SampleN && j < SampleN && OldValid[j * SampleN + i])
				{
					const float W = 1.f - Smooth(S.VillageCoreRadius, SampleRadius, D);
					Z = FMath::Lerp(Z, OldHeights[j * SampleN + i], W);
				}
			}

			HeightM[y * Size + x] = Z;
			Heights[y * Size + x] = ToHeight(Z);
		}
	}
	// Übergang Dorf → Umgebung glätten (entfernt Reste alter Kulissenwände)
	{
		const int32 R = FMath::CeilToInt(SampleRadius + 8.f);
		const int32 Mid = (Size - 1) / 2;
		for (int32 Pass = 0; Pass < 3; ++Pass)
		{
			TArray<float> Copy = HeightM;
			for (int32 y = Mid - R; y <= Mid + R; ++y)
			{
				for (int32 x = Mid - R; x <= Mid + R; ++x)
				{
					const float D = FVector2D(x - Mid, y - Mid).Size();
					if (D < S.VillageCoreRadius - 12.f || D > SampleRadius + 8.f) { continue; }
					float Sum = 0.f; int32 Cnt = 0;
					for (int32 dy = -3; dy <= 3; ++dy)
						for (int32 dx = -3; dx <= 3; ++dx) { Sum += Copy[(y + dy) * Size + (x + dx)]; ++Cnt; }
					const float Avg = Sum / Cnt;
					// Spitzen kappen, sonst sanft mitteln
					HeightM[y * Size + x] = FMath::Min(Avg + 0.5f, FMath::Lerp(Copy[y * Size + x], Avg, 0.7f));
				}
			}
		}
		for (int32 k = 0; k < Heights.Num(); ++k) { Heights[k] = ToHeight(HeightM[k]); }
	}
	Note(FString::Printf(TEXT("Höhen berechnet: %d x %d Punkte (%.0f m Kantenlänge)"), Size, Size, (float)(Size - 1)));

	// 3) Bodenschichten: Fels an steilen Hängen, Erde an Ufern und im Dorf, sonst Gras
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
				const float Px = x - HalfM, Py = y - HalfM;
				const float D = FMath::Sqrt(Px * Px + Py * Py);
				const float Dr = FMath::Abs(Px - RiverCenterX(S, Py));
				const float Dl = FVector2D(Px - S.LakeOffset.X, Py - S.LakeOffset.Y).Size();

				float Rock = Smooth(28.f, 40.f, SlopeDeg);
				float Dirt = FMath::Max3(
					1.f - Smooth(S.RiverWidth * 0.5f, S.RiverWidth * 0.5f + 12.f, Dr),
					1.f - Smooth(S.LakeRadius, S.LakeRadius + 10.f, Dl),
					0.35f * (1.f - Smooth(S.VillageCoreRadius - 10.f, S.VillageCoreRadius + 20.f, D)));
				Dirt *= (1.f - Rock);
				// Weg vom Dorf nach Osten zum Fluss (spätere Brücke)
				const float RoadY = 8.f * FMath::Sin(Px / 60.f);
				float Path = (Px > 40.f && Px < RiverCenterX(S, 0.f) - S.RiverWidth * 0.5f) ? 1.f - Smooth(2.5f, 4.5f, FMath::Abs(Py - RoadY)) : 0.f;
				Path *= (1.f - Rock);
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
		Note(TEXT("Bodenschichten berechnet: Gras, Erde, Weg, Fels"));
	}
	else
	{
		Note(TEXT("WARNUNG: Bodenschichten nicht gefunden, Gelände ohne Schichten"));
	}

	// 4) Gelände anlegen (wie der Editor beim „Neues Gelände“)
	TMap<FGuid, TArray<uint16>> HeightData;
	HeightData.Add(FGuid(), MoveTemp(Heights));
	TMap<FGuid, TArray<FLandscapeImportLayerInfo>> LayerData;
	LayerData.Add(FGuid(), Layers);

	const FVector Location(S.VillageCenterCm.X - HalfM * CmPerQuad, S.VillageCenterCm.Y - HalfM * CmPerQuad, 0.0);
	ALandscape* Landscape = World->SpawnActor<ALandscape>(Location, FRotator::ZeroRotator);
	Landscape->LandscapeMaterial = LoadObject<UMaterialInterface>(nullptr, *S.MaterialPath);
	Landscape->SetActorRelativeScale3D(FVector(CmPerQuad, CmPerQuad, ZScale));
	Landscape->StaticLightingLOD = FMath::DivideAndRoundUp(FMath::CeilLogTwo((Size * Size) / (2048 * 2048) + 1), (uint32)2);
	Landscape->Import(FGuid::NewGuid(), 0, 0, Size - 1, Size - 1, SectionsPerComponent, QuadsPerSection, HeightData, TEXT(""),
		LayerData, ELandscapeImportAlphamapType::Additive, TArrayView<const FLandscapeLayer>());
	Landscape->SetActorLabel(TEXT("Gelaende_Falkenrast"));

	ULandscapeInfo* Info = Landscape->GetLandscapeInfo();
	if (Info)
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
	Note(FString::Printf(TEXT("Gelände angelegt: %s, Ursprung %s"), *Landscape->GetName(), *Location.ToCompactString()));
	Note(FString::Printf(TEXT("Fluss: Mitte bei x=%.0f m, Wasser %.1f m; See bei (%.0f, %.0f) m, Wasser %.1f m"),
		RiverCenterX(S, 0.f), S.RiverWaterLevel, S.LakeOffset.X, S.LakeOffset.Y, S.LakeWaterLevel));
	return FString::Join(Log, TEXT("\n"));
}

FString UPortalisWorldBuilder::BuildFalkenrastWater(const FPortalisTerrainSettings& S)
{
	TArray<FString> Log;
	auto Note = [&Log](const FString& Line) { UE_LOG(LogPortalis, Display, TEXT("[Wasser] %s"), *Line); Log.Add(Line); };
	UWorld* World = EditorWorld();
	if (!World)
	{
		return TEXT("FEHLER: keine Editor-Welt");
	}

	// Vorhandenes Wasser entfernen, damit das Skript wiederholbar ist
	for (TActorIterator<AWaterBody> It(World); It; ++It) { World->EditorDestroyActor(*It, true); }
	for (TActorIterator<AWaterZone> It(World); It; ++It) { World->EditorDestroyActor(*It, true); }

	const int32 Size = S.ComponentsPerSide * QuadsPerSection * SectionsPerComponent + 1;
	const float HalfM = (Size - 1) * 0.5f;
	const FVector2D C = S.VillageCenterCm;

	// Wasserzone über das ganze Gebiet (nötig, damit Wasser gezeichnet wird)
	AWaterZone* Zone = World->SpawnActor<AWaterZone>(FVector(C.X, C.Y, 0.0), FRotator::ZeroRotator);
	Zone->SetZoneExtent(FVector2D(2.f * HalfM * 100.f, 2.f * HalfM * 100.f));
	Zone->SetActorLabel(TEXT("Wasserzone_Falkenrast"));

	// Das Flussbett ist schon im Gelände ausgeformt; das Wasser soll das Gelände nicht verändern.
	// Wichtig: schon in der Vorlage (CDO) abschalten, sonst legt der Water-Editor beim Erscheinen
	// automatisch einen Geländepinsel an und öffnet dafür ein Fenster (stürzt ohne Oberfläche ab).
	FBoolProperty* AffectsProp = FindFProperty<FBoolProperty>(UWaterBodyComponent::StaticClass(), TEXT("bAffectsLandscape"));
	auto NoLandscapeCarving = [AffectsProp](AWaterBody* Body)
	{
		if (AffectsProp && Body && Body->GetWaterBodyComponent())
		{
			AffectsProp->SetPropertyValue_InContainer(Body->GetWaterBodyComponent(), false);
		}
	};
	NoLandscapeCarving(GetMutableDefault<AWaterBodyRiver>());
	NoLandscapeCarving(GetMutableDefault<AWaterBodyLake>());

	// Fluss: Spline entlang der Flussmitte, von Rand zu Rand
	AWaterBodyRiver* River = World->SpawnActor<AWaterBodyRiver>(FVector(C.X, C.Y, S.RiverWaterLevel * 100.f), FRotator::ZeroRotator);
	River->SetActorLabel(TEXT("Fluss_Falkenrast"));
	NoLandscapeCarving(River);
	UWaterSplineComponent* RS = River->GetWaterSpline();
	UWaterSplineMetadata* RM = River->GetWaterSplineMetadata();
	RS->ClearSplinePoints(false);
	if (RM) { RM->RiverWidth.Points.Reset(); RM->Depth.Points.Reset(); RM->WaterVelocityScalar.Points.Reset(); RM->AudioIntensity.Points.Reset(); }
	int32 Index = 0;
	for (float Y = -HalfM + 5.f; Y <= HalfM - 5.f; Y += 40.f, ++Index)
	{
		const FVector P(C.X + UPortalisWorldBuilder::RiverCenterX(S, Y) * 100.f, C.Y + Y * 100.f, S.RiverWaterLevel * 100.f);
		RS->AddSplinePoint(P, ESplineCoordinateSpace::World, false);
		if (RM)
		{
			RM->RiverWidth.Points.Add(FInterpCurvePoint<float>(Index, (S.RiverWidth - 4.f) * 100.f));
			RM->Depth.Points.Add(FInterpCurvePoint<float>(Index, S.RiverDepth * 100.f));
			RM->WaterVelocityScalar.Points.Add(FInterpCurvePoint<float>(Index, 120.f));
			RM->AudioIntensity.Points.Add(FInterpCurvePoint<float>(Index, 1.f));
		}
	}
	RS->UpdateSpline();
	River->PostEditChange();
	Note(FString::Printf(TEXT("Fluss angelegt: %d Punkte, Breite %.0f m, Wasser %.1f m"), Index, S.RiverWidth - 4.f, S.RiverWaterLevel));

	// See: geschlossene Spline am Ufer
	const FVector LakeCenter(C.X + S.LakeOffset.X * 100.f, C.Y + S.LakeOffset.Y * 100.f, S.LakeWaterLevel * 100.f);
	AWaterBodyLake* Lake = World->SpawnActor<AWaterBodyLake>(LakeCenter, FRotator::ZeroRotator);
	Lake->SetActorLabel(TEXT("See_Falkenrast"));
	NoLandscapeCarving(Lake);
	UWaterSplineComponent* LS = Lake->GetWaterSpline();
	LS->ClearSplinePoints(false);
	const int32 N = 16;
	for (int32 i = 0; i < N; ++i)
	{
		const float A = 2.f * PI * i / N;
		const float R = (S.LakeRadius + 6.f) * (1.f + 0.06f * FMath::Sin(3.f * A));  // leicht unregelmäßiges Ufer
		LS->AddSplinePoint(LakeCenter + FVector(FMath::Cos(A) * R * 100.f, FMath::Sin(A) * R * 100.f, 0.0), ESplineCoordinateSpace::World, false);
	}
	LS->SetClosedLoop(true, false);
	LS->UpdateSpline();
	Lake->PostEditChange();
	Note(FString::Printf(TEXT("See angelegt: Radius %.0f m, Wasser %.1f m"), S.LakeRadius, S.LakeWaterLevel));

	return FString::Join(Log, TEXT("\n"));
}

FString UPortalisWorldBuilder::BuildFalkenrastForest(const FPortalisTerrainSettings& S, const TArray<FString>& TreeMeshes, int32 MaxTrees)
{
	TArray<FString> Log;
	auto Note = [&Log](const FString& Line) { UE_LOG(LogPortalis, Display, TEXT("[Wald] %s"), *Line); Log.Add(Line); };
	UWorld* World = EditorWorld();
	ALandscapeProxy* Land = nullptr;
	for (TActorIterator<ALandscapeProxy> It(World); It; ++It) { Land = *It; break; }
	if (!World || !Land)
	{
		return TEXT("FEHLER: keine Welt oder kein Gelände");
	}

	// Vorherigen Wald entfernen (wiederholbar)
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		if (It->GetActorLabel() == TEXT("Wald_Falkenrast")) { World->EditorDestroyActor(*It, true); }
	}

	TArray<UStaticMesh*> Meshes;
	for (const FString& P : TreeMeshes)
	{
		if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, *P)) { Meshes.Add(M); }
	}
	if (Meshes.Num() == 0)
	{
		return TEXT("FEHLER: keine Baummodelle gefunden");
	}

	AActor* Forest = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform(FVector(S.VillageCenterCm.X, S.VillageCenterCm.Y, 0.0)));
	USceneComponent* Root = NewObject<USceneComponent>(Forest, TEXT("Wurzel"));
	Forest->SetRootComponent(Root);
	Forest->AddInstanceComponent(Root);
	Root->RegisterComponent();
	Forest->SetActorLabel(TEXT("Wald_Falkenrast"));

	TArray<UHierarchicalInstancedStaticMeshComponent*> Comps;
	for (UStaticMesh* M : Meshes)
	{
		UHierarchicalInstancedStaticMeshComponent* H = NewObject<UHierarchicalInstancedStaticMeshComponent>(Forest, *FString::Printf(TEXT("Baeume_%s"), *M->GetName()));
		H->SetStaticMesh(M);
		H->SetMobility(EComponentMobility::Static);
		H->SetupAttachment(Root);
		H->InstanceEndCullDistance = 220000;  // 2,2 km: Wald an fernen Hängen bleibt sichtbar
		H->InstanceStartCullDistance = 200000;
		H->SetCollisionProfileName(TEXT("BlockAll"));
		Forest->AddInstanceComponent(H);
		H->RegisterComponent();
		Comps.Add(H);
	}

	const int32 Size = S.ComponentsPerSide * QuadsPerSection * SectionsPerComponent + 1;
	const float HalfM = (Size - 1) * 0.5f;
	FRandomStream Rng(S.Seed + 99);
	int32 Placed = 0, Tries = 0;
	const float Spacing = 7.f;   // Rastermaß in m, mit Zufallsversatz
	TArray<TPair<int32, FTransform>> Candidates;  // erst alle Kandidaten sammeln, dann gleichmäßig auswählen
	for (float Py = -HalfM + 20.f; Py < HalfM - 20.f; Py += Spacing)
	{
		for (float Px = -HalfM + 20.f; Px < HalfM - 20.f; Px += Spacing)
		{
			++Tries;
			const float X = Px + Rng.FRandRange(-3.f, 3.f);
			const float Y = Py + Rng.FRandRange(-3.f, 3.f);
			const float D = FMath::Sqrt(X * X + Y * Y);
			if (D < 85.f) { continue; }                                                     // Dorf frei lassen
			if (FMath::Abs(X - RiverCenterX(S, Y)) < S.RiverWidth * 0.5f + 10.f) { continue; } // Fluss
			if (FVector2D(X - S.LakeOffset.X, Y - S.LakeOffset.Y).Size() < S.LakeRadius + 12.f) { continue; } // See
			if (X > 40.f && X < RiverCenterX(S, 0.f) && FMath::Abs(Y - 8.f * FMath::Sin(X / 60.f)) < 8.f) { continue; } // Weg

			// Waldmaske: große Waldgebiete + Lichtungen; im Nordwesten der dichte Graufichtenwald
			float Mask = Fbm(X / 260.f, Y / 260.f, 4, S.Seed + 11) + 0.15f;
			Mask += 0.45f * Smooth(200.f, -400.f, X + Y);          // Nordwesten dichter
			Mask -= 0.35f * (1.f - Smooth(85.f, 180.f, D));        // rund ums Dorf lichter
			if (Rng.FRand() > Smooth(0.05f, 0.45f, Mask)) { continue; }

			const FVector Probe(S.VillageCenterCm.X + X * 100.f, S.VillageCenterCm.Y + Y * 100.f, 0.0);
			TOptional<float> H = Land->GetHeightAtLocation(Probe);
			if (!H.IsSet()) { continue; }
			const float Z = H.GetValue();
			if (Z / 100.f > S.MountainHeight * 0.55f) { continue; }   // Gipfel frei
			// Hangneigung grob über Nachbarpunkte
			TOptional<float> Hx = Land->GetHeightAtLocation(Probe + FVector(300, 0, 0));
			TOptional<float> Hy = Land->GetHeightAtLocation(Probe + FVector(0, 300, 0));
			if (Hx.IsSet() && Hy.IsSet())
			{
				const float Slope = FMath::RadiansToDegrees(FMath::Atan(FVector2D(Hx.GetValue() - Z, Hy.GetValue() - Z).Size() / 300.f));
				if (Slope > 27.f) { continue; }
			}

			const int32 Kind = Rng.RandRange(0, Comps.Num() - 1);
			const float Scale = Rng.FRandRange(0.8f, 1.35f);
			const FTransform T(FRotator(Rng.FRandRange(-3.f, 3.f), Rng.FRandRange(0.f, 360.f), Rng.FRandRange(-3.f, 3.f)),
				FVector(Probe.X, Probe.Y, Z - 30.f), FVector(Scale));
			Candidates.Emplace(Kind, T);
		}
	}
	// Gleichmäßig über das ganze Gebiet auswählen (zufällige Reihenfolge, dann die ersten MaxTrees)
	for (int32 i = Candidates.Num() - 1; i > 0; --i) { Candidates.Swap(i, Rng.RandRange(0, i)); }
	for (int32 i = 0; i < FMath::Min(MaxTrees, Candidates.Num()); ++i)
	{
		Comps[Candidates[i].Key]->AddInstance(Candidates[i].Value, /*bWorldSpace*/ true);
		++Placed;
	}
	Forest->MarkPackageDirty();
	Note(FString::Printf(TEXT("Bäume gepflanzt: %d von %d möglichen Plätzen (%d Rasterpunkte, %d Arten)"), Placed, Candidates.Num(), Tries, Comps.Num()));
	return FString::Join(Log, TEXT("\n"));
}
