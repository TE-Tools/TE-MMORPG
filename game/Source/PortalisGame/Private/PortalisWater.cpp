#include "PortalisWater.h"
#include "PortalisCharacters.h"
#include "PortalisCombat.h"
#include "PortalisLog.h"
#include "PortalisUnit.h"

#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

bool UPortalisWaterSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && !PortalisCharacters::IsMenuWorld(World) && Super::ShouldCreateSubsystem(Outer);
}

void UPortalisWaterSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	Load();
}

void UPortalisWaterSubsystem::Load() const
{
	if (bLoaded)
	{
		return;
	}
	bLoaded = true;
	const UWorld& InWorld = *GetWorld();
	Areas.Reset();
	FString Text;
	const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../content-data/grafik/wasser.json"));
	TSharedPtr<FJsonObject> Root;
	if (!FFileHelper::LoadFileToString(Text, *File) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid())
	{
		return;
	}
	const TSharedPtr<FJsonObject>* Maps = nullptr;
	if (!Root->TryGetObjectField(TEXT("karten"), Maps))
	{
		return;
	}
	const FString MapName = InWorld.GetMapName();   // im Editor mit Vorsilbe (UEDPIE_0_…)
	for (const TPair<FString, TSharedPtr<FJsonValue>>& KV : (*Maps)->Values)
	{
		if (!MapName.EndsWith(KV.Key))
		{
			continue;
		}
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (!KV.Value->TryGetArray(List))
		{
			continue;
		}
		for (const TSharedPtr<FJsonValue>& V : *List)
		{
			const TSharedPtr<FJsonObject>* O = nullptr;
			if (!V->TryGetObject(O))
			{
				continue;
			}
			FArea A;
			A.Z = (float)(*O)->GetNumberField(TEXT("hoehe")) * 100.f;
			FString Kind;
			A.bSea = (*O)->TryGetStringField(TEXT("art"), Kind) && Kind == TEXT("meer");
			const TArray<TSharedPtr<FJsonValue>>* C = nullptr;
			if (!A.bSea && (*O)->TryGetArrayField(TEXT("mitte"), C) && C->Num() >= 2)
			{
				A.Center = FVector2D((*C)[0]->AsNumber(), (*C)[1]->AsNumber()) * 100.0;
				A.Radius = (float)(*O)->GetNumberField(TEXT("radius")) * 100.f;
			}
			Areas.Add(A);
		}
	}
	UE_LOG(LogPortalis, Display, TEXT("[Wasser] %s: %d Wasserflächen"), *MapName, Areas.Num());
}

bool UPortalisWaterSubsystem::SurfaceAt(const FVector& Pos, float& OutZ) const
{
	Load();
	bool bAny = false;
	for (const FArea& A : Areas)
	{
		if (A.bSea || FVector2D::Distance(FVector2D(Pos.X, Pos.Y), A.Center) <= A.Radius)
		{
			OutZ = bAny ? FMath::Max(OutZ, A.Z) : A.Z;
			bAny = true;
		}
	}
	return bAny;
}

bool UPortalisWaterSubsystem::SurfaceAt(const UWorld* World, const FVector& Pos, float& OutZ)
{
	const UPortalisWaterSubsystem* W = World ? World->GetSubsystem<UPortalisWaterSubsystem>() : nullptr;
	return W && W->SurfaceAt(Pos, OutZ);
}

void UPortalisWaterSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (Areas.Num() == 0)
	{
		Breath = 1.f;
		bUnderwater = false;
		return;
	}
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	UPortalisCombatSubsystem* Combat = GetWorld()->GetSubsystem<UPortalisCombatSubsystem>();
	UPortalisUnitComponent* Me = Combat ? Combat->GetPlayerUnit() : nullptr;
	if (!Pawn || !Me || !Me->IsAlive())
	{
		Breath = 1.f;
		bUnderwater = false;
		return;
	}
	// Kopf ≈ Augenhöhe: Mitte der Figur + 65 cm
	const FVector Head = Pawn->GetActorLocation() + FVector(0, 0, 65.f);
	float Surface = 0.f;
	const bool bNow = SurfaceAt(Head, Surface) && Head.Z < Surface;
	if (bNow != bUnderwater)
	{
		UE_LOG(LogPortalis, Display, TEXT("[Wasser] Spieler %s (Kopf %.0f cm, Wasser %.0f cm)"), bNow ? TEXT("taucht unter") : TEXT("taucht auf"), Head.Z, Surface);
		bUnderwater = bNow;
		NextDrown = GetWorld()->GetTimeSeconds() + 2.0;
	}
	if (bUnderwater)
	{
		Breath = FMath::Max(0.f, Breath - DeltaTime / BreathSeconds);
		const double Now = GetWorld()->GetTimeSeconds();
		if (Breath <= 0.f && Now >= NextDrown)
		{
			NextDrown = Now + 2.0;
			Me->ApplyDamage(FMath::Max(1.f, Me->MaxHealth * 0.06f));   // langsam ertrinken: etwa 35 s bis zum Tod
		}
	}
	else
	{
		Breath = FMath::Min(1.f, Breath + DeltaTime / 6.f);   // in 6 s wieder voll
	}
}
