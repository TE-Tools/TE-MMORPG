#include "PortalisFilmSubsystem.h"
#include "PortalisCombat.h"
#include "PortalisDayNightSubsystem.h"
#include "PortalisLog.h"
#include "PortalisMMOCamera.h"

#include "AssetCompilingManager.h"
#include "Camera/CameraActor.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "ShaderCompiler.h"
#include "UnrealClient.h"

namespace
{
	constexpr float FilmLength = 30.f;
	constexpr double MaxWait = 900.0;

	float Ease(float A) { return FMath::InterpEaseInOut(0.f, 1.f, FMath::Clamp(A, 0.f, 1.f), 2.f); }

	// Auslöser während der Fahrt: Zeitpunkt (s) → Konsolenbefehle
	struct FAction { float Time; const TCHAR* Commands[3]; };
	const FAction Actions[] = {
		{12.3f, {TEXT("portalis.NaechsterGegner"), TEXT("portalis.Taste 1"), nullptr}},
		{14.4f, {TEXT("portalis.Wut 100"), TEXT("portalis.Taste 3"), nullptr}},
		{16.6f, {TEXT("portalis.Taste 1"), nullptr, nullptr}},
		{18.9f, {TEXT("portalis.ZuMonstern 1"), nullptr, nullptr}},
		{20.6f, {TEXT("portalis.NaechsterGegner"), TEXT("portalis.Taste 2"), nullptr}},
		{22.4f, {TEXT("portalis.Taste 1"), nullptr, nullptr}},
		{23.6f, {TEXT("portalis.Wut 100"), TEXT("portalis.Taste 3"), nullptr}},
	};
}

bool UPortalisFilmSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && FParse::Param(FCommandLine::Get(), TEXT("PortalisFilm")) && Super::ShouldCreateSubsystem(Outer);
}

TStatId UPortalisFilmSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UPortalisFilmSubsystem, STATGROUP_Tickables);
}

void UPortalisFilmSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (IConsoleVariable* DayLen = IConsoleManager::Get().FindConsoleVariable(TEXT("portalis.Tageslaenge")))
	{
		DayLen->Set(0.f); // Zeit steuert der Film selbst
	}
	APortalisMMOCamera::bSuspended = true;
	if (IConsoleVariable* Roam = IConsoleManager::Get().FindConsoleVariable(TEXT("portalis.MonsterStreifen")))
	{
		Roam->Set(false); // Monster bleiben für die Aufnahme am Lager
	}
	UE_LOG(LogPortalis, Display, TEXT("[Film] wartet auf Shader und Assets"));
}

FVector UPortalisFilmSubsystem::Camp() const
{
	return CampCenter;
}

void UPortalisFilmSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!World || !PC || !Pawn)
	{
		return;
	}
	if (UPortalisDayNightSubsystem* DN = World->GetSubsystem<UPortalisDayNightSubsystem>())
	{
		DN->SetTimeOfDay(15.5f + 1.0f * FilmTime / FilmLength); // warmes Nachmittagslicht (Sonnenuntergang wäre zu dunkel)
	}

	if (!bRolling)
	{
		// Wie die Bilder-Tour: erst filmen, wenn Shader und Assets 45 s am Stück fertig sind
		WaitTime += FApp::GetDeltaTime() > 0.0 ? FApp::GetDeltaTime() : DeltaTime;
		const int32 Busy = (GShaderCompilingManager ? GShaderCompilingManager->GetNumRemainingJobs() : 0) + FAssetCompilingManager::Get().GetNumRemainingAssets();
		if (Busy > 0)
		{
			IdleSince = -1.0;
		}
		else if (IdleSince < 0.0)
		{
			IdleSince = WaitTime;
		}
		if ((IdleSince >= 0.0 && WaitTime - IdleSince > 45.0) || WaitTime > MaxWait)
		{
			Anchor = Pawn->GetActorLocation();
			if (UPortalisCombatSubsystem* C = World->GetSubsystem<UPortalisCombatSubsystem>())
			{
				CampCenter = C->GetCampLocation(0) + FVector(0, 0, 100);
			}
			Camera = World->SpawnActor<ACameraActor>(Anchor, FRotator::ZeroRotator);
			PC->SetViewTarget(Camera.Get());
			bRolling = true;
			UE_LOG(LogPortalis, Display, TEXT("[Film] Aufnahme beginnt nach %.0f s Wartezeit"), WaitTime);
		}
		return;
	}

	for (int32 i = 0; i < UE_ARRAY_COUNT(Actions); ++i)
	{
		if (FilmTime >= Actions[i].Time && !FiredActions.Contains(i))
		{
			FiredActions.Add(i);
			for (const TCHAR* Cmd : Actions[i].Commands)
			{
				if (Cmd)
				{
					GEngine->Exec(World, Cmd);
				}
			}
		}
	}
	Shoot(FilmTime);

	const FString File = FPaths::ProjectSavedDir() / FString::Printf(TEXT("Film/frame_%05d.png"), Frame++);
	FScreenshotRequest::RequestScreenshot(File, false, false);
	FilmTime += DeltaTime;
	if (FilmTime > FilmLength)
	{
		UE_LOG(LogPortalis, Display, TEXT("[Film] fertig: %d Bilder"), Frame);
		FPlatformMisc::RequestExit(false, TEXT("PortalisFilm"));
	}
}

void UPortalisFilmSubsystem::Shoot(float T)
{
	ACameraActor* Cam = Camera.Get();
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!Cam || !Pawn)
	{
		return;
	}
	const FVector Village(2330.0, 2830.0, Anchor.Z + 200.0);   // Dorfmitte (WorldBuilder)
	const FVector Player = Pawn->GetActorLocation() + FVector(0, 0, 60);
	FVector Eye;
	FVector Look;

	if (T < 7.f)            // 1. Luftflug über das Dorf, sinkend
	{
		const float A = Ease(T / 7.f);
		const float Angle = FMath::DegreesToRadians(200.f + 50.f * A);
		const float Radius = FMath::Lerp(11000.f, 5000.f, A);
		Eye = Village + FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, FMath::Lerp(5500.f, 1500.f, A));
		Look = Village;
	}
	else if (T < 12.f)      // 2. Heranfahrt an die Figur
	{
		const float A = Ease((T - 7.f) / 5.f);
		Eye = FMath::Lerp(Anchor + FVector(-2200, -1600, 900), Anchor + FVector(-480, -260, 220), A);
		Look = Player;
	}
	else if (T < 19.f)      // 3. Kampf: langsamer Kreis um die Figur
	{
		const float A = (T - 12.f) / 7.f;
		const float Angle = FMath::DegreesToRadians(210.f + 110.f * A);
		Eye = Player + FVector(FMath::Cos(Angle) * 520.f, FMath::Sin(Angle) * 520.f, 170.f);
		Look = Player + FVector(0, 0, -20);
	}
	else if (T < 25.f)      // 4. Monsterlager: Ansturm und Kampf, Kamera seitlich mitfahrend
	{
		const float A = (T - 19.f) / 6.f;
		const FVector ToCamp = (CampCenter - Player).GetSafeNormal2D();
		const FVector Side = FVector::CrossProduct(ToCamp, FVector::UpVector);
		Eye = Player - ToCamp * FMath::Lerp(700.f, 450.f, A) + Side * 420.f + FVector(0, 0, 230);
		Look = FMath::Lerp(Player, CampCenter, 0.3f);
		Look.Z = FMath::Max(Look.Z, Player.Z);   // nicht auf den Boden blicken
	}
	else                    // 5. Aufstieg in den Abendhimmel, Blick über das Land zum Dorf
	{
		const float A = Ease((T - 25.f) / 5.f);
		Eye = CampCenter + FVector(0, 0, FMath::Lerp(500.f, 6000.f, A)) - (Village - CampCenter).GetSafeNormal2D() * FMath::Lerp(800.f, 3000.f, A);
		Look = FMath::Lerp(CampCenter, Village + FVector(0, 0, 1500), A);
	}
	// Hindernisse (Bäume, Häuser) zwischen Ziel und Kamera: Kamera heranziehen, damit sie nicht im Laub steckt
	if (T >= 7.f && T < 19.f)
	{
		FHitResult Hit;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(PortalisFilmCam), true, Pawn);
		if (GetWorld()->SweepSingleByChannel(Hit, Look, Eye, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(25.f), Q))
		{
			Eye = Hit.Location;
		}
	}
	Cam->SetActorLocationAndRotation(Eye, (Look - Eye).Rotation());
}
