#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PortalisLoadingScreen.generated.h"

struct FSlateBrush;
class UWorld;

/**
 * Ladebildschirm (E39, Aufgabe P2-9): beim Spielstart und bei jedem Kartenwechsel ein Vollbild mit
 *  - einem Bild aus der Welt (Content/Slate/Ladebild/*.jpg|png, zufällig),
 *  - dem Logo (Content/Slate/Logo/portalis_logo.png),
 *  - einem Tipp oder Weltzitat aus content-data/loading-tips/ (passend zu Stufe und Zielgebiet),
 *  - einem Balken mit echtem Fortschritt (GetAsyncLoadPercentage des Kartenpakets) im Rahmen
 *    Content/Slate/Logo/ladebalken_rahmen.png.
 * Läuft über das MoviePlayer-Modul (eigener Slate-Thread, während die Karte lädt).
 * Abschalten zum Testen: Konsolenvariable portalis.Ladebildschirm 0.
 */
UCLASS()
class PORTALISGAME_API UPortalisLoadingScreenSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	struct FTip
	{
		FString Id;
		FString Text;
		bool bZitat = false;
		int32 MinLevel = 1;
		FString Zone;   // leer = überall
	};

	/** Wählt einen Tipp/ein Zitat: zuerst passend zum Zielgebiet, sonst passend zur Stufe, sonst irgendeiner. */
	static const FTip* PickTip(const TArray<FTip>& Tips, int32 PlayerLevel, const FString& Zone, FRandomStream& Rng);

private:
	void LoadTips();
	void LoadImages();
	void OnPreLoadMap(const FString& MapName);
	void OnPostLoadMap(UWorld* World);

	TArray<FTip> Tips;
	TArray<TSharedPtr<FSlateBrush>> Images;
	TSharedPtr<FSlateBrush> Logo;
	TSharedPtr<FSlateBrush> BarFrame;
	FRandomStream Rng;
	FDelegateHandle PreLoadHandle;
	FDelegateHandle PostLoadHandle;
};
