// Element-Effekte beim Zaubern (Thomas, 01.12.: „warum hat der Natur-Heiler Feuer-Effekte? Da müssen Ranken aus dem Boden kommen und
// Blätter rausfliegen“ – „Feuer bei Feuermenschen, bei Wasser Wassereffekte, bei Natur Natureffekte usw.“).
//  Natur  – Ranken wachsen aus dem Boden, Blätter und Blüten fliegen auf, grüner Schein
//  Wasser – Tropfen regnen herab, Blasen steigen auf, Schaum am Boden
//  Feuer  – Funken und Glut steigen auf
//  Luft   – Wirbel und Windschlieren kreisen um das Ziel, Federn schweben hoch
//  Erde   – Steinbrocken springen aus dem Boden, bernsteinfarbener Staub
// Die Bildchen (tools/assets/effekt_bilder_malen.py → /Game/Portalis/Effekte/MI_Effekt_*) liegen auf kleinen Flächen,
// die sich zur Kamera drehen. Fremde Niagara-Effekte (Free Magic) bekommen die Farbe des Elements (SpawnFireEffect).
#include "PortalisCharacters.h"
#include "PortalisCombat.h"
#include "PortalisLog.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
	double FxNow(const UObject* O) { return O->GetWorld()->GetTimeSeconds(); }
	float Rand(float A, float B) { return FMath::FRandRange(A, B); }
}

FName UPortalisCombatSubsystem::PlayerElement() const
{
	const FName People = PortalisCharacters::Active().PeopleId;
	if (People == TEXT("ezhari")) { return TEXT("feuer"); }
	if (People == TEXT("velthari")) { return TEXT("natur"); }
	if (People == TEXT("nerai")) { return TEXT("wasser"); }
	if (People == TEXT("rhimen")) { return TEXT("luft"); }
	return TEXT("erde");
}

FLinearColor UPortalisCombatSubsystem::ElementColor() const
{
	const FName E = PlayerElement();
	if (E == TEXT("feuer")) { return FLinearColor(4.f, 1.2f, 0.15f); }
	if (E == TEXT("natur")) { return FLinearColor(0.7f, 3.2f, 0.5f); }
	if (E == TEXT("wasser")) { return FLinearColor(0.25f, 1.1f, 4.f); }
	if (E == TEXT("luft")) { return FLinearColor(2.4f, 3.4f, 3.8f); }
	return FLinearColor(3.2f, 2.f, 0.6f);
}

AActor* UPortalisCombatSubsystem::SpawnFxMesh(UStaticMesh* Mesh, UMaterialInterface* Mat, const FLinearColor& Tint)
{
	if (!Mesh)
	{
		return nullptr;
	}
	FActorSpawnParameters P;
	P.ObjectFlags |= RF_Transient;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AStaticMeshActor* A = GetWorld()->SpawnActor<AStaticMeshActor>(FVector::ZeroVector, FRotator::ZeroRotator, P);
	if (!A)
	{
		return nullptr;
	}
	UStaticMeshComponent* M = A->GetStaticMeshComponent();
	M->SetMobility(EComponentMobility::Movable);
	M->SetStaticMesh(Mesh);
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetCastShadow(false);
	if (Mat)
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Mat, A);
		MID->SetVectorParameterValue(TEXT("Farbe"), Tint);
		M->SetMaterial(0, MID);
	}
	return A;
}

void UPortalisCombatSubsystem::SpawnSprite(const TCHAR* Image, const FLinearColor& Tint, const FVector& Pos, const FVector& Vel, const FVector& Acc, float Size, float Dur, float Spin)
{
	static UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	const FString Path = FString::Printf(TEXT("/Game/Portalis/Effekte/MI_Effekt_%s.MI_Effekt_%s"), Image, Image);
	UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Mat)
	{
		return;   // Effekt-Materialien fehlen (tools/editor-scripts/effekte_bauen.py)
	}
	FFxPiece F;
	F.A = SpawnFxMesh(Plane, Mat, Tint);
	if (!F.A.IsValid()) { return; }
	F.Kind = 0;
	F.Start = FxNow(this);
	F.Dur = Dur;
	F.P0 = Pos;
	F.Vel = Vel;
	F.Acc = Acc;
	F.Size = Size;
	F.Spin = Spin;
	F.Angle = Rand(0.f, 360.f);
	FxPieces.Add(F);
}

void UPortalisCombatSubsystem::SpawnOrbit(const TCHAR* Image, const FLinearColor& Tint, const FVector& Center, float Radius, float Speed, float Rise, float Size, float Dur)
{
	SpawnSprite(Image, Tint, Center, FVector(0, 0, Rise), FVector::ZeroVector, Size, Dur, 0.f);
	if (FxPieces.Num() > 0 && FxPieces.Last().Start == FxNow(this))
	{
		FFxPiece& F = FxPieces.Last();
		F.Kind = 2;
		F.Radius = Radius;
		F.OrbitSpeed = Speed;
		F.Angle = Rand(0.f, 360.f);
	}
}

void UPortalisCombatSubsystem::SpawnVine(const FVector& Base, const FVector& Dir, float Len, float Dur)
{
	static UStaticMesh* Cyl = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static UMaterialInterface* Leaf = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Portalis/Materialien/M_Portalis_Laub.M_Portalis_Laub"));
	FFxPiece F;
	F.A = SpawnFxMesh(Cyl, nullptr, FLinearColor::White);
	if (!F.A.IsValid()) { return; }
	if (Leaf) { Cast<AStaticMeshActor>(F.A.Get())->GetStaticMeshComponent()->SetMaterial(0, Leaf); }
	F.Kind = 1;
	F.Start = FxNow(this);
	F.Dur = Dur;
	F.P0 = Base;
	F.Dir = Dir.GetSafeNormal();
	F.Len = Len;
	F.Size = Rand(9.f, 14.f);
	F.A->SetActorRotation(FRotationMatrix::MakeFromZ(F.Dir).Rotator());
	F.A->SetActorScale3D(FVector(0.001f));
	FxPieces.Add(F);
}

void UPortalisCombatSubsystem::ElementBurst(const FVector& Feet, float Scale)
{
	const FName E = PlayerElement();
	const int32 N = FMath::RoundToInt(10 * Scale);
	auto Out = [](float Speed) { const float A = Rand(0.f, 2.f * PI); return FVector(FMath::Cos(A), FMath::Sin(A), 0.f) * Speed; };
	if (E == TEXT("natur"))
	{
		for (int32 i = 0; i < FMath::RoundToInt(5 * Scale); ++i)
		{
			const float A = 2.f * PI * i / FMath::Max(1, FMath::RoundToInt(5 * Scale)) + Rand(-0.3f, 0.3f);
			const FVector Off(FMath::Cos(A), FMath::Sin(A), 0.f);
			const float R = Rand(60.f, 110.f) * Scale;
			// Ranke wächst schräg nach innen-oben aus dem Boden
			SpawnVine(Feet + Off * R - FVector(0, 0, 10), FVector(0, 0, 1) - Off * 0.45f + FVector(Rand(-0.15f, 0.15f), Rand(-0.15f, 0.15f), 0.f), Rand(140.f, 220.f) * FMath::Sqrt(Scale), 1.8f);
		}
		const TCHAR* Leaves[] = { TEXT("blatt_gruen"), TEXT("blatt_hell"), TEXT("blatt_gruen"), TEXT("bluete") };
		for (int32 i = 0; i < N + 4; ++i)
		{
			SpawnSprite(Leaves[i % 4], FLinearColor::White, Feet + FVector(Rand(-40, 40), Rand(-40, 40), Rand(30, 150)),
				Out(Rand(60, 150)) + FVector(0, 0, Rand(60, 160)), FVector(0, 0, -60), Rand(14.f, 22.f), Rand(1.4f, 2.2f), Rand(-200, 200));
		}
		for (int32 i = 0; i < 4; ++i)
		{
			SpawnSprite(TEXT("glanz"), FLinearColor(0.5f, 1.6f, 0.4f), Feet + FVector(Rand(-50, 50), Rand(-50, 50), Rand(40, 160)), FVector(0, 0, 30), FVector::ZeroVector, Rand(40.f, 70.f), 1.2f, 0.f);
		}
	}
	else if (E == TEXT("wasser"))
	{
		for (int32 i = 0; i < N; ++i)
		{
			SpawnSprite(TEXT("tropfen"), FLinearColor::White, Feet + FVector(Rand(-70, 70), Rand(-70, 70), Rand(200, 260)), Out(Rand(10, 40)) + FVector(0, 0, -80), FVector(0, 0, -650), Rand(10.f, 16.f), 1.f, 0.f);
			SpawnSprite(TEXT("blase"), FLinearColor(0.8f, 1.f, 1.2f), Feet + FVector(Rand(-60, 60), Rand(-60, 60), Rand(10, 60)), Out(Rand(5, 25)) + FVector(0, 0, Rand(80, 150)), FVector::ZeroVector, Rand(10.f, 22.f), Rand(1.2f, 1.8f), 0.f);
		}
		for (int32 i = 0; i < 6; ++i)
		{
			SpawnSprite(TEXT("schaum"), FLinearColor(0.85f, 0.95f, 1.1f), Feet + FVector(0, 0, 15), Out(Rand(90, 150)), FVector::ZeroVector, Rand(40.f, 60.f), 1.f, Rand(-60, 60));
		}
	}
	else if (E == TEXT("feuer"))
	{
		for (int32 i = 0; i < N + 6; ++i)
		{
			SpawnSprite(TEXT("funke"), FLinearColor(3.f, 1.f, 0.15f), Feet + FVector(Rand(-50, 50), Rand(-50, 50), Rand(10, 80)), Out(Rand(20, 60)) + FVector(0, 0, Rand(100, 220)), FVector(0, 0, 60), Rand(10.f, 20.f), Rand(0.8f, 1.4f), Rand(-300, 300));
		}
		SpawnSprite(TEXT("glanz"), FLinearColor(3.f, 1.f, 0.2f), Feet + FVector(0, 0, 90), FVector::ZeroVector, FVector::ZeroVector, 110.f * Scale, 0.8f, 0.f);
	}
	else if (E == TEXT("luft"))
	{
		for (int32 i = 0; i < 4; ++i)
		{
			SpawnOrbit(TEXT("wirbel"), FLinearColor(1.f, 1.4f, 1.5f), Feet + FVector(0, 0, 30 + i * 35), 70.f * Scale, 5.f, 50.f, 40.f, 1.4f);
			SpawnOrbit(TEXT("windschliere"), FLinearColor(1.1f, 1.4f, 1.6f), Feet + FVector(0, 0, 50 + i * 40), 90.f * Scale, -4.f, 40.f, 50.f, 1.4f);
		}
		for (int32 i = 0; i < 6; ++i)
		{
			SpawnSprite(TEXT("feder"), FLinearColor::White, Feet + FVector(Rand(-50, 50), Rand(-50, 50), Rand(40, 120)), Out(Rand(30, 70)) + FVector(0, 0, Rand(50, 90)), FVector(0, 0, -15), Rand(16.f, 24.f), 2.f, Rand(-90, 90));
		}
	}
	else
	{
		SpawnDebris(Feet, FMath::RoundToInt(5 * Scale), 80.f * Scale, 320.f);
		for (int32 i = 0; i < N; ++i)
		{
			SpawnSprite(TEXT("glanz"), FLinearColor(1.6f, 1.f, 0.35f), Feet + FVector(Rand(-60, 60), Rand(-60, 60), Rand(10, 60)), Out(Rand(20, 60)) + FVector(0, 0, Rand(20, 60)), FVector::ZeroVector, Rand(30.f, 50.f), 1.2f, 0.f);
			SpawnSprite(TEXT("funke"), FLinearColor(2.f, 1.3f, 0.4f), Feet + FVector(Rand(-40, 40), Rand(-40, 40), Rand(20, 120)), FVector(0, 0, Rand(40, 90)), FVector::ZeroVector, Rand(8.f, 14.f), 1.f, Rand(-120, 120));
		}
	}
}

void UPortalisCombatSubsystem::UpdateElementFx(float DeltaTime)
{
	if (FxPieces.Num() == 0)
	{
		return;
	}
	const double T = FxNow(this);
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const FVector Cam = PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
	for (int32 i = FxPieces.Num() - 1; i >= 0; --i)
	{
		FFxPiece& F = FxPieces[i];
		AActor* A = F.A.Get();
		const float Age = float(T - F.Start);
		if (!A || Age >= F.Dur)
		{
			if (A) { A->Destroy(); }
			FxPieces.RemoveAt(i);
			continue;
		}
		const float U = Age / F.Dur;
		if (F.Kind == 1)
		{
			// Ranke: wächst schnell, bleibt, zieht sich zurück
			const float S = U < 0.3f ? FMath::InterpEaseOut(0.f, 1.f, U / 0.3f, 2.f) : (U > 0.7f ? 1.f - (U - 0.7f) / 0.3f : 1.f);
			const float L = F.Len * S;
			A->SetActorLocation(F.P0 + F.Dir * (L * 0.5f));
			A->SetActorScale3D(FVector(F.Size / 100.f, F.Size / 100.f, FMath::Max(L, 1.f) / 100.f));
			continue;
		}
		FVector Pos;
		if (F.Kind == 2)
		{
			const float Ang = FMath::DegreesToRadians(F.Angle) + F.OrbitSpeed * Age;
			Pos = F.P0 + FVector(FMath::Cos(Ang) * F.Radius, FMath::Sin(Ang) * F.Radius, F.Vel.Z * Age);
		}
		else
		{
			Pos = F.P0 + F.Vel * Age + 0.5f * F.Acc * Age * Age;
		}
		const float Fade = U > 0.65f ? 1.f - (U - 0.65f) / 0.35f : FMath::Min(1.f, U / 0.08f);
		const FVector ToCam = (Cam - Pos).GetSafeNormal();
		const FQuat Q = FQuat::FindBetweenNormals(FVector::UpVector, ToCam) * FQuat(FVector::UpVector, FMath::DegreesToRadians(F.Angle + F.Spin * Age));
		A->SetActorLocationAndRotation(Pos, Q);
		A->SetActorScale3D(FVector(FMath::Max(F.Size * Fade, 0.5f) / 100.f));
	}
}
