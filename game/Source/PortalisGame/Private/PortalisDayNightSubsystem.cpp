#include "PortalisDayNightSubsystem.h"
#include "PortalisCharacters.h"
#include "PortalisLog.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"

namespace
{
	TAutoConsoleVariable<float> CVarDayLength(
		TEXT("portalis.Tageslaenge"), 30.f,
		TEXT("Minuten Echtzeit pro Spieltag (0 = Zeit anhalten)"));
	TAutoConsoleVariable<float> CVarStartTime(
		TEXT("portalis.Startzeit"), 9.5f,
		TEXT("Uhrzeit beim Start der Karte (Stunden)"));

	FAutoConsoleCommandWithWorldAndArgs CmdSetTime(
		TEXT("portalis.Zeit"),
		TEXT("Uhrzeit setzen, z. B. portalis.Zeit 18.5"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (World && Args.Num() > 0)
			{
				if (UPortalisDayNightSubsystem* DN = World->GetSubsystem<UPortalisDayNightSubsystem>())
				{
					DN->SetTimeOfDay(FCString::Atof(*Args[0]));
				}
			}
		}));

	// Einfaches Sonnenmodell für mittlere Breiten: Aufgang 6 Uhr, Untergang 18 Uhr, Mittagshöhe 58°.
	constexpr float MaxElevation = 58.f;
	constexpr float MoonIntensity = 2.0f;  // lux, kühles Mondlicht (hell genug zum Spielen)
}

bool UPortalisDayNightSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && !PortalisCharacters::IsMenuWorld(World) && Super::ShouldCreateSubsystem(Outer);
}

TStatId UPortalisDayNightSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UPortalisDayNightSubsystem, STATGROUP_Tickables);
}

void UPortalisDayNightSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (InWorld.GetNetMode() == NM_DedicatedServer)
	{
		return; // Server braucht kein Licht
	}

	for (TActorIterator<ADirectionalLight> It(&InWorld); It; ++It)
	{
		UDirectionalLightComponent* C = Cast<UDirectionalLightComponent>(It->GetLightComponent());
		if (C && (!Sun.IsValid() || C->IsUsedAsAtmosphereSunLight()))
		{
			Sun = *It;
		}
	}
	for (TActorIterator<ASkyLight> It(&InWorld); It; ++It)
	{
		SkyLight = *It;
		break;
	}
	if (!Sun.IsValid())
	{
		UE_LOG(LogPortalis, Warning, TEXT("Tagesablauf: kein Sonnenlicht in der Karte"));
		return;
	}

	UDirectionalLightComponent* SunC = CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
	SunC->SetMobility(EComponentMobility::Movable);
	SunC->SetAtmosphereSunLight(true);
	SunC->SetAtmosphereSunLightIndex(0);
	SunIntensity = SunC->Intensity;

	// Mond als zweites, schwaches Atmosphärenlicht
	FActorSpawnParameters Params;
	Params.ObjectFlags |= RF_Transient;
	ADirectionalLight* MoonActor = InWorld.SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
	if (MoonActor)
	{
		UDirectionalLightComponent* MC = CastChecked<UDirectionalLightComponent>(MoonActor->GetLightComponent());
		MC->SetMobility(EComponentMobility::Movable);
		MC->SetAtmosphereSunLight(true);
		MC->SetAtmosphereSunLightIndex(1);
		MC->SetLightColor(FLinearColor(0.62f, 0.72f, 1.0f));
		MC->SetIntensity(0.f);
		MC->SetCastShadows(false); // Mondschatten kosten zu viel Leistung
		MC->SetVisibility(false);
		Moon = MoonActor;
	}

	if (SkyLight.IsValid() && SkyLight->GetLightComponent())
	{
		SkyLight->GetLightComponent()->SetMobility(EComponentMobility::Movable);
	}

	TimeOfDay = FMath::Fmod(CVarStartTime.GetValueOnGameThread(), 24.f);
	bReady = true;
	Apply();
	UE_LOG(LogPortalis, Display, TEXT("Tagesablauf aktiv: Sonne %s, Start %.1f Uhr, %.0f min pro Tag"),
		*Sun->GetName(), TimeOfDay, CVarDayLength.GetValueOnGameThread());
}

void UPortalisDayNightSubsystem::SetTimeOfDay(float Hours)
{
	TimeOfDay = FMath::Fmod(FMath::Fmod(Hours, 24.f) + 24.f, 24.f);
	LastCaptureTime = -100.f; // Himmelslicht sofort neu erfassen
	RecaptureTimer = 10.f;
	Apply();
}

void UPortalisDayNightSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bReady || !Sun.IsValid())
	{
		return;
	}
	const float DayMinutes = CVarDayLength.GetValueOnGameThread();
	if (DayMinutes > 0.f)
	{
		TimeOfDay = FMath::Fmod(TimeOfDay + DeltaTime * 24.f / (DayMinutes * 60.f), 24.f);
		Apply();
	}

	// Himmelslicht regelmäßig neu erfassen, damit Umgebungslicht zur Tageszeit passt
	// Nur neu erfassen, wenn sich die Uhrzeit um mehr als 10 Spielminuten geändert hat
	RecaptureTimer += DeltaTime;
	if (RecaptureTimer > 1.f && FMath::Abs(TimeOfDay - LastCaptureTime) > 0.17f && SkyLight.IsValid() && SkyLight->GetLightComponent())
	{
		RecaptureTimer = 0.f;
		LastCaptureTime = TimeOfDay;
		if (!SkyLight->GetLightComponent()->bRealTimeCapture)
		{
			SkyLight->GetLightComponent()->RecaptureSky();
		}
	}
}

void UPortalisDayNightSubsystem::Apply()
{
	// Tagbogen: 6 Uhr Osten am Horizont, 12 Uhr Süden oben, 18 Uhr Westen am Horizont
	const float DayPhase = (TimeOfDay - 6.f) / 12.f;                  // 0..1 am Tag, 1..2 in der Nacht
	const float Elevation = MaxElevation * FMath::Sin(PI * DayPhase);  // negativ = unter dem Horizont
	const float Azimuth = 90.f + 180.f * DayPhase;                     // Grad, 90 = Osten

	// Licht zeigt von der Sonne zum Boden
	Sun->SetActorRotation(FRotator(-Elevation, Azimuth + 180.f, 0.f));
	const float DayFactor = FMath::Clamp((Elevation + 2.f) / 8.f, 0.f, 1.f); // weicher Übergang in der Dämmerung
	Sun->GetLightComponent()->SetIntensity(SunIntensity * SunScale * DayFactor);
	// Unsichtbare Lichter kosten keine Schattenberechnung
	Sun->GetLightComponent()->SetVisibility(DayFactor > 0.f);

	if (Moon.IsValid())
	{
		// Mond grob gegenüber der Sonne
		Moon->SetActorRotation(FRotator(Elevation * 0.8f, Azimuth, 0.f));
		Moon->GetLightComponent()->SetIntensity(MoonIntensity * (1.f - DayFactor));
		Moon->GetLightComponent()->SetVisibility(DayFactor < 1.f);
	}
}
