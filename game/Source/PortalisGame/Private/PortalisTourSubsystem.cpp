#include "PortalisTourSubsystem.h"
#include "PortalisLog.h"

#include "Camera/CameraActor.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/KismetMathLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ShaderCompiler.h"
#include "AssetCompilingManager.h"
#include "UnrealClient.h"

namespace
{
	const TCHAR* TourFlag = TEXT("PortalisTour");
	constexpr double SettleSeconds = 20.0;       // Texturen und Nanite nachladen lassen
	constexpr double PositionSeconds = 4.0;      // nach Kamerawechsel
	constexpr double CaptureSeconds = 2.0;       // Screenshot schreiben lassen
	constexpr double MaxShaderWaitSeconds = 4.0 * 3600.0;
}

bool UPortalisTourSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	return FParse::Param(FCommandLine::Get(), TourFlag) && Super::ShouldCreateSubsystem(Outer);
}

void UPortalisTourSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (!InWorld.IsGameWorld())
	{
		return;
	}

	Shots = {
		{TEXT("01_spielerkamera"), FVector::ZeroVector, FRotator::ZeroRotator, false},
		{TEXT("02_hinter_dem_spieler"), FVector(-450, 0, 180), FRotator::ZeroRotator, true},
		{TEXT("03_ueberblick"), FVector(-3500, -3500, 2500), FRotator::ZeroRotator, true},
		{TEXT("04_blick_nord"), FVector(0, 0, 250), FRotator(-4, 0, 0), false},
		{TEXT("05_blick_ost"), FVector(0, 0, 250), FRotator(-4, 90, 0), false},
		{TEXT("06_blick_sued"), FVector(0, 0, 250), FRotator(-4, 180, 0), false},
		{TEXT("07_blick_west"), FVector(0, 0, 250), FRotator(-4, 270, 0), false},
	};

	Report(FString::Printf(TEXT("Tour gestartet auf Karte %s"), *InWorld.GetMapName()));
	TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UPortalisTourSubsystem::Tick));
}

void UPortalisTourSubsystem::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
	Super::Deinitialize();
}

void UPortalisTourSubsystem::Report(const FString& Line)
{
	UE_LOG(LogPortalis, Display, TEXT("[Tour] %s"), *Line);
	ReportLines.Add(Line);
	const FString Path = FPaths::ProjectSavedDir() / TEXT("Rundgang/tour.txt");
	FFileHelper::SaveStringArrayToFile(ReportLines, *Path, FFileHelper::EEncodingOptions::ForceUTF8);
}

void UPortalisTourSubsystem::BeginShot()
{
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC)
	{
		return;
	}
	const FShot& Shot = Shots[ShotIndex];
	if (Shot.Name.StartsWith(TEXT("01_")))
	{
		// Originale Spielerkamera
		if (APawn* Pawn = PC->GetPawn())
		{
			PC->SetViewTarget(Pawn);
		}
		return;
	}
	if (!Camera.IsValid())
	{
		Camera = World->SpawnActor<ACameraActor>(Anchor, FRotator::ZeroRotator);
	}
	const FVector Location = Anchor + Shot.Offset;
	const FRotator Rotation = Shot.bLookAtPlayer
		? UKismetMathLibrary::FindLookAtRotation(Location, Anchor + FVector(0, 0, 90))
		: Shot.Rotation;
	Camera->SetActorLocationAndRotation(Location, Rotation);
	PC->SetViewTarget(Camera.Get());
}

bool UPortalisTourSubsystem::Tick(float DeltaSeconds)
{
	TotalTime += DeltaSeconds;
	PhaseTime += DeltaSeconds;

	switch (Phase)
	{
	case EPhase::WaitForShaders:
	{
		// Fertig erst, wenn Shader UND Assets (Texturen, Meshes aus älteren Versionen) 60 s am Stück fertig sind.
		const int32 Shaders = GShaderCompilingManager ? GShaderCompilingManager->GetNumRemainingJobs() : 0;
		const int32 Assets = FAssetCompilingManager::Get().GetNumRemainingAssets();
		static double LastNote = -1000.0;
		static double IdleSince = -1.0;
		if (TotalTime - LastNote > 60.0)
		{
			LastNote = TotalTime;
			Report(FString::Printf(TEXT("Warte: noch %d Shader, %d Assets (nach %.0f s)"), Shaders, Assets, TotalTime));
		}
		if (Shaders > 0 || Assets > 0)
		{
			IdleSince = -1.0;
		}
		else if (IdleSince < 0.0)
		{
			IdleSince = TotalTime;
		}
		if ((IdleSince >= 0.0 && TotalTime - IdleSince > 60.0) || TotalTime > MaxShaderWaitSeconds)
		{
			Report(FString::Printf(TEXT("Shader und Assets fertig nach %.0f s"), TotalTime));
			Phase = EPhase::Settle;
			PhaseTime = 0.0;
		}
		break;
	}
	case EPhase::Settle:
		if (PhaseTime > SettleSeconds * 0.5)
		{
			FrameTimeSum += DeltaSeconds;
			++FrameCount;
		}
		if (PhaseTime > SettleSeconds)
		{
			if (FrameCount > 0)
			{
				const double AvgMs = 1000.0 * FrameTimeSum / FrameCount;
				Report(FString::Printf(TEXT("Bildrate an der Spielerkamera: %.1f FPS (%.1f ms je Bild)"), 1000.0 / AvgMs, AvgMs));
			}
			UWorld* World = GetWorld();
			APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
			if (APawn* Pawn = PC ? PC->GetPawn() : nullptr)
			{
				Anchor = Pawn->GetActorLocation();
				Report(FString::Printf(TEXT("Spieler bei %s, Figur %s"), *Anchor.ToCompactString(), *Pawn->GetClass()->GetName()));
			}
			else
			{
				Report(TEXT("WARNUNG: keine Spielfigur gefunden"));
			}
			Phase = EPhase::Positioning;
			PhaseTime = 0.0;
			BeginShot();
		}
		break;
	case EPhase::Positioning:
		if (PhaseTime > PositionSeconds)
		{
			const FString File = FPaths::ProjectSavedDir() / TEXT("Rundgang/Screenshots") / (Shots[ShotIndex].Name + TEXT(".png"));
			FScreenshotRequest::RequestScreenshot(File, false, false);
			Report(FString::Printf(TEXT("Screenshot %s"), *File));
			Phase = EPhase::Capture;
			PhaseTime = 0.0;
		}
		break;
	case EPhase::Capture:
		if (PhaseTime > CaptureSeconds)
		{
			if (++ShotIndex < Shots.Num())
			{
				Phase = EPhase::Positioning;
				PhaseTime = 0.0;
				BeginShot();
			}
			else
			{
				Report(FString::Printf(TEXT("Tour fertig nach %.0f s"), TotalTime));
				Phase = EPhase::Done;
				FPlatformMisc::RequestExit(false, TEXT("PortalisTour"));
				return false;
			}
		}
		break;
	case EPhase::Done:
		return false;
	}
	return true;
}
