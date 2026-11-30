// Feuer-Startgebiet „Der Glutkessel“ (Ezhari) – Gelände und Lava. Bauplan: docs/design/STARTGEBIETE.md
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

namespace Glut
{
	constexpr int32 QuadsPerSection = 127;
	constexpr int32 SectionsPerComponent = 2;
	constexpr float ZScale = 200.f;     // Höhenbereich ±512 m (Kraterrand bis über 400 m)
	constexpr float LavaLevel = 0.f;    // m – Lavaoberfläche; alles Begehbare liegt darüber

	const FVector2D LakeCenter(500.f, 450.f);
	constexpr float LakeRadius = 150.f;

	// Lavarinnen (Mittellinien in m), vom Lavasee nach Süden und Westen
	const TArray<FVector2D> SouthChannel = {{500, 330}, {520, 220}, {470, 60}, {440, -60}, {390, -250}, {330, -420}, {290, -560}, {250, -760}};
	const TArray<FVector2D> WestChannel = {{380, 500}, {200, 560}, {0, 520}, {-250, 430}, {-450, 380}, {-620, 360}, {-780, 340}};
	// Drei Basaltbrücken: dort bleibt die Rinne zu (natürlicher Steinbogen)
	const TArray<FVector2D> Bridges = {{440, -60}, {330, -420}, {-250, 430}};

	// Wege (Mittellinien in m)
	const TArray<TArray<FVector2D>> Roads = {
		{{0, -165}, {0, -300}, {-120, -430}, {-200, -550}},                      // Südrampe → Dampfquellen
		{{0, -300}, {180, -380}, {330, -420}, {450, -500}},                      // → Brücke → Obsidianbruch
		{{165, 0}, {300, -30}, {440, -60}, {600, -100}},                         // Ostrampe → Brücke → Schlackenfelder
		{{-60, -300}, {-300, -120}, {-450, 60}, {-550, 200}},                    // → Obsidianhain
		{{-550, 200}, {-420, 330}, {-250, 430}, {-330, 540}, {-450, 600}},       // → Brücke → Erloschene Pforte
		{{0, -300}, {10, -560}, {-10, -760}, {0, -950}},                         // → Pass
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

	/** Abstand zur nächsten Lavarinne (m) und halbe Rinnenbreite dort; Brücken zählen nicht als Rinne. */
	float ChannelDist(const FVector2D& P, float Seed, float& OutHalfWidth)
	{
		OutHalfWidth = 5.f + 2.5f * (1.f + Fbm(P.X / 90.f, P.Y / 90.f, 2, Seed + 9)); // 8–15 m breit
		float D = FMath::Min(DistToLine(P, SouthChannel), DistToLine(P, WestChannel));
		for (const FVector2D& B : Bridges)
		{
			if (FVector2D::Distance(P, B) < 9.f)
			{
				return TNumericLimits<float>::Max();
			}
		}
		return D;
	}

	float RimRadius(float Angle, float Seed)
	{
		return 900.f + 70.f * Fbm(FMath::Cos(Angle) * 2.f, FMath::Sin(Angle) * 2.f, 3, Seed + 4);
	}
}

float UPortalisWorldBuilder::GlutkesselHeight(float X, float Y, int32 SeedInt)
{
	using namespace Glut;
	const float Seed = (float)SeedInt;
	const FVector2D P(X, Y);
	const float D = P.Size();
	const float Angle = FMath::Atan2(Y, X);

	// 1) Kraterboden: Ascheebene, leicht wellig, erstarrte Lavaströme als flache Rücken (2–6 m)
	float Z = 3.f + 1.5f * Fbm(X / 120.f, Y / 120.f, 3, Seed);
	const float Flow = 1.f - FMath::Abs(Fbm(X / 260.f, Y / 260.f, 3, Seed + 3)) * 7.f;
	Z += 4.5f * FMath::Max(0.f, Flow) * Smooth(180.f, 260.f, D);
	Z += 22.f * Smooth(300.f, 760.f, D);  // zum Kraterrand hin bis ~25 m ansteigend

	// 2) Basaltplateau Asharra: drei Terrassen à 10 m, Rampen nach Süden und Osten
	const float Base = 3.f;
	if (D < 175.f)
	{
		float Terr = Base + 10.f * (1.f - Smooth(147.f, 153.f, D)) + 10.f * (1.f - Smooth(97.f, 103.f, D)) + 10.f * (1.f - Smooth(47.f, 53.f, D));
		Terr = FMath::Lerp(Terr, Z, Smooth(153.f, 175.f, D));
		// Rampen: 10 m breit, von der obersten Terrasse bis auf den Boden
		auto Ramp = [&](float Across, float Along)
		{
			if (Along > 30.f && FMath::Abs(Across) < 9.f)
			{
				const float RampZ = FMath::Lerp(Base + 30.f, Z, Smooth(40.f, 172.f, Along));
				const float W = 1.f - Smooth(5.f, 9.f, FMath::Abs(Across));
				Terr = FMath::Lerp(Terr, RampZ, W);
			}
		};
		Ramp(X, -Y);  // Süden
		Ramp(Y, X);   // Osten
		Z = Terr;
	}

	// 3) Schlackenkegel (30°, oben abgeflacht)
	auto Cone = [&](const FVector2D& C, float H)
	{
		const float R = FVector2D::Distance(P, C);
		const float Slope = FMath::Tan(FMath::DegreesToRadians(30.f));
		const float ConeZ = FMath::Min(H, H + 20.f * Slope - R * Slope) + 1.5f * Fbm(X / 30.f, Y / 30.f, 2, Seed + 6);
		Z = FMath::Max(Z, ConeZ);
	};
	Cone(FVector2D(-500.f, 650.f), 80.f);  // mit der Erloschenen Pforte oben
	Cone(FVector2D(650.f, 250.f), 62.f);

	// 4) Kraterwand: steil (50–70°), im Norden am höchsten, oben gezackt
	const float Rim = RimRadius(Angle, Seed);
	const float North = FMath::Clamp((Y / FMath::Max(D, 1.f) + 1.f) * 0.5f, 0.f, 1.f);
	const float RimH = 250.f + 150.f * North + 30.f * Fbm(X / 60.f, Y / 60.f, 4, Seed + 7);
	const float WallT = Smooth(Rim - 180.f, Rim, D);
	Z = FMath::Lerp(Z, RimH, FMath::Pow(WallT, 1.25f));
	if (D > Rim)
	{
		Z = RimH - (D - Rim) * 0.35f + 12.f * Fbm(X / 80.f, Y / 80.f, 3, Seed + 8);
	}

	// 5) Pass im Süden: Schlucht mit Sattel auf 180 m (endet vorerst am Felssturz)
	{
		const float CenterX = 18.f * FMath::Sin(Y / 55.f);
		const float Across = FMath::Abs(X - CenterX);
		if (Y < -680.f && Across < 70.f)
		{
			const float PassZ = FMath::Lerp(28.f, 180.f, Smooth(-700.f, -1000.f, Y)) + 1.f * Fbm(X / 20.f, Y / 20.f, 2, Seed);
			const float W = 1.f - Smooth(14.f, 70.f, Across);
			Z = FMath::Lerp(Z, FMath::Min(Z, PassZ), W);
		}
	}

	// 6) Lavasee: Senke, Ufer aus Basaltstufen (1,5 m)
	{
		const float R = FVector2D::Distance(P, LakeCenter);
		if (R < LakeRadius)
		{
			Z = FMath::Min(Z, LavaLevel - 1.f - 9.f * (1.f - FMath::Square(R / LakeRadius)));
		}
		else if (R < LakeRadius + 28.f)
		{
			const float Steps = FMath::FloorToFloat((R - LakeRadius) / 5.f) * 1.5f;
			Z = FMath::Min(Z, LavaLevel + 0.6f + Steps);
		}
	}

	// 7) Lavarinnen: 2–4 m eingeschnitten
	{
		float HalfW = 0.f;
		const float Dc = ChannelDist(P, Seed, HalfW);
		if (Dc < HalfW)
		{
			Z = FMath::Min(Z, LavaLevel - 1.5f - 1.5f * (1.f - Dc / HalfW));
		}
		else if (Dc < HalfW + 6.f)
		{
			Z = FMath::Min(Z, FMath::Lerp(LavaLevel + 0.8f, Z, Smooth(HalfW, HalfW + 6.f, Dc)));
		}
	}
	return Z;
}

float UPortalisWorldBuilder::GlutkesselRoadDistance(float X, float Y)
{
	return Glut::RoadDist(FVector2D(X, Y));
}

FString UPortalisWorldBuilder::BuildGlutkesselTerrain(const FPortalisTerrainSettings& S)
{
	using namespace Glut;
	TArray<FString> Log;
	auto Note = [&Log](const FString& Line) { UE_LOG(LogPortalis, Display, TEXT("[Glutkessel] %s"), *Line); Log.Add(Line); };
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
			const float Z = GlutkesselHeight(x - HalfM, y - HalfM, S.Seed);
			HeightM[y * Size + x] = Z;
			Heights[y * Size + x] = (uint16)FMath::Clamp(FMath::RoundToInt(32768.f + Z * 100.f * 128.f / ZScale), 0, 65535);
			MinZ = FMath::Min(MinZ, Z);
			MaxZ = FMath::Max(MaxZ, Z);
		}
	}
	Note(FString::Printf(TEXT("Höhen berechnet: %d x %d m, %.0f bis %.0f m"), Size, Size, MinZ, MaxZ));

	// Bodenschichten: Asche (Grund), rote Erde (an der Lava, um Asharra, Kegel), Weg, Basalt (steil, Kraterwand)
	auto LoadLayer = [](const FString& Path) { return LoadObject<ULandscapeLayerInfoObject>(nullptr, *Path); };
	ULandscapeLayerInfoObject* LAsh = LoadLayer(S.GrassLayer);
	ULandscapeLayerInfoObject* LRed = LoadLayer(S.DirtLayer);
	ULandscapeLayerInfoObject* LPath = LoadLayer(S.PathLayer);
	ULandscapeLayerInfoObject* LRock = LoadLayer(S.RockLayer);
	TArray<FLandscapeImportLayerInfo> Layers;
	if (LAsh && LRed && LPath && LRock)
	{
		FLandscapeImportLayerInfo G(LAsh->GetLayerName()), Di(LRed->GetLayerName()), Pa(LPath->GetLayerName()), R(LRock->GetLayerName());
		G.LayerInfo = LAsh; Di.LayerInfo = LRed; Pa.LayerInfo = LPath; R.LayerInfo = LRock;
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
				const float D = P.Size();

				const float Rock = FMath::Max(Smooth(30.f, 42.f, SlopeDeg), Smooth(RimRadius(FMath::Atan2(P.Y, P.X), S.Seed) - 160.f, RimRadius(FMath::Atan2(P.Y, P.X), S.Seed) - 100.f, D));
				float HalfW = 0.f;
				const float Dc = ChannelDist(P, S.Seed, HalfW);
				const float Dl = FVector2D::Distance(P, LakeCenter);
				float Red = FMath::Max3(1.f - Smooth(HalfW + 4.f, HalfW + 18.f, Dc), 1.f - Smooth(LakeRadius + 20.f, LakeRadius + 45.f, Dl),
					0.6f * Smooth(140.f, 160.f, D) * (1.f - Smooth(190.f, 230.f, D)));
				Red = FMath::Max(Red, 0.5f * (1.f - Smooth(120.f, 170.f, FMath::Min(FVector2D::Distance(P, FVector2D(-500, 650)), FVector2D::Distance(P, FVector2D(650, 250))))));
				Red *= (1.f - Rock);
				float Path = FMath::Max(1.f - Smooth(2.5f, 4.5f, Glut::RoadDist(P)), 1.f - Smooth(146.f, 152.f, D));  // Wege und ganz Asharra
				Path *= (1.f - Rock);
				Red *= (1.f - Path);
				const float Ash = FMath::Max(0.f, 1.f - Rock - Red - Path);
				const float Sum = Rock + Red + Path + Ash;
				const auto Byte = [Sum](float V) { return (uint8)FMath::Clamp(FMath::RoundToInt(255.f * V / Sum), 0, 255); };
				R.LayerData[Idx] = Byte(Rock);
				Di.LayerData[Idx] = Byte(Red);
				Pa.LayerData[Idx] = Byte(Path);
				G.LayerData[Idx] = (uint8)FMath::Clamp(255 - R.LayerData[Idx] - Di.LayerData[Idx] - Pa.LayerData[Idx], 0, 255);
			}
		}
		Layers = {G, Di, Pa, R};
		Note(TEXT("Bodenschichten: Asche, rote Erde, Weg, Basalt"));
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
	Landscape->SetActorLabel(TEXT("Gelaende_Glutkessel"));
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
	Note(FString::Printf(TEXT("Asharra oben: %.1f m, Lavasee bei (%.0f, %.0f), Lava auf %.1f m"), GlutkesselHeight(0, 0, S.Seed), LakeCenter.X, LakeCenter.Y, LavaLevel));
	return FString::Join(Log, TEXT("\n"));
}

FString UPortalisWorldBuilder::BuildGlutkesselLava(const FString& MaterialPath)
{
	using namespace Glut;
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, *MaterialPath);
	if (!World || !Plane || !Mat)
	{
		return TEXT("FEHLER: Welt, Fläche oder Lava-Material fehlt");
	}
	for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
	{
		if (It->GetActorLabel().StartsWith(TEXT("Lava_")))
		{
			World->EditorDestroyActor(*It, true);
		}
	}
	// Eine Fläche über den ganzen Kraterboden; sichtbar nur dort, wo das Gelände tiefer liegt (See, Rinnen)
	AStaticMeshActor* Lava = World->SpawnActor<AStaticMeshActor>(FVector(0, 0, LavaLevel * 100.f), FRotator::ZeroRotator);
	Lava->SetActorLabel(TEXT("Lava_Flaeche"));
	UStaticMeshComponent* C = Lava->GetStaticMeshComponent();
	C->SetStaticMesh(Plane);
	C->SetMaterial(0, Mat);
	C->SetWorldScale3D(FVector(1700.f, 1700.f, 1.f));   // 1,7 × 1,7 km
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(false);
	return TEXT("Lava angelegt: eine Fläche 1,7 × 1,7 km auf 0 m");
}
