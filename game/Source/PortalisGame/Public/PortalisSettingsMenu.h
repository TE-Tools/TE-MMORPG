#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PortalisSettingsMenu.generated.h"

class SWidget;

/** Gespeicherte Portalis-Einstellungen (zusätzlich zu den Grafik-Einstellungen von Unreal). */
struct PORTALISGAME_API FPortalisUserPrefs
{
	static float MouseSensitivity();          // 0.2 – 3.0, Standard 1.0
	static void SetMouseSensitivity(float V);
	static float MasterVolume();              // 0 – 1
	static void SetMasterVolume(float V);
	static void ApplyAudio(UWorld* World);
};

/**
 * Einstellungsmenü (E37): öffnet sich mit Esc.
 * Grafikstufe, Auflösung, Fenstermodus, Bildratenbegrenzung, Mausempfindlichkeit, Lautstärke.
 * Konsole: portalis.Menue 1/0
 */
UCLASS()
class PORTALISGAME_API UPortalisSettingsMenuSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	void SetOpen(bool bOpen);
	bool IsOpen() const { return Widget.IsValid(); }

private:
	TSharedPtr<SWidget> Widget;
};
