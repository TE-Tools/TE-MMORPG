#pragma once

#include "CoreMinimal.h"
#include "PortalisCharacters.h"
#include "Subsystems/WorldSubsystem.h"
#include "PortalisCharacterSelect.generated.h"

class SWidget;
class SBox;
class SScrollBox;
class UTexture2D;

/**
 * Menü nach dem Login (Thomas, 01.12.): **Charakterauswahl** (eigene Charaktere, Spielen, Löschen mit Rückfrage)
 * Auswahl (Thomas, 05.12.): ein Klick zeigt die Vorschau, Doppelklick oder „Beitreten“ unten startet das Spiel.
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
	/**
	 * Weiterspielen, wo man ausgeloggt hat (Thomas, 01.12.): Der Ort des aktiven Charakters wird alle 5 s und beim
	 * Kartenwechsel/Beenden gespeichert ([Portalis.Char.<id>] Ort=Karte|x|y|z|Blickrichtung). „Spielen“ lädt diese Karte
	 * und stellt die Figur dorthin. In Instanzen (Kalte Kammer) wird nicht gespeichert – man kommt am letzten Ort draußen heraus.
	 */
	void SaveLocation();
	/** Esc-Menü „Ausloggen“: Ort speichern, Charakterauswahl zeigen. */
	void Logout();
	/** Zuletzt gespeicherte Karte eines Charakters (leer = noch nie gespielt). */
	static FString LastMap(FName CharId);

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
	/** Liste der Charaktere; die Scrollposition bleibt beim Neuaufbau (Auswahl per Klick) erhalten. */
	TSharedPtr<SScrollBox> ListScroll;
	EPage Current = EPage::Select;
	FName Selected;
	bool bConfirmDelete = false;
	/** Erstellen nur geöffnet, weil die Liste leer war (online: Serverliste kommt noch). */
	bool bAutoCreate = false;
	/** Online: Anfrage an den Server läuft (Knöpfe gesperrt). */
	bool bBusy = false;
	double NextSave = 0.0;
	double PawnSeenAt = -1.0;
	static bool bRestorePending;
	static FTransform RestoreAt;

	// Charakter erstellen
	FName NewPeople;
	FName NewClass;
	bool bNewFemale = true;
	int32 NewLook = 0;
	FPortalisLook NewAppearance;   // Haut, Leuchten, Stärke, Größe, Effekte (Thomas, 01.12.: „mehr Details“)
	FString NewFirst;
	FString NewLast;
	void RandomizeName();
	FText CreateError;

	UPROPERTY() TArray<TObjectPtr<UTexture2D>> Images;
	TMap<FString, TSharedPtr<struct FSlateBrush>> Brushes;
};
