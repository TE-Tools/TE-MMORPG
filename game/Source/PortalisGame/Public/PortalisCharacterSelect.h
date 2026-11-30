#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PortalisCharacterSelect.generated.h"

class SWidget;
class UTexture2D;

/**
 * Charakterauswahl beim Spielstart (Thomas, 30.11.): vier Karten (Erde, Feuer, Frost, Natur),
 * „Spielen“ lädt das Startgebiet des Charakters. Nach Portalreisen und Kartenwechseln nicht noch einmal.
 * Wieder öffnen: Konsole portalis.Charakterwahl. Abschalten (z. B. Tests): -PortalisOhneAuswahl, bei Tour/Film automatisch aus.
 */
UCLASS()
class PORTALISGAME_API UPortalisCharacterSelectSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual void Deinitialize() override;

	static bool IsOpen() { return bOpen; }
	void Show();
	void Play(FName Id);
	void Hide();

private:
	TSharedRef<SWidget> Build();

	static bool bOpen;
	TSharedPtr<SWidget> Widget;
	UPROPERTY() TArray<TObjectPtr<UTexture2D>> Images;
	TArray<TSharedPtr<struct FSlateBrush>> Brushes;
};
