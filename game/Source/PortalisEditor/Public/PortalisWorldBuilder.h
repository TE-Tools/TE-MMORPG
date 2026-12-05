#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PortalisWorldBuilder.generated.h"

/** Einstellungen für das große Gelände um Falkenrast. Längen in Metern, wenn nicht anders angegeben. */
USTRUCT(BlueprintType)
struct FPortalisTerrainSettings
{
	GENERATED_BODY()

	/** Mitte des Dorfes in Weltkoordinaten (cm). Das Gelände wird darum zentriert. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector2D VillageCenterCm = FVector2D(2330, 2830);
	/** Bis zu diesem Abstand wird die alte Bodenhöhe des Dorfes übernommen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float VillageCoreRadius = 62.f;
	/** Übergangszone zwischen Dorfboden und neuem Gelände. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float VillageBlend = 45.f;
	/** Anzahl Komponenten je Seite (je 254 m) → 8 ergibt rund 2 km. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 ComponentsPerSide = 8;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Seed = 1207;
	/** Höhe der Hügel weiter draußen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HillHeight = 75.f;
	/** Höhe der Randberge (natürliche Grenze des Gebiets). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MountainHeight = 170.f;
	/** Fluss: Abstand östlich der Dorfmitte, Breite, Tiefe, Wasserhöhe. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RiverOffsetX = 260.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RiverWidth = 26.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RiverDepth = 3.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RiverWaterLevel = -2.5f;
	/** See: Mitte relativ zum Dorf, Radius, Tiefe, Wasserhöhe. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector2D LakeOffset = FVector2D(-380, -330);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LakeRadius = 130.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LakeDepth = 7.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LakeWaterLevel = -1.5f;
	/** Bodenmaterial mit den Schichten Gras, Erde, Weg, Fels. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString MaterialPath = TEXT("/Game/ElderboomVillage/Materials/M_LAndscapepaint.M_LAndscapepaint");
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString GrassLayer = TEXT("/Game/ElderboomVillage/Landscape/LI_Grass.LI_Grass");
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString DirtLayer = TEXT("/Game/ElderboomVillage/Landscape/LI_Dirt.LI_Dirt");
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString PathLayer = TEXT("/Game/ElderboomVillage/Landscape/LI_Path.LI_Path");
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString RockLayer = TEXT("/Game/ElderboomVillage/Landscape/LI_Rock.LI_Rock");
};

/**
 * Baut die Welt per Skript (die KI kann im Editor nicht klicken).
 * Aufruf aus Python: unreal.PortalisWorldBuilder.build_falkenrast_terrain(unreal.PortalisTerrainSettings())
 */
UCLASS()
class PORTALISEDITOR_API UPortalisWorldBuilder : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Ersetzt das kleine Gelände der geöffneten Karte durch ein großes Gelände mit Hügeln, Randbergen,
	 * Flusstal und Seebecken. Der Boden unter dem Dorf wird übernommen. Gibt ein Protokoll zurück.
	 */
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static FString BuildFalkenrastTerrain(const FPortalisTerrainSettings& Settings);

	/** Höhe des Geländes an einer Stelle (Weltkoordinaten in cm), sonst sehr kleiner Wert. */
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static float GetTerrainHeight(float XCm, float YCm);

	/** Legt Fluss und See als echtes Wasser (Water-Plugin) passend zum Gelände an. */
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static FString BuildFalkenrastWater(const FPortalisTerrainSettings& Settings);

	/** Pflanzt Wald (Graufichtenwald im Nordwesten, Waldstücke und Lichtungen) auf dem Gelände. */
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static FString BuildFalkenrastForest(const FPortalisTerrainSettings& Settings, const TArray<FString>& TreeMeshes, int32 MaxTrees = 20000);

	/**
	 * Feuer-Startgebiet „Der Glutkessel“ (docs/design/STARTGEBIETE.md): Vulkankrater 2 × 2 km um (0, 0),
	 * Basaltplateau Asharra mit drei Terrassen, Schlackenkegel, Lavasee, zwei Lavarinnen mit drei Übergängen, Pass im Süden.
	 * Koordinaten wie im Bauplan: x = Unreal-X (Osten), y = Unreal-Y (Norden), Meter. Ersetzt vorhandenes Gelände.
	 */
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static FString BuildGlutkesselTerrain(const FPortalisTerrainSettings& Settings);

	/** Lava als eine große leuchtende Fläche auf Lavahöhe; Senken im Gelände (See, Rinnen) liegen darunter. */
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static FString BuildGlutkesselLava(const FString& MaterialPath);

	/** Höhe des Glutkessel-Geländes in Metern an (x, y) in Metern – auch zum Platzieren von Gebäuden. */
	UFUNCTION(BlueprintPure, Category = "Portalis|Welt")
	static float GlutkesselHeight(float XMeters, float YMeters, int32 Seed = 1207);

	/** Abstand (m) zum nächsten Weg im Glutkessel – damit Felsen und Deko nicht auf Wegen landen. */
	UFUNCTION(BlueprintPure, Category = "Portalis|Welt")
	static float GlutkesselRoadDistance(float XMeters, float YMeters);

	/**
	 * Frost-Startgebiet „Der Frostkamm“ (docs/design/STARTGEBIETE.md, Aufgabe P2-14): Gletschertal 2 × 2 km um (0, 0),
	 * Gipfelkranz 500–700 m, Gletscherzunge mit Spaltenfeld, Eiswand und Terrassen von Velmhir, gefrorener See,
	 * Eisfall, Gletscherbach, heiße Quellen, Moränen, Pass im Süden. Koordinaten wie im Bauplan (m). Ersetzt vorhandenes Gelände.
	 */
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static FString BuildFrostkammTerrain(const FPortalisTerrainSettings& Settings);

	/** Eis (See, Eiswand, Gletscherstirn, Spalten, Eistürme, Eisfall) und Wasser (Bach, Quellen) als Grundformen mit eigenem Material. */
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static FString BuildFrostkammIce(const FString& IceMaterialPath, const FString& WaterMaterialPath, const FString& SpringMaterialPath, int32 Seed = 1207);

	/** Höhe des Frostkamm-Geländes in Metern an (x, y) in Metern – auch zum Platzieren von Gebäuden. */
	UFUNCTION(BlueprintPure, Category = "Portalis|Welt")
	static float FrostkammHeight(float XMeters, float YMeters, int32 Seed = 1207);

	/**
	 * Natur-Startgebiet „Der Grünschleier“ (docs/design/STARTGEBIETE.md, Aufgabe P2-15): Hügelland 2 × 2 km um Lethwyn (0, 0),
	 * Waldkamm im Norden, Steilstufe mit Wasserfall, Fluss mit zwei Furten, Moor, Lichtung, Pilzhain, Hügel der Pforte, Pass im Osten.
	 */
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static FString BuildGruenschleierTerrain(const FPortalisTerrainSettings& Settings);

	/** Fluss (oberer und unterer Lauf als je eine Fläche), Moortümpel, Wasserfall mit Gischt. */
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static FString BuildGruenschleierWater(const FString& WaterMaterialPath, const FString& FallMaterialPath, int32 Seed = 1207);

	/** Dichter Riesenwald (Bäume 30–50 m) als Instanzen, frei bleiben Lethwyn, Lichtungen, Wege, Fluss und Moor. */
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static FString BuildGruenschleierForest(const TArray<FString>& TreeMeshes, int32 MaxTrees = 9000, int32 Seed = 1207);

	// Die Hohe Mark (Akt I, St. 10–14, PC 2): Hügelland, Fluss Varn von Nord nach Süd, Brückenmarkt in der Mitte (PortalisHoheMark.cpp)
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static FString BuildHoheMarkTerrain(const FPortalisTerrainSettings& Settings);
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static FString BuildHoheMarkWater(const FString& WaterMaterialPath);
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static FString BuildHoheMarkForest(const TArray<FString>& TreeMeshes, int32 MaxTrees = 7000, int32 Seed = 1410);
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static float HoheMarkHeight(float XMeters, float YMeters, int32 Seed = 1410);
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static float HoheMarkRoadDistance(float XMeters, float YMeters);
	/** Mitte des Flusses Varn (x in m) auf Höhe y. */
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static float HoheMarkRiverX(float YMeters);

	// Die Gezeitenbucht (Wasser-Startgebiet der Nerai, St. 1–8, PC 2): Bucht mit Riffstadt Maelis, Steilküste, Delta (PortalisGezeitenbucht.cpp)
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static FString BuildGezeitenbuchtTerrain(const FPortalisTerrainSettings& Settings);
	/** Meer (eine große Fläche auf 0 m), Fluss oberhalb des Deltas und unsichtbare Grenze (Ring auf r = 600 m). */
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static FString BuildGezeitenbuchtWater(const FString& SeaMaterialPath, const FString& RiverMaterialPath, int32 Seed = 1505);
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static FString BuildGezeitenbuchtForest(const TArray<FString>& TreeMeshes, int32 MaxTrees = 1600, int32 Seed = 1505);
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static float GezeitenbuchtHeight(float XMeters, float YMeters, int32 Seed = 1505);
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static float GezeitenbuchtRoadDistance(float XMeters, float YMeters);
	/** Mitte des Flusses im Osten (x in m) auf Höhe y. */
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static float GezeitenbuchtRiverX(float YMeters);
	/** Küstenlinie: y (m) der Wasserkante bei x; nördlich davon ist Land. */
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static float GezeitenbuchtCoastY(float XMeters);

	/**
	 * Viele gleiche Bauteile (gleiches Modell + Material) als EINE Instanz-Gruppe in die Karte legen (PC 2, Bildrate in
	 * Lethwyn: vorher ~19 000 Einzelteile). Transforms in cm. CullDistance in cm (0 = immer sichtbar). Rückgabe: Kurzbericht.
	 */
	UFUNCTION(BlueprintCallable, Category = "Portalis|Welt")
	static FString SpawnInstancedParts(const FString& MeshPath, const FString& MaterialPath, const TArray<FTransform>& Transforms,
		bool bCollide, bool bShadow, const FString& Label, float CullDistance);

	/** Höhe des Grünschleier-Geländes in Metern an (x, y) in Metern. */
	UFUNCTION(BlueprintPure, Category = "Portalis|Welt")
	static float GruenschleierHeight(float XMeters, float YMeters, int32 Seed = 1207);

	/** Abstand (m) zum nächsten Weg im Grünschleier. */
	UFUNCTION(BlueprintPure, Category = "Portalis|Welt")
	static float GruenschleierRoadDistance(float XMeters, float YMeters);

	/** X-Position (m relativ zur Dorfmitte) der Flussmitte bei Y (m relativ zur Dorfmitte). */
	UFUNCTION(BlueprintPure, Category = "Portalis|Welt")
	static float RiverCenterX(const FPortalisTerrainSettings& Settings, float YMeters);
};
