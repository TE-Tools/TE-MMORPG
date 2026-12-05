#include "PortalisStyle.h"

#include "PortalisDayNightSubsystem.h"
#include "PortalisLog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	TSharedPtr<FJsonObject> ReadStyle(const FString& Map)
	{
		FString Text;
		const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../content-data/grafik") / (TEXT("stil-") + Map.ToLower() + TEXT(".json")));
		if (!FFileHelper::LoadFileToString(Text, *File))
		{
			return nullptr;
		}
		TSharedPtr<FJsonObject> Obj;
		return FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Obj) ? Obj : nullptr;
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

	/** Nebel der Karte: vorherige Werte merken, damit portalis.Stil 0 alles zurückstellt. */
	struct FFogBefore
	{
		TWeakObjectPtr<UExponentialHeightFogComponent> Fog;
		float Density = 0.f, Falloff = 0.f, Start = 0.f;
		FLinearColor Color;
	};
	FFogBefore GFog;
	TSharedPtr<FJsonObject> GFogWanted;

	FAutoConsoleCommandWithWorldAndArgs CmdStyle(TEXT("portalis.Stil"), TEXT("Bildstimmung des Gebiets an (1) oder aus (0) – zum Vergleichen"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UPortalisStyleSubsystem* S = World ? World->GetSubsystem<UPortalisStyleSubsystem>() : nullptr)
			{
				S->SetEnabled(Args.Num() == 0 || Args[0] != TEXT("0"));
			}
		}));
}

bool UPortalisStyleSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && !IsRunningDedicatedServer() && Super::ShouldCreateSubsystem(Outer);
}

void UPortalisStyleSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	const TSharedPtr<FJsonObject> Style = ReadStyle(InWorld.GetMapName());
	if (!Style.IsValid())
	{
		return;
	}
	bool bActive = true;
	Style->TryGetBoolField(TEXT("aktiv"), bActive);
	if (!bActive)
	{
		return;
	}

	// Farbstimmung: unbegrenzte Nachbearbeitung mit hoher Priorität über der Karte
	const TSharedPtr<FJsonObject>* PostPtr = nullptr;
	Style->TryGetObjectField(TEXT("nachbearbeitung"), PostPtr);
	const TSharedPtr<FJsonObject> Post = PostPtr ? *PostPtr : nullptr;
	FActorSpawnParameters P;
	P.ObjectFlags |= RF_Transient;
	Volume = InWorld.SpawnActor<APostProcessVolume>(P);
	if (Volume)
	{
		Volume->bUnbound = true;
		Volume->Priority = 50.f;
		FPostProcessSettings& S = Volume->Settings;
		const float Sat = Num(Post, TEXT("saettigung"), 1.0);
		S.bOverride_ColorSaturation = true;
		S.ColorSaturation = FVector4(1, 1, 1, Sat);
		S.bOverride_ColorContrast = true;
		S.ColorContrast = FVector4(1, 1, 1, Num(Post, TEXT("kontrast"), 1.0));
		S.bOverride_WhiteTemp = true;
		S.WhiteTemp = Num(Post, TEXT("weissabgleich"), 6500.0);
		// Schatten aufhellen (nicht schwarz absaufen lassen), Lichter leicht dämpfen (nicht ausgewaschen)
		S.bOverride_ColorGainShadows = true;
		S.ColorGainShadows = FVector4(1, 1, 1, Num(Post, TEXT("schattenAufhellen"), 1.0));
		S.bOverride_ColorSaturationShadows = true;
		S.ColorSaturationShadows = FVector4(1, 1, 1, Num(Post, TEXT("schattenSaettigung"), 1.0));
		S.bOverride_ColorGainHighlights = true;
		S.ColorGainHighlights = FVector4(1, 1, 1, Num(Post, TEXT("lichterDaempfen"), 1.0));
		// Farbton der hellen Flächen (z. B. sonnige Wiese weniger gelb): [r, g, b]
		const TArray<TSharedPtr<FJsonValue>>* Tint = nullptr;
		if (Post.IsValid() && Post->TryGetArrayField(TEXT("lichterFarbton"), Tint) && Tint->Num() == 3)
		{
			S.ColorGainHighlights = FVector4((*Tint)[0]->AsNumber(), (*Tint)[1]->AsNumber(), (*Tint)[2]->AsNumber(), S.ColorGainHighlights.W);
		}
		S.bOverride_ColorGain = true;
		S.ColorGain = FVector4(1, 1, 1, Num(Post, TEXT("gesamtHelligkeit"), 1.0));
		// Bis zu welcher Helligkeit etwas als Schatten gilt (Standard 0,09 – dann wirken die Schatten-Regler kaum)
		S.bOverride_ColorCorrectionShadowsMax = true;
		S.ColorCorrectionShadowsMax = Num(Post, TEXT("schattenBereich"), 0.09);
		// Belichtung bewusst NICHT überschreiben: die Karte nutzt feste Belichtung, ein eigener Wert ersetzt ihren (Bild wird schwarz)
		S.bOverride_BloomIntensity = true;
		S.BloomIntensity = Num(Post, TEXT("bloom"), 0.675);
		S.bOverride_VignetteIntensity = true;
		S.VignetteIntensity = Num(Post, TEXT("vignette"), 0.4);
	}

	SkyScale = Num(Style, TEXT("himmelslicht"), 1.0);
	SunScale = Num(Style, TEXT("sonne"), 1.0);

	// Ferndunst: vorhandenen Nebel der Karte nehmen, sonst einen anlegen
	const TSharedPtr<FJsonObject>* FogPtr = nullptr;
	if (Style->TryGetObjectField(TEXT("nebel"), FogPtr) && FogPtr)
	{
		GFogWanted = *FogPtr;
		UExponentialHeightFogComponent* Fog = nullptr;
		for (TActorIterator<AExponentialHeightFog> It(&InWorld); It; ++It)
		{
			Fog = It->GetComponent();
			break;
		}
		if (!Fog)
		{
			if (AExponentialHeightFog* F = InWorld.SpawnActor<AExponentialHeightFog>(P))
			{
				Fog = F->GetComponent();
				Fog->SetFogDensity(0.f);
				bFogSpawned = true;
			}
		}
		if (Fog)
		{
			GFog.Fog = Fog;
			GFog.Density = Fog->FogDensity;
			GFog.Falloff = Fog->FogHeightFalloff;
			GFog.Start = Fog->StartDistance;
			GFog.Color = Fog->FogInscatteringLuminance;
		}
	}

	SetEnabled(!FParse::Param(FCommandLine::Get(), TEXT("PortalisStilAus")));
	UE_LOG(LogPortalis, Display, TEXT("[Stil] %s: Bildstimmung %s (Sättigung %.2f, Himmelslicht x%.2f%s)"), *InWorld.GetMapName(),
		bOn ? TEXT("an") : TEXT("aus"), Num(Post, TEXT("saettigung"), 1.0), SkyScale, GFog.Fog.IsValid() ? TEXT(", Ferndunst") : TEXT(""));
}

void UPortalisStyleSubsystem::SetEnabled(bool bInOn)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	if (Volume)
	{
		Volume->bEnabled = bInOn;
	}
	for (TActorIterator<ASkyLight> It(World); It; ++It)
	{
		if (USkyLightComponent* C = It->GetLightComponent())
		{
			if (SkyBefore < 0.f)
			{
				SkyBefore = C->Intensity;
			}
			C->SetIntensity(bInOn ? SkyBefore * SkyScale : SkyBefore);
		}
		break;
	}
	if (UExponentialHeightFogComponent* Fog = GFog.Fog.Get())
	{
		if (bInOn && GFogWanted.IsValid())
		{
			Fog->SetFogDensity(Num(GFogWanted, TEXT("dichte"), GFog.Density));
			Fog->SetFogHeightFalloff(Num(GFogWanted, TEXT("hoehenabfall"), GFog.Falloff));
			Fog->SetStartDistance(Num(GFogWanted, TEXT("startEntfernung"), GFog.Start));
			const TArray<TSharedPtr<FJsonValue>>* Col = nullptr;
			if (GFogWanted->TryGetArrayField(TEXT("farbe"), Col) && Col->Num() == 3)
			{
				Fog->SetFogInscatteringColor(FLinearColor((*Col)[0]->AsNumber(), (*Col)[1]->AsNumber(), (*Col)[2]->AsNumber()));
			}
		}
		else
		{
			Fog->SetFogDensity(GFog.Density);
			Fog->SetFogHeightFalloff(GFog.Falloff);
			Fog->SetStartDistance(GFog.Start);
			Fog->SetFogInscatteringColor(GFog.Color);
		}
	}
	if (UPortalisDayNightSubsystem* DayNight = World->GetSubsystem<UPortalisDayNightSubsystem>())
	{
		DayNight->SunScale = bInOn ? SunScale : 1.f;   // wirkt beim nächsten Schritt des Tagesablaufs
	}
	bOn = bInOn;
}
