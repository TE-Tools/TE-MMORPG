#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PortalisCharacterSelect.generated.h"

class SWidget;
class SBox;
class UTexture2D;

/**
 * Menü nach dem Login (Thomas, 01.12.): **Charakterauswahl** (eigene Charaktere, Spielen, Löschen mit Rückfrage)
 * und **Charakter erstellen** (Volk, Klasse, Gestalt, Name). „Spielen“ lädt das Startgebiet des Charakters.
 * Erscheint beim Spielstart; nach Portalreisen und Kartenwechseln nicht noch einmal.
 * Konsole: portalis.Charakterwahl [erstellen], portalis.Spielen <id>. Aus bei -PortalisTour/-PortalisFilm/-PortalisOhneAuswahl.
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
	void Show(bool bCreatePage = false);
	void Play(FName Id);
	void Hide();

private:
	enum class EPage : uint8 { Select, Create };

	void Rebuild();
	TSharedRef<SWidget> BuildSelect();
	TSharedRef<SWidget> BuildCreate();
	const struct FSlateBrush* ImageBrush(const FString& Image);
	void StartCreate();
	void ChoosePeople(FName People);
	void DoCreate();

	static bool bOpen;
	TSharedPtr<SWidget> Widget;
	TSharedPtr<SBox> Page;
	EPage Current = EPage::Select;
	FName Selected;
	bool bConfirmDelete = false;

	// Charakter erstellen
	FName NewPeople;
	FName NewClass;
	bool bNewFemale = true;
	int32 NewLook = 0;
	FString NewFirst;
	FString NewLast;
	void RandomizeName();
	FText CreateError;

	UPROPERTY() TArray<TObjectPtr<UTexture2D>> Images;
	TMap<FString, TSharedPtr<struct FSlateBrush>> Brushes;
};
