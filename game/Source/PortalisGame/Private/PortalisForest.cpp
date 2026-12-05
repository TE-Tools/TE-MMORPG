#include "PortalisForest.h"
#include "PortalisCharacters.h"
#include "PortalisLog.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	TAutoConsoleVariable<bool> CVarForest(TEXT("portalis.Wald"), true,
		TEXT("Zusätzlicher Wald aus content-data/grafik/wald-<karte>.json (Thomas 05.12.) – gilt beim nächsten Kartenstart"));

	TSharedPtr<FJsonObject> ReadForest(const FString& Map)
	{
		FString Text;
		const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../content-data/grafik") / (TEXT("wald-") + Map.ToLower() + TEXT(".json")));
		if (!FFileHelper::LoadFileToString(Text, *File))
		{
			return nullptr;
		}
		TSharedPtr<FJsonObject> Obj;
		if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Obj) || !Obj.IsValid())
		{
			UE_LOG(LogPortalis, Warning, TEXT("[Wald] %s ist kein gültiges JSON"), *File);
			return nullptr;
		}
		return Obj;
	}

	double Num(const TSharedPtr<FJsonObject>& O, const TCHAR* Field, double Default)
	{
		double V = Default;
		if (O.IsValid())
		{
			O->TryGetNumberField(Field, V);
		}
		return V;
	}

	bool Flag(const TSharedPtr<FJsonObject>& O, const TCHAR* Field, bool Default)
	{
		bool V = Default;
		if (O.IsValid())
		{
			O->TryGetBoolField(Field, V);
		}
		return V;
	}

	/** [x, y] aus einem JSON-Feld (Meter). */
	bool Pair(const TSharedPtr<FJsonValue>& V, FVector2D& Out)
	{
		if (!V.IsValid() || V->Type != EJson::Array)
		{
			return false;
		}
		const TArray<TSharedPtr<FJsonValue>>& A = V->AsArray();
		double X = 0.0, Y = 0.0;
		if (A.Num() < 2 || !A[0].IsValid() || !A[1].IsValid() || !A[0]->TryGetNumber(X) || !A[1]->TryGetNumber(Y))
		{
			return false;
		}
		Out = FVector2D(X, Y);
		return true;
	}

	bool PairField(const TSharedPtr<FJsonObject>& O, const TCHAR* Field, FVector2D& Out)
	{
		TSharedPtr<FJsonValue> V;
		if (O.IsValid())
		{
			V = O->TryGetField(Field);
		}
		return Pair(V, Out);
	}

	/** Gebiet oder Sperrfläche in Metern: Kreis/Ring, Rechteck oder Linie (Weg, Fluss) mit Abstand. */
	struct FShape
	{
		enum class EKind : uint8 { Circle, Rect, Line };
		EKind Kind = EKind::Circle;
		FVector2D Center = FVector2D::ZeroVector;
		float Radius = 0.f;      // Kreis: Außenradius; Linie: Abstand zur Mittellinie
		float Inner = 0.f;       // Kreis: Innenradius (Ring)
		FVector2D Min = FVector2D::ZeroVector, Max = FVector2D::ZeroVector;
		TArray<FVector2D> Line;

		bool Parse(const TSharedPtr<FJsonObject>& O)
		{
			if (!O.IsValid())
			{
				return false;
			}
			const TArray<TSharedPtr<FJsonValue>>* Arr = nullptr;
			if (O->TryGetArrayField(TEXT("linie"), Arr) && Arr)
			{
				Kind = EKind::Line;
				for (const TSharedPtr<FJsonValue>& V : *Arr)
				{
					FVector2D P;
					if (Pair(V, P))
					{
						Line.Add(P);
					}
				}
				Radius = (float)Num(O, TEXT("radius"), 8.0);
				return Line.Num() >= 2;
			}
			if (O->TryGetArrayField(TEXT("rechteck"), Arr) && Arr && Arr->Num() >= 2)
			{
				FVector2D A, B;
				if (!Pair((*Arr)[0], A) || !Pair((*Arr)[1], B))
				{
					return false;
				}
				Kind = EKind::Rect;
				Min = FVector2D(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y));
				Max = FVector2D(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y));
				return true;
			}
			if (PairField(O, TEXT("mitte"), Center))
			{
				Kind = EKind::Circle;
				Radius = (float)Num(O, TEXT("radius"), 50.0);
				Inner = (float)Num(O, TEXT("innenRadius"), 0.0);
				return Radius > Inner;
			}
			return false;
		}

		static float DistToSegment(const FVector2D& P, const FVector2D& A, const FVector2D& B)
		{
			const FVector2D AB = B - A;
			const double Len2 = AB.SizeSquared();
			const double T = Len2 > 0.0 ? FMath::Clamp(FVector2D::DotProduct(P - A, AB) / Len2, 0.0, 1.0) : 0.0;
			return (float)FVector2D::Distance(P, A + AB * T);
		}

		bool Contains(const FVector2D& P) const
		{
			switch (Kind)
			{
			case EKind::Rect:
				return P.X >= Min.X && P.X <= Max.X && P.Y >= Min.Y && P.Y <= Max.Y;
			case EKind::Line:
				for (int32 i = 0; i + 1 < Line.Num(); ++i)
				{
					if (DistToSegment(P, Line[i], Line[i + 1]) <= Radius)
					{
						return true;
					}
				}
				return false;
			default:
			{
				const double D = FVector2D::Distance(P, Center);
				return D <= Radius && D >= Inner;
			}
			}
		}

		/** Fläche in Hektar (für die Dichte). */
		double Hectares() const
		{
			if (Kind == EKind::Rect)
			{
				return (Max.X - Min.X) * (Max.Y - Min.Y) / 10000.0;
			}
			if (Kind == EKind::Circle)
			{
				return PI * (FMath::Square((double)Radius) - FMath::Square((double)Inner)) / 10000.0;
			}
			return 0.0;
		}

		FVector2D RandomPoint(FRandomStream& Rng) const
		{
			if (Kind == EKind::Rect)
			{
				return FVector2D(Rng.FRandRange(Min.X, Max.X), Rng.FRandRange(Min.Y, Max.Y));
			}
			// Kreis/Ring: gleichmäßig über die Fläche
			const float A = Rng.FRandRange(0.f, 2.f * PI);
			const float R = FMath::Sqrt(FMath::Lerp(Inner * Inner, Radius * Radius, Rng.FRand()));
			return Center + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R;
		}
	};

	struct FSpecies
	{
		FString Id;
		UStaticMesh* Mesh = nullptr;
		float Weight = 1.f;
		FVector2f Scale = FVector2f(0.8f, 1.2f);
		FVector2f Height = FVector2f(1.f, 1.f);   // zusätzlicher Höhenfaktor (schlanke/gedrungene Bäume)
		float Tilt = 2.f;                          // Grad, zufällige Schräglage
		bool bYaw = true;
		bool bCollide = true;
		bool bShadow = true;
		TArray<FTransform> Transforms;
	};

	/** Raster für den Mindestabstand zwischen neuen Bäumen (Zellen zu 4 m). */
	struct FSpacingGrid
	{
		static constexpr float Cell = 4.f;
		TMap<FIntPoint, TArray<FVector2D>> Cells;

		static FIntPoint Key(const FVector2D& P) { return FIntPoint((int32)FMath::FloorToInt(P.X / Cell), (int32)FMath::FloorToInt(P.Y / Cell)); }

		bool IsFree(const FVector2D& P, float MinDist) const
		{
			if (MinDist <= 0.f)
			{
				return true;
			}
			const FIntPoint K = Key(P);
			const int32 R = FMath::CeilToInt(MinDist / Cell);
			const double Min2 = FMath::Square((double)MinDist);
			for (int32 y = K.Y - R; y <= K.Y + R; ++y)
			{
				for (int32 x = K.X - R; x <= K.X + R; ++x)
				{
					if (const TArray<FVector2D>* List = Cells.Find(FIntPoint(x, y)))
					{
						for (const FVector2D& Q : *List)
						{
							if (FVector2D::DistSquared(P, Q) < Min2)
							{
								return false;
							}
						}
					}
				}
			}
			return true;
		}

		void Add(const FVector2D& P) { Cells.FindOrAdd(Key(P)).Add(P); }
	};

	UClass* LandscapeClass()
	{
		static UClass* C = FindObject<UClass>(nullptr, TEXT("/Script/Landscape.LandscapeProxy"));   // ohne Modul-Abhängigkeit
		return C;
	}
}

bool UPortalisForestSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && !IsRunningDedicatedServer() && !PortalisCharacters::IsMenuWorld(World)
		&& Super::ShouldCreateSubsystem(Outer);
}

void UPortalisForestSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (!CVarForest.GetValueOnGameThread() || FParse::Param(FCommandLine::Get(), TEXT("PortalisWaldAus"))
		|| InWorld.GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const FString Map = UWorld::RemovePIEPrefix(InWorld.GetMapName());
	const TSharedPtr<FJsonObject> Json = ReadForest(Map);
	if (!Json.IsValid() || !Flag(Json, TEXT("aktiv"), true))
	{
		return;
	}
	const double T0 = FPlatformTime::Seconds();

	// --- Baumarten ---
	TArray<FSpecies> Species;
	const bool bShadowAll = Flag(Json, TEXT("schatten"), true);
	const TArray<TSharedPtr<FJsonValue>>* KindsJson = nullptr;
	if (Json->TryGetArrayField(TEXT("arten"), KindsJson) && KindsJson)
	{
		for (const TSharedPtr<FJsonValue>& V : *KindsJson)
		{
			TSharedPtr<FJsonObject> O;
			if (V.IsValid() && V->Type == EJson::Object)
			{
				O = V->AsObject();
			}
			FString Path;
			if (!O.IsValid() || !O->TryGetStringField(TEXT("mesh"), Path) || Path.IsEmpty())
			{
				continue;
			}
			if (!Path.Contains(TEXT(".")))
			{
				Path += TEXT(".") + FPaths::GetBaseFilename(Path);   // /Game/X/SM_Y → /Game/X/SM_Y.SM_Y
			}
			UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Path);
			if (!Mesh)
			{
				UE_LOG(LogPortalis, Warning, TEXT("[Wald] Modell fehlt: %s (Fab-Paket auf diesem Rechner?)"), *Path);
				continue;
			}
			FSpecies S;
			S.Mesh = Mesh;
			if (!O->TryGetStringField(TEXT("id"), S.Id))
			{
				S.Id = Mesh->GetName();
			}
			S.Weight = FMath::Max(0.f, (float)Num(O, TEXT("gewicht"), 1.0));
			FVector2D R;
			if (PairField(O, TEXT("skala"), R)) { S.Scale = FVector2f((float)R.X, (float)R.Y); }
			if (PairField(O, TEXT("hoehe"), R)) { S.Height = FVector2f((float)R.X, (float)R.Y); }
			S.Tilt = (float)Num(O, TEXT("neigung"), 2.0);
			S.bYaw = Flag(O, TEXT("drehen"), true);
			S.bCollide = Flag(O, TEXT("kollision"), true);
			S.bShadow = bShadowAll && Flag(O, TEXT("schatten"), true);
			if (S.Weight > 0.f)
			{
				Species.Add(MoveTemp(S));
			}
		}
	}
	if (Species.Num() == 0)
	{
		UE_LOG(LogPortalis, Warning, TEXT("[Wald] %s: keine Baummodelle geladen – kein Wald"), *Map);
		return;
	}

	// --- Sperrflächen (Wege, Plätze, Flüsse, Figuren) ---
	TArray<FShape> Excluded;
	const TArray<TSharedPtr<FJsonValue>>* ExJson = nullptr;
	if (Json->TryGetArrayField(TEXT("ausschluss"), ExJson) && ExJson)
	{
		for (const TSharedPtr<FJsonValue>& V : *ExJson)
		{
			FShape S;
			if (V.IsValid() && V->Type == EJson::Object && S.Parse(V->AsObject()))
			{
				Excluded.Add(MoveTemp(S));
			}
		}
	}

	// --- Gelände: Strahl von oben, nur echtes Gelände zählt ---
	TArray<AActor*> Landscapes;
	if (UClass* LC = LandscapeClass())
	{
		for (TActorIterator<AActor> It(&InWorld); It; ++It)
		{
			if (It->IsA(LC))
			{
				Landscapes.Add(*It);
			}
		}
	}
	if (Landscapes.Num() == 0)
	{
		UE_LOG(LogPortalis, Warning, TEXT("[Wald] %s: kein Gelände gefunden – kein Wald"), *Map);
		return;
	}
	const float WaterZ = (float)Num(Json, TEXT("wasserHoehe"), -1.0e6) * 100.f;   // cm; darunter keine Bäume
	const float MinNormalZ = (float)Num(Json, TEXT("minNormaleZ"), 0.8);           // Hangneigung: Normale.Z mindestens
	const float Sink = (float)Num(Json, TEXT("einsinken"), 30.0);                  // cm, Stamm steckt etwas im Boden
	// Nur feste Weltteile (Objektart „WorldStatic“): Gelände, Häuser, Mauern, Felsen, Wasser, Bäume der Karte.
	// Figuren und Monster zählen nicht – sonst hinge der Wald davon ab, wo gerade jemand steht.
	const FCollisionObjectQueryParams Statics(ECC_WorldStatic);
	FCollisionQueryParams TraceQ(SCENE_QUERY_STAT(PortalisForestGround), false);
	FCollisionQueryParams RoomQ(SCENE_QUERY_STAT(PortalisForestRoom), false);
	RoomQ.AddIgnoredActors(Landscapes);

	// Liefert den Bodenpunkt, wenn dort ein Baum stehen darf
	auto Ground = [&](const FVector2D& Meters, float Room, FVector& Out) -> bool
	{
		const FVector At(Meters.X * 100.0, Meters.Y * 100.0, 0.0);
		FHitResult Hit;
		if (!InWorld.LineTraceSingleByObjectType(Hit, At + FVector(0, 0, 60000.f), At - FVector(0, 0, 60000.f), Statics, TraceQ))
		{
			return false;
		}
		// Zuerst etwas anderes als Gelände getroffen (Dach, Mauer, Fels, Brücke, Wasser, Baum der Karte): kein Platz
		if (!Hit.GetActor() || !Landscapes.Contains(Hit.GetActor()))
		{
			return false;
		}
		if (Hit.ImpactNormal.Z < MinNormalZ || Hit.ImpactPoint.Z < WaterZ)
		{
			return false;
		}
		// Freiraum: keine Häuser, Zäune, Brunnen, Bäume der Karte in der Nähe (Kugel knapp über dem Boden)
		if (Room > 0.f)
		{
			const float R = Room * 100.f;
			if (InWorld.OverlapAnyTestByObjectType(Hit.ImpactPoint + FVector(0, 0, R + 60.f), FQuat::Identity, Statics, FCollisionShape::MakeSphere(R), RoomQ))
			{
				return false;
			}
		}
		Out = Hit.ImpactPoint;
		return true;
	};

	// --- Gebiete bepflanzen ---
	FRandomStream Rng((int32)Num(Json, TEXT("seed"), 1207.0));
	FSpacingGrid Grid;
	int32 Total = 0;
	const TArray<TSharedPtr<FJsonValue>>* AreasJson = nullptr;
	if (Json->TryGetArrayField(TEXT("gebiete"), AreasJson) && AreasJson)
	{
		for (const TSharedPtr<FJsonValue>& V : *AreasJson)
		{
			TSharedPtr<FJsonObject> O;
			if (V.IsValid() && V->Type == EJson::Object)
			{
				O = V->AsObject();
			}
			FShape Area;
			if (!Area.Parse(O) || Area.Kind == FShape::EKind::Line)
			{
				continue;
			}
			FString Name = TEXT("?");
			O->TryGetStringField(TEXT("name"), Name);
			// Stadt: wenige Bäume, großer Abstand, viel Freiraum zu Häusern – Wege bleiben frei
			const bool bTown = Flag(O, TEXT("stadt"), false);
			const float Density = (float)Num(O, TEXT("dichte"), bTown ? 8.0 : 60.0);     // Bäume je Hektar
			const float MinDist = (float)Num(O, TEXT("abstand"), bTown ? 12.0 : 4.0);    // m zwischen neuen Bäumen
			const float Room = (float)Num(O, TEXT("freiraum"), bTown ? 4.0 : 1.2);       // m zu Häusern & Co.
			const int32 Wanted = (int32)Num(O, TEXT("anzahl"), FMath::RoundToDouble(Area.Hectares() * Density));
			// Erlaubte Arten (Ids); leer = alle
			TArray<int32> Allowed;
			const TArray<TSharedPtr<FJsonValue>>* Ids = nullptr;
			if (O->TryGetArrayField(TEXT("arten"), Ids) && Ids)
			{
				for (const TSharedPtr<FJsonValue>& IdV : *Ids)
				{
					const FString Id = IdV.IsValid() ? IdV->AsString() : FString();
					for (int32 s = 0; s < Species.Num(); ++s)
					{
						if (Species[s].Id == Id)
						{
							Allowed.AddUnique(s);
						}
					}
				}
			}
			if (Allowed.Num() == 0)
			{
				for (int32 s = 0; s < Species.Num(); ++s)
				{
					Allowed.Add(s);
				}
			}
			float WeightSum = 0.f;
			for (int32 s : Allowed)
			{
				WeightSum += Species[s].Weight;
			}
			FVector2D ScaleOverride(0.0, 0.0);
			const bool bScaleOverride = PairField(O, TEXT("skala"), ScaleOverride);

			int32 Placed = 0;
			const int32 MaxTries = Wanted * 4 + 50;
			for (int32 Try = 0; Try < MaxTries && Placed < Wanted; ++Try)
			{
				// Zufallswerte immer in gleicher Menge ziehen → gleicher Wald auf allen Rechnern
				const FVector2D P = Area.RandomPoint(Rng);
				float Pick = Rng.FRand() * WeightSum;
				const float U1 = Rng.FRand(), U2 = Rng.FRand(), Yaw = Rng.FRandRange(0.f, 360.f);
				const float TiltA = Rng.FRandRange(-1.f, 1.f), TiltB = Rng.FRandRange(-1.f, 1.f);

				bool bBlocked = !Grid.IsFree(P, MinDist);
				for (int32 e = 0; !bBlocked && e < Excluded.Num(); ++e)
				{
					bBlocked = Excluded[e].Contains(P);
				}
				FVector G;
				if (bBlocked || !Ground(P, Room, G))
				{
					continue;
				}
				int32 Kind = Allowed.Last();
				for (int32 s : Allowed)
				{
					Pick -= Species[s].Weight;
					if (Pick <= 0.f)
					{
						Kind = s;
						break;
					}
				}
				FSpecies& S = Species[Kind];
				const float Scale = bScaleOverride ? FMath::Lerp((float)ScaleOverride.X, (float)ScaleOverride.Y, U1) : FMath::Lerp(S.Scale.X, S.Scale.Y, U1);
				const float Tall = FMath::Lerp(S.Height.X, S.Height.Y, U2);
				const FRotator Rot(TiltA * S.Tilt, S.bYaw ? Yaw : 0.f, TiltB * S.Tilt);
				S.Transforms.Add(FTransform(Rot, G - FVector(0, 0, Sink * Scale), FVector(Scale, Scale, Scale * Tall)));
				Grid.Add(P);
				++Placed;
			}
			Total += Placed;
			UE_LOG(LogPortalis, Log, TEXT("[Wald] Gebiet %s: %d von %d Bäumen"), *Name, Placed, Wanted);
		}
	}
	if (Total == 0)
	{
		UE_LOG(LogPortalis, Display, TEXT("[Wald] %s: keine Plätze gefunden"), *Map);
		return;
	}

	// --- Ein Hilfsobjekt, je Art eine HISM-Komponente ---
	FActorSpawnParameters SP;
	SP.ObjectFlags |= RF_Transient;
	Holder = InWorld.SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, SP);
	if (!Holder)
	{
		return;
	}
	USceneComponent* Root = NewObject<USceneComponent>(Holder, TEXT("Wurzel"));
	Root->SetMobility(EComponentMobility::Static);
	Holder->SetRootComponent(Root);
	Root->RegisterComponent();
#if WITH_EDITOR
	Holder->SetActorLabel(TEXT("Wald_Zusatz"));
#endif
	FVector2D Cull(12000.0, 18000.0);   // cm: ab 120 m ausblenden, ab 180 m weg
	PairField(Json, TEXT("sichtweite"), Cull);

	// Laubfarbe (Thomas 05.12.: kräftigere, wärmere Kronen): "laub": { "Albedo Tint Leaves": [r,g,b], "Season Saturation": 1.2 }
	// Zahl → Skalar, Liste → Farbe. Gilt für alle Material-Plätze der Bäume; Namen, die ein Material nicht kennt, bleiben wirkungslos.
	TArray<TPair<FName, float>> LeafScalars;
	TArray<TPair<FName, FLinearColor>> LeafColors;
	const TSharedPtr<FJsonObject>* LeafJson = nullptr;
	if (Json->TryGetObjectField(TEXT("laub"), LeafJson) && LeafJson && LeafJson->IsValid())
	{
		for (const TPair<FString, TSharedPtr<FJsonValue>>& P : (*LeafJson)->Values)
		{
			if (!P.Value.IsValid())
			{
				continue;
			}
			if (P.Value->Type == EJson::Number)
			{
				LeafScalars.Emplace(FName(*P.Key), (float)P.Value->AsNumber());
			}
			else if (P.Value->Type == EJson::Array)
			{
				const TArray<TSharedPtr<FJsonValue>>& A = P.Value->AsArray();
				if (A.Num() >= 3)
				{
					LeafColors.Emplace(FName(*P.Key), FLinearColor((float)A[0]->AsNumber(), (float)A[1]->AsNumber(), (float)A[2]->AsNumber(),
						A.Num() > 3 ? (float)A[3]->AsNumber() : 1.f));
				}
			}
		}
	}
	TMap<UMaterialInterface*, UMaterialInstanceDynamic*> LeafMids;   // je Grundmaterial nur eine Instanz

	int32 Kinds = 0;
	for (FSpecies& S : Species)
	{
		if (S.Transforms.Num() == 0)
		{
			continue;
		}
		UHierarchicalInstancedStaticMeshComponent* C = NewObject<UHierarchicalInstancedStaticMeshComponent>(Holder, *FString::Printf(TEXT("Wald_%s"), *S.Id));
		C->SetStaticMesh(S.Mesh);
		C->SetMobility(EComponentMobility::Static);
		C->SetCastShadow(S.bShadow);
		C->SetCanEverAffectNavigation(false);
		C->SetCullDistances((int32)Cull.X, (int32)Cull.Y);
		if (S.bCollide)
		{
			// Stamm (Kollision des Modells) hält Figuren und Monster auf; Kamera, Klick-/Sichtstrahlen und
			// Boden-Strahlen (Kanal WorldStatic: Figuren aufstellen, Lager, NPCs) gehen hindurch
			C->SetCollisionProfileName(TEXT("BlockAll"));
			C->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
			C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
			C->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Ignore);
		}
		else
		{
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		if (LeafScalars.Num() + LeafColors.Num() > 0)
		{
			for (int32 Slot = 0; Slot < C->GetNumMaterials(); ++Slot)
			{
				UMaterialInterface* Base = C->GetMaterial(Slot);
				if (!Base)
				{
					continue;
				}
				UMaterialInstanceDynamic*& Mid = LeafMids.FindOrAdd(Base);
				if (!Mid)
				{
					Mid = UMaterialInstanceDynamic::Create(Base, Holder);
					for (const TPair<FName, float>& P : LeafScalars) { Mid->SetScalarParameterValue(P.Key, P.Value); }
					for (const TPair<FName, FLinearColor>& P : LeafColors) { Mid->SetVectorParameterValue(P.Key, P.Value); }
				}
				C->SetMaterial(Slot, Mid);
			}
		}
		C->SetupAttachment(Root);
		C->RegisterComponent();
		C->AddInstances(S.Transforms, false, true, false);
		Comps.Add(C);
		++Kinds;
	}
	UE_LOG(LogPortalis, Display, TEXT("[Wald] %s: %d Bäume (%d Arten) in %.0f ms"), *Map, Total, Kinds, (FPlatformTime::Seconds() - T0) * 1000.0);
}
