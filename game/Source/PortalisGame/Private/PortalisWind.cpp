#include "PortalisWind.h"
#include "PortalisLog.h"

#include "EngineUtils.h"
#include "GameFramework/Actor.h"

void UPortalisWindSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	Rotors.Reset();
	static const FName Tag(TEXT("Windrad"));
	for (TActorIterator<AActor> It(&InWorld); It; ++It)
	{
		if (It->ActorHasTag(Tag))
		{
			// Teile eines Windrads stehen an derselben Stelle – gleiche Geschwindigkeit je Ort, verschieden je Windrad
			const FVector L = It->GetActorLocation();
			const uint32 Hash = GetTypeHash(FIntVector(FMath::RoundToInt(L.X / 50.f), FMath::RoundToInt(L.Y / 50.f), FMath::RoundToInt(L.Z / 50.f)));
			FRotor R;
			R.Actor = *It;
			R.DegPerSecond = 45.f + (Hash % 40);
			R.Phase = (Hash % 628) / 100.f;
			Rotors.Add(R);
		}
	}
	if (Rotors.Num() > 0)
	{
		UE_LOG(LogPortalis, Display, TEXT("[Wind] %d Windradflügel drehen sich"), Rotors.Num());
	}
}

void UPortalisWindSubsystem::Tick(float DeltaSeconds)
{
	Time += DeltaSeconds;
	for (const FRotor& R : Rotors)
	{
		if (AActor* A = R.Actor.Get())
		{
			// Böen: Geschwindigkeit schwankt langsam zwischen 60 % und 140 %
			const float Gust = 1.f + 0.4f * FMath::Sin(Time * 0.35 + R.Phase);
			A->AddActorLocalRotation(FRotator(0.f, 0.f, R.DegPerSecond * Gust * DeltaSeconds));
		}
	}
}
