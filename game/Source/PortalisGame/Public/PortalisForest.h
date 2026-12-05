#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PortalisForest.generated.h"

class UHierarchicalInstancedStaticMeshComponent;

/**
 * Zusätzlicher Wald zur Spielzeit (Thomas 05.12.: „die Wälder dichter mit Bäumen besiedeln, auch die Stadt,
 * viel mehr unterschiedliche Bäume, echtere Bäume und sehr dicht“).
 *
 * Die Karten werden per Skript erzeugt und liegen nicht im Repo. Deshalb steht der zusätzliche Wald nur als Daten in
 * content-data/grafik/wald-<karte>.json und wird beim Start gepflanzt – jeder Rechner bekommt ihn über git.
 *  - Je Baummodell eine HISM-Komponente auf einem einzigen Hilfsobjekt → wenige Zeichenaufrufe.
 *  - Fester Zufall (Startwert aus der Datei): alle Spieler sehen denselben Wald.
 *  - Boden per Strahl von oben: nur echtes Gelände, nicht zu steil, nicht im Wasser, nicht unter Dächern/Felsen,
 *    mit Freiraum zu Häusern, Mauern und Bäumen der Karte. Stadt-Gebiete: wenige Bäume mit großem Abstand.
 *  - Stämme blockieren Figuren und Monster; Kamera, Sicht- und Boden-Strahlen gehen durch (Figuren landen nie in Kronen).
 *  - Nur auf dem Spielrechner, nicht auf dem Zonenserver und nicht im Hauptmenü.
 * Schalter: portalis.Wald 0/1 (gilt beim nächsten Kartenstart), Start ohne Wald: -PortalisWaldAus, Datei: "aktiv": false.
 */
UCLASS()
class PORTALISGAME_API UPortalisForestSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

private:
	UPROPERTY()
	TObjectPtr<AActor> Holder;

	UPROPERTY()
	TArray<TObjectPtr<UHierarchicalInstancedStaticMeshComponent>> Comps;
};
