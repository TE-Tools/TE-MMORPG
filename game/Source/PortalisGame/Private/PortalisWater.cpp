#include "PortalisWater.h"
#include "PortalisCharacters.h"
#include "PortalisCombat.h"
#include "PortalisLog.h"
#include "PortalisUnit.h"

#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "DefaultMovementSet/InstantMovementEffects/BasicInstantMovementEffects.h"
#include "GameFramework/Pawn.h"
#include "MoverComponent.h"
#include "MoverSimulationTypes.h"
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
	// Prüflauf (-PortalisAtemTest=x;y in Metern): Figur nach 15 s dorthin setzen und alle 5 s Atem und Leben protokollieren
	{
		static FString TestPos;
		static bool bParsed = false, bMoved = false;
		static double NextLog = 0.0;
		if (!bParsed)
		{
			bParsed = true;
			FParse::Value(FCommandLine::Get(), TEXT("PortalisAtemTest="), TestPos);
		}
		const double Now = GetWorld()->GetTimeSeconds();
		if (!TestPos.IsEmpty())
		{
			if (!bMoved && Now > 15.0)
			{
				bMoved = true;
				FString X, Y;
				TestPos.Split(TEXT(";"), &X, &Y);
				// Meeresboden suchen und die Figur daraufstellen (Mitte der Figur 95 cm über dem Boden)
				FVector Target(FCString::Atof(*X) * 100.f, FCString::Atof(*Y) * 100.f, 0.f);
				FHitResult Floor;
				FCollisionQueryParams FQ(SCENE_QUERY_STAT(PortalisAtemTest), false, Pawn);
				const bool bFloor = GetWorld()->LineTraceSingleByChannel(Floor, Target + FVector(0, 0, 3000), Target - FVector(0, 0, 5000), ECC_Visibility, FQ);
				Target.Z = (bFloor ? Floor.ImpactPoint.Z : -300.f) + 95.f;
				const_cast<APawn*>(Pawn)->TeleportTo(Target, Pawn->GetActorRotation(), false, true);
				UE_LOG(LogPortalis, Display, TEXT("[Atemtest] Figur nach (%s, %s) gesetzt, Boden %s bei %.0f cm"), *X, *Y,
					bFloor && Floor.GetActor() ? *Floor.GetActor()->GetName() : TEXT("?"), bFloor ? Floor.ImpactPoint.Z : 0.f);
				NextLog = Now;
			}
			if (bMoved && Now >= NextLog)
			{
				NextLog = Now + 5.0;
				UE_LOG(LogPortalis, Display, TEXT("[Atemtest] t=%.0f s  Figur z=%.0f cm  schwimmt=%d  unter Wasser=%d  Atem=%.0f %%  Leben=%.0f/%.0f"),
					Now, Pawn->GetActorLocation().Z, bSwimming ? 1 : 0, bUnderwater ? 1 : 0, Breath * 100.f, Me->Health, Me->MaxHealth);
			}
		}
	}
	// Schwimmen (Thomas 06.12.: „automatisch schwimmen, wenn man ins Wasser geht“). Die Spielfigur bewegt sich mit Mover;
	// dessen Schwimm-Modus braucht das große Wasser-Plugin. Darum wie beim Klettern: im tiefen Wasser in den Flugmodus
	// (kein Fallen) und die Figur auf Schwimmhöhe halten – Kopf und Schultern über dem Wasser. Wird es flach, läuft sie wieder.
	{
		APawn* P = const_cast<APawn*>(Pawn);
		UMoverComponent* Mover = P->FindComponentByClass<UMoverComponent>();
		const FVector Loc = P->GetActorLocation();
		float S = 0.f;
		bool bWantSwim = bSwimming;
		float SwimZ = 0.f;
		if (Mover && SurfaceAt(Loc, S))
		{
			SwimZ = S - 45.f;
			FHitResult Floor;
			FCollisionQueryParams FQ(SCENE_QUERY_STAT(PortalisSwim), false, P);
			const float FloorZ = GetWorld()->LineTraceSingleByChannel(Floor, Loc + FVector(0, 0, 50), Loc - FVector(0, 0, 5000), ECC_Visibility, FQ)
				? Floor.ImpactPoint.Z : -1000000.f;
			const float StandZ = FloorZ + 95.f;   // Mitte der Figur, wenn sie auf dem Grund steht
			if (!bSwimming && StandZ < SwimZ - 5.f && Loc.Z < SwimZ + 10.f)
			{
				bWantSwim = true;
			}
			else if (bSwimming && StandZ > SwimZ + 15.f)
			{
				bWantSwim = false;
			}
		}
		else
		{
			bWantSwim = false;
		}
		if (bWantSwim != bSwimming && Mover)
		{
			bSwimming = bWantSwim;
			Mover->QueueNextMode(bSwimming ? DefaultModeNames::Flying : DefaultModeNames::Falling);
			UE_LOG(LogPortalis, Display, TEXT("[Wasser] Spieler %s"), bSwimming ? TEXT("schwimmt") : TEXT("hat wieder Grund unter den Füßen"));
		}
		if (bSwimming && Mover)
		{
			if (Mover->GetMovementModeName() != DefaultModeNames::Flying)
			{
				Mover->QueueNextMode(DefaultModeNames::Flying);   // z. B. nach einem Sprung
			}
			if (FMath::Abs(Loc.Z - SwimZ) > 8.f)
			{
				TSharedPtr<FTeleportEffect> T = MakeShared<FTeleportEffect>();
				T->TargetLocation = FVector(Loc.X, Loc.Y, FMath::FInterpTo(Loc.Z, SwimZ, DeltaTime, 6.f));
				Mover->QueueInstantMovementEffect(T);
			}
		}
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
