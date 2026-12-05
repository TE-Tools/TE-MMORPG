// Wesen aus Teilen statt umgefärbter Spielerpuppe (E67, Thomas 04.12.: „nicht so viel das, was man selber ist, als Gegner“).
// Jede Bauart setzt einfache Formen (Kugel, Würfel, Kegel, Zylinder) zu einem Körper zusammen und bewegt sie per Code:
//   Golem     – Steinblöcke: Beine, Rumpf, Kopf, Arme mit Fäusten, leuchtender Kern; schlägt mit beiden Fäusten, zerfällt
//   Elementar – schwebender, leuchtender Kern, Brocken kreisen darum; zwei große Brocken stoßen beim Angriff vor
//   Kaefer    – flacher Panzer, Kopf mit Zangen, sechs Beine; liegt tot auf dem Rücken
//   Schnecke  – Fuß, Haus, zwei Fühler; kriecht wellenförmig
//   Krebs     – breiter Panzer, zwei Scheren, sechs Beine; zwickt
//   Pflanze   – Stiel aus drei Gliedern, Blätter, Blütenkopf, zwei Rankenarme; wiegt sich, peitscht, welkt
//   Hai       – langer Leib, Rückenflosse, Brustflossen, Schwanz schlägt seitlich; treibt tot mit dem Bauch nach oben (P2-24)
// Lokale Einheiten: Kapsel 180 cm hoch, Boden bei z = −90; die Größe der Art (Scale) gilt für alles.
#include "PortalisMonster.h"
#include "PortalisLog.h"
#include "PortalisUnit.h"

#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
	const TCHAR* Sphere = TEXT("/Engine/BasicShapes/Sphere.Sphere");
	const TCHAR* Cube = TEXT("/Engine/BasicShapes/Cube.Cube");
	const TCHAR* Cone = TEXT("/Engine/BasicShapes/Cone.Cone");
	const TCHAR* Cyl = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");

	float Ease(float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
}

UStaticMeshComponent* APortalisMonster::AddPart(const TCHAR* Mesh, EPart InRole, const FVector& Pos, const FRotator& Rot, const FVector& Scale,
	UMaterialInterface* Mat, float Side, float Phase)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Mesh));
	C->SetupAttachment(Capsule);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetRelativeLocationAndRotation(Pos, Rot);
	C->SetRelativeScale3D(Scale);
	if (Mat) { C->SetMaterial(0, Mat); }
	C->RegisterComponent();
	FPart P;
	P.C = C; P.Pos = Pos; P.Rot = Rot; P.Scale = Scale; P.Role = InRole; P.Side = Side; P.Phase = Phase;
	P.Spin = FRotator(FMath::FRandRange(-80.f, 80.f), FMath::FRandRange(-180.f, 180.f), FMath::FRandRange(-80.f, 80.f));
	Parts.Add(P);
	return C;
}

void APortalisMonster::BuildParts()
{
	Driver->SetHiddenInGame(true);   // bleibt als unsichtbare Bewegungsquelle
	const FString B = Type->Build;

	// Oberfläche: Glut-/Haut-Material der Art (Risse leuchten in CrackColor), ohne Material Stein
	UMaterialInterface* BodyMat = nullptr;
	UMaterialInterface* GlowMat = nullptr;
	if (UMaterialInterface* Base = Type->MaterialPath ? LoadObject<UMaterialInterface>(nullptr, Type->MaterialPath) : nullptr)
	{
		UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, this);
		M->SetScalarParameterValue(TEXT("Glut"), Type->Glow);
		M->SetVectorParameterValue(TEXT("RissFarbe"), Type->CrackColor);
		M->SetVectorParameterValue(TEXT("HautFarbe"), Type->SkinColor);
		BodyMat = M;
		UMaterialInstanceDynamic* G = UMaterialInstanceDynamic::Create(Base, this);
		G->SetScalarParameterValue(TEXT("Glut"), FMath::Max(25.f, Type->Glow * 3.f));
		G->SetVectorParameterValue(TEXT("RissFarbe"), Type->CrackColor);
		G->SetVectorParameterValue(TEXT("HautFarbe"), Type->CrackColor * 0.6f);
		GlowMat = G;
	}
	else
	{
		if (UStaticMesh* Stone = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ElderboomVillage/Meshes/SM_Mossy_Stone_Wall_ukhgdfyga_lod3_Var1.SM_Mossy_Stone_Wall_ukhgdfyga_lod3_Var1")))
		{
			BodyMat = Stone->GetMaterial(0);
		}
		if (UMaterialInterface* GlowBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Portalis/Materialien/M_Portalis_Ezhari_Haut.M_Portalis_Ezhari_Haut")))
		{
			UMaterialInstanceDynamic* G = UMaterialInstanceDynamic::Create(GlowBase, this);
			G->SetScalarParameterValue(TEXT("Glut"), 30.f);
			G->SetVectorParameterValue(TEXT("RissFarbe"), FLinearColor(0.45f, 0.8f, 1.f));
			G->SetVectorParameterValue(TEXT("HautFarbe"), FLinearColor(0.3f, 0.5f, 0.7f));
			GlowMat = G;
		}
	}
	if (!GlowMat) { GlowMat = BodyMat; }
	FRandomStream R(GetTypeHash(Type->Id));   // gleiche Art = gleiche Gestalt
	float Height = 180.f;

	if (B == TEXT("Golem"))
	{
		for (float S : { -1.f, 1.f })
		{
			AddPart(Cube, EPart::Leg, FVector(0, 24 * S, -58), FRotator(0, R.FRandRange(-6, 6), 0), FVector(0.36f, 0.34f, 0.62f), BodyMat, S, S > 0 ? 0.f : PI);
			AddPart(Cube, EPart::Arm, FVector(0, 64 * S, 18), FRotator(R.FRandRange(-8, 8), 0, 6 * S), FVector(0.32f, 0.3f, 0.66f), BodyMat, S, S > 0 ? PI : 0.f);
			AddPart(Cube, EPart::Claw, FVector(6, 70 * S, -28), FRotator(R.FRandRange(-20, 20), R.FRandRange(0, 45), 0), FVector(0.42f, 0.42f, 0.4f), BodyMat, S, S > 0 ? PI : 0.f);
		}
		AddPart(Cube, EPart::Body, FVector(0, 0, 14), FRotator(4, R.FRandRange(-5, 5), 0), FVector(0.62f, 0.95f, 0.78f), BodyMat);
		AddPart(Cube, EPart::Body, FVector(-6, 0, 50), FRotator(-6, 0, R.FRandRange(-6, 6)), FVector(0.5f, 1.05f, 0.3f), BodyMat);   // Schulterplatte
		AddPart(Cube, EPart::Head, FVector(8, 0, 72), FRotator(0, R.FRandRange(-10, 10), 0), FVector(0.36f, 0.36f, 0.3f), BodyMat);
		AddPart(Sphere, EPart::Core, FVector(30, 0, 16), FRotator::ZeroRotator, FVector(0.26f), GlowMat);   // leuchtender Kern in der Brust
		for (float S : { -1.f, 1.f })
		{
			AddPart(Sphere, EPart::Core, FVector(26, 8 * S, 76), FRotator::ZeroRotator, FVector(0.06f), GlowMat);   // Augen
		}
		Height = 190.f;
	}
	else if (B == TEXT("Elementar"))
	{
		AddPart(Sphere, EPart::Core, FVector(0, 0, 25), FRotator::ZeroRotator, FVector(0.5f), GlowMat);
		AddPart(Sphere, EPart::Head, FVector(4, 0, 72), FRotator::ZeroRotator, FVector(0.3f), GlowMat);
		const int32 N = 9;
		for (int32 i = 0; i < N; ++i)
		{
			const float A = 2.f * PI * i / N;
			const float S = R.FRandRange(0.14f, 0.3f);
			AddPart(R.FRand() < 0.5f ? Cube : Cone, EPart::Orbit, FVector(FMath::Cos(A) * 58, FMath::Sin(A) * 58, R.FRandRange(-25, 70)),
				FRotator(R.FRandRange(0, 360), R.FRandRange(0, 360), R.FRandRange(0, 360)), FVector(S, S * R.FRandRange(0.7f, 1.3f), S * R.FRandRange(0.7f, 1.4f)), BodyMat, 1.f, A);
		}
		for (float S : { -1.f, 1.f })
		{
			AddPart(Cube, EPart::Arm, FVector(18, 62 * S, 20), FRotator(R.FRandRange(0, 40), R.FRandRange(0, 40), 0), FVector(0.38f, 0.32f, 0.36f), BodyMat, S, S > 0 ? 0.f : PI);
		}
		Height = 170.f;
	}
	else if (B == TEXT("Kaefer") || B == TEXT("Krebs"))
	{
		const bool bCrab = B == TEXT("Krebs");
		AddPart(Sphere, EPart::Body, FVector(0, 0, -62), FRotator::ZeroRotator, bCrab ? FVector(0.75f, 1.0f, 0.32f) : FVector(1.0f, 0.68f, 0.42f), BodyMat);
		if (!bCrab)
		{
			AddPart(Sphere, EPart::Shell, FVector(-6, 0, -50), FRotator(0, 0, 0), FVector(0.86f, 0.6f, 0.3f), GlowMat);   // leuchtende Naht auf dem Panzer
			AddPart(Sphere, EPart::Body, FVector(-4, 0, -48), FRotator::ZeroRotator, FVector(0.84f, 0.62f, 0.33f), BodyMat);
			AddPart(Sphere, EPart::Head, FVector(52, 0, -64), FRotator::ZeroRotator, FVector(0.34f, 0.34f, 0.26f), BodyMat);
			for (float S : { -1.f, 1.f })
			{
				AddPart(Cone, EPart::Claw, FVector(70, 9 * S, -66), FRotator(-90, 18 * S, 0), FVector(0.1f, 0.1f, 0.26f), BodyMat, S);
				AddPart(Cyl, EPart::Feeler, FVector(60, 8 * S, -48), FRotator(-35, 25 * S, 0), FVector(0.02f, 0.02f, 0.3f), BodyMat, S, S);
			}
		}
		else
		{
			for (float S : { -1.f, 1.f })
			{
				AddPart(Cyl, EPart::Arm, FVector(32, 44 * S, -64), FRotator(-70, 30 * S, 0), FVector(0.07f, 0.07f, 0.35f), BodyMat, S);
				AddPart(Cube, EPart::Claw, FVector(62, 52 * S, -60), FRotator(0, 15 * S, 0), FVector(0.38f, 0.2f, 0.16f), BodyMat, S);
				AddPart(Cone, EPart::Claw, FVector(86, 46 * S, -55), FRotator(-90, 0, 0), FVector(0.09f, 0.09f, 0.2f), GlowMat, S);
				AddPart(Sphere, EPart::Head, FVector(30, 12 * S, -46), FRotator::ZeroRotator, FVector(0.07f), GlowMat, S);   // Stielaugen
			}
		}
		for (int32 i = 0; i < 3; ++i)
		{
			for (float S : { -1.f, 1.f })
			{
				const float X = bCrab ? (-15.f + i * 18.f) : (26.f - i * 26.f);
				const float Y = bCrab ? 46.f : 30.f;
				AddPart(Cyl, EPart::Leg, FVector(X, (Y + 12) * S, -76), FRotator(0, 0, -62 * S), FVector(0.045f, 0.045f, 0.34f), BodyMat, S, i * 2.1f + (S > 0 ? 0.f : PI));
			}
		}
		Height = bCrab ? 60.f : 70.f;
	}
	else if (B == TEXT("Schnecke"))
	{
		AddPart(Sphere, EPart::Body, FVector(10, 0, -80), FRotator::ZeroRotator, FVector(1.15f, 0.42f, 0.22f), BodyMat);
		AddPart(Sphere, EPart::Head, FVector(62, 0, -70), FRotator::ZeroRotator, FVector(0.28f, 0.26f, 0.3f), BodyMat);
		AddPart(Sphere, EPart::Shell, FVector(-12, 0, -40), FRotator(0, 0, 0), FVector(0.66f, 0.4f, 0.66f), GlowMat);
		AddPart(Sphere, EPart::Shell, FVector(-4, 0, -34), FRotator::ZeroRotator, FVector(0.42f, 0.43f, 0.42f), BodyMat);
		for (float S : { -1.f, 1.f })
		{
			AddPart(Cyl, EPart::Feeler, FVector(70, 9 * S, -48), FRotator(-15, 0, 18 * S), FVector(0.025f, 0.025f, 0.3f), BodyMat, S, S);
			AddPart(Sphere, EPart::Feeler, FVector(74, 13 * S, -33), FRotator::ZeroRotator, FVector(0.07f), GlowMat, S, S);
		}
		Height = 90.f;
	}
	else if (B == TEXT("Hai"))
	{
		// Riffhai (Gezeitenbucht, P2-24): langer Leib knapp unter der Wasserfläche, hohe Rückenflosse schaut heraus,
		// Brustflossen, Schwanz aus zwei Gliedern, der hin und her schlägt; Maul mit leuchtender Kante
		AddPart(Sphere, EPart::Body, FVector(0, 0, -45), FRotator::ZeroRotator, FVector(1.75f, 0.55f, 0.5f), BodyMat);
		AddPart(Sphere, EPart::Body, FVector(8, 0, -58), FRotator::ZeroRotator, FVector(1.45f, 0.46f, 0.3f), BodyMat);   // Bauch
		AddPart(Sphere, EPart::Head, FVector(72, 0, -47), FRotator(-4, 0, 0), FVector(0.72f, 0.44f, 0.38f), BodyMat);
		AddPart(Cube, EPart::Head, FVector(90, 0, -60), FRotator(-8, 0, 0), FVector(0.3f, 0.32f, 0.04f), GlowMat);       // Maul
		for (float S : { -1.f, 1.f })
		{
			AddPart(Sphere, EPart::Head, FVector(88, 15 * S, -40), FRotator::ZeroRotator, FVector(0.07f), GlowMat, S);   // Augen
			AddPart(Cube, EPart::Leaf, FVector(24, 38 * S, -60), FRotator(-6, -20 * S, -22 * S), FVector(0.42f, 0.28f, 0.03f), BodyMat, S, S);   // Brustflossen
		}
		AddPart(Cone, EPart::Shell, FVector(6, 0, 4), FRotator(-24, 0, 0), FVector(0.36f, 0.08f, 0.62f), BodyMat);        // Rückenflosse
		AddPart(Cone, EPart::Stem, FVector(-88, 0, -45), FRotator(90, 0, 0), FVector(0.36f, 0.3f, 0.55f), BodyMat, 1.f, 1.f);   // Schwanzstiel
		AddPart(Cube, EPart::Stem, FVector(-124, 0, -38), FRotator(-18, 0, 0), FVector(0.3f, 0.04f, 0.62f), BodyMat, 1.f, 2.f);  // Schwanzflosse
		Height = 80.f;
	}
	else if (B == TEXT("Pflanze"))
	{
		for (int32 i = 0; i < 3; ++i)
		{
			AddPart(Cyl, EPart::Stem, FVector(0, 0, -68 + i * 42), FRotator(R.FRandRange(-6, 6), 0, R.FRandRange(-6, 6)), FVector(0.22f - i * 0.04f, 0.22f - i * 0.04f, 0.45f), BodyMat, 1.f, i * 0.8f);
		}
		AddPart(Sphere, EPart::Head, FVector(0, 0, 66), FRotator::ZeroRotator, FVector(0.46f, 0.46f, 0.4f), GlowMat);
		for (int32 i = 0; i < 5; ++i)
		{
			const float A = 2.f * PI * i / 5 + 0.3f;
			AddPart(Sphere, EPart::Leaf, FVector(FMath::Cos(A) * 34, FMath::Sin(A) * 34, 62), FRotator(30, FMath::RadiansToDegrees(A), 0), FVector(0.42f, 0.18f, 0.04f), BodyMat, 1.f, A);
			AddPart(Sphere, EPart::Leaf, FVector(FMath::Cos(A + 0.6f) * 40, FMath::Sin(A + 0.6f) * 40, -86), FRotator(-8, FMath::RadiansToDegrees(A + 0.6f), 0), FVector(0.5f, 0.2f, 0.04f), BodyMat, 1.f, A);
		}
		for (float S : { -1.f, 1.f })
		{
			AddPart(Cyl, EPart::Arm, FVector(10, 40 * S, 20), FRotator(-20, 0, 55 * S), FVector(0.07f, 0.07f, 0.7f), BodyMat, S, S > 0 ? 0.f : PI);
		}
		Height = 180.f;
	}
	else
	{
		UE_LOG(LogPortalis, Warning, TEXT("[Monster] Bauart %s unbekannt (%s)"), Type->Build, *Type->Id.ToString());
		Driver->SetHiddenInGame(false);
		return;
	}

	Unit->HeightCm = Height * Type->Scale;
	if (Type->LightIntensity > 0.f)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetupAttachment(Capsule);
		L->SetRelativeLocation(FVector(0, 0, Height - 140.f));
		L->SetIntensity(Type->LightIntensity);
		L->SetAttenuationRadius(380.f);
		L->SetLightColor(Type->CrackColor);
		L->SetCastShadows(false);
		L->RegisterComponent();
	}
	PartLastPos = GetActorLocation();
	UE_LOG(LogPortalis, Verbose, TEXT("[Monster] %s aus %d Teilen gebaut (%s)"), *Type->Id.ToString(), Parts.Num(), Type->Build);
}

void APortalisMonster::TickParts(float Dt, double Now)
{
	// Geschwindigkeit aus der Bewegung der Kapsel (Monster schieben sich selbst)
	const FVector P = GetActorLocation();
	const float Inst = Dt > 0.f ? FVector::Dist2D(P, PartLastPos) / Dt : 0.f;
	PartLastPos = P;
	PartSpeed = FMath::FInterpTo(PartSpeed, FMath::Min(Inst, 1200.f), Dt, 8.f);
	const float Move = FMath::Clamp(PartSpeed / 300.f, 0.f, 1.5f);
	PartWalk += Dt * (2.f + PartSpeed / 45.f);

	const bool bDead = State == EState::Dead;
	if (bDead && PartDeadAt < 0.0) { PartDeadAt = Now; }
	if (!bDead) { PartDeadAt = -100.0; }
	const float DeadT = bDead ? Ease(float(Now - PartDeadAt) / 0.9f) : 0.f;
	const float AtkT = float(Now - PartAttackAt);           // 0 … 1 s nach dem Ausholen
	const float Wind = AtkT < 0.45f ? Ease(AtkT / 0.45f) : 0.f;                       // ausholen
	const float Strike = AtkT >= 0.45f && AtkT < 0.9f ? 1.f - Ease((AtkT - 0.45f) / 0.45f) : 0.f;   // zuschlagen, zurück
	const float HitT = float(Now - PartHitAt);
	const float Shake = HitT < 0.35f ? FMath::Sin(HitT * 60.f) * (1.f - HitT / 0.35f) : 0.f;
	const FString B = Type->Build;
	const bool bFloat = B == TEXT("Elementar");
	const float Bob = bFloat ? FMath::Sin(Now * 2.2f) * 7.f : FMath::Abs(FMath::Sin(PartWalk)) * 3.f * Move;

	for (FPart& Pt : Parts)
	{
		if (!Pt.C) { continue; }
		FVector L = Pt.Pos;
		FRotator Rr = Pt.Rot;
		FVector S = Pt.Scale;
		const float Sw = FMath::Sin(PartWalk + Pt.Phase);
		switch (Pt.Role)
		{
		case EPart::Leg:
			if (B == TEXT("Golem")) { Rr.Pitch += Sw * 24.f * Move; L.Z += FMath::Max(0.f, Sw) * 6.f * Move; }
			else { Rr.Pitch += Sw * 28.f * FMath::Max(Move, 0.15f); L.Z += FMath::Max(0.f, Sw) * 4.f * Move; }
			break;
		case EPart::Arm:
			if (B == TEXT("Golem") || bFloat)
			{
				Rr.Pitch += Sw * 18.f * Move - Wind * 110.f + Strike * 40.f;
				L.X += Strike * 38.f - Wind * 10.f;
				L.Z += Wind * 30.f;
			}
			else
			{
				Rr.Pitch += Sw * 6.f - Wind * 40.f + Strike * 50.f;   // Ranken/Scherenarme
				L.X += Strike * 25.f;
			}
			break;
		case EPart::Claw:
			if (B == TEXT("Golem")) { Rr.Pitch += Sw * 18.f * Move; L.X += Strike * 50.f - Wind * 12.f; L.Z += Wind * 55.f - Strike * 10.f; }
			else { Rr.Yaw += Pt.Side * (Wind * 25.f - Strike * 30.f); L.X += Strike * 22.f; }
			break;
		case EPart::Orbit:
		{
			const float A = Pt.Phase + Now * (0.9f + Move);
			const float Rad = 58.f + Wind * 25.f - Strike * 15.f;
			L.X = FMath::Cos(A) * Rad;
			L.Y = FMath::Sin(A) * Rad;
			L.Z = Pt.Pos.Z + FMath::Sin(Now * 1.7f + Pt.Phase * 3.f) * 10.f;
			Rr += FRotator(Now * 40.f, Now * 55.f, 0.f);
			break;
		}
		case EPart::Core:
			S *= 1.f + FMath::Sin(Now * 4.f) * 0.06f + Wind * 0.25f;
			break;
		case EPart::Stem:
			if (B == TEXT("Hai"))
			{
				// Schwanz schlägt seitlich, schneller beim Schwimmen; das hintere Glied weiter ausladend
				const float Wag = FMath::Sin(Now * (3.f + 4.f * Move) - Pt.Phase * 0.7f);
				Rr.Yaw += Wag * (12.f + 8.f * Pt.Phase);
				L.Y += Wag * 7.f * Pt.Phase;
				break;
			}
			Rr.Roll += FMath::Sin(Now * 1.3f + Pt.Phase) * 5.f;
			Rr.Pitch += FMath::Sin(Now * 0.9f + Pt.Phase) * 4.f - Wind * 12.f + Strike * 18.f;
			break;
		case EPart::Leaf:
			Rr.Pitch += FMath::Sin(Now * 2.f + Pt.Phase) * 8.f;
			break;
		case EPart::Feeler:
			Rr.Pitch += FMath::Sin(Now * 3.f + Pt.Phase) * 10.f;
			break;
		case EPart::Body:
		case EPart::Shell:
			if (B == TEXT("Schnecke") && Pt.Role == EPart::Body) { S.X *= 1.f + FMath::Sin(PartWalk * 0.6f) * 0.08f * FMath::Max(Move, 0.3f); }
			L.X += Strike * 18.f - Wind * 8.f;
			break;
		case EPart::Head:
			L.X += Strike * 22.f;
			break;
		}
		L.Z += Bob;
		L.Y += Shake * 4.f;

		if (bDead)
		{
			if (B == TEXT("Kaefer") || B == TEXT("Krebs") || B == TEXT("Hai"))
			{
				// auf den Rücken (Hai: treibt mit dem Bauch nach oben): alles um die Längsachse drehen, Beine zappeln kurz
				const FRotator Flip(0.f, 0.f, 180.f * DeadT);
				L = Flip.RotateVector(L - FVector(0, 0, -62)) + FVector(0, 0, -62 + 20.f * DeadT);
				Rr = (Flip.Quaternion() * Rr.Quaternion()).Rotator();
			}
			else if (B == TEXT("Pflanze") || B == TEXT("Schnecke"))
			{
				// welken / einschrumpfen
				const FRotator Droop(-70.f * DeadT, 0.f, 0.f);
				L = Droop.RotateVector(L - FVector(0, 0, -90)) + FVector(0, 0, -90);
				Rr = (Droop.Quaternion() * Rr.Quaternion()).Rotator();
				S *= 1.f - 0.35f * DeadT;
			}
			else
			{
				// Golem/Elementar zerfällt: Teile fallen zu Boden, kippen, Kern erlischt
				L.Z = FMath::Lerp(L.Z, -85.f + FMath::Abs(Pt.Phase) * 4.f, DeadT);
				L.X += Pt.Spin.Pitch * 0.4f * DeadT;
				L.Y += Pt.Spin.Roll * 0.4f * DeadT;
				Rr += Pt.Spin * DeadT;
				if (Pt.Role == EPart::Core) { S *= 1.f - 0.8f * DeadT; }
			}
		}
		Pt.C->SetRelativeLocationAndRotation(L, Rr);
		Pt.C->SetRelativeScale3D(S);
	}
}
