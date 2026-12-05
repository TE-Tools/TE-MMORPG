// Element-Haare je Volk (E71, Thomas 05.12.: „Feuer mit Feuerhaaren, Luft-Haare … dass man direkt erkennt, welches Volk wer ist“).
// Daten: content-data/grafik/haare.json. Abschalten: portalis.ElementHaare 0 (gilt für neu gefärbte Figuren).
#pragma once

#include "CoreMinimal.h"

class AActor;
class USkeletalMeshComponent;

namespace PortalisElementHair
{
	/** Färbt alle Haar-Materialplätze der Figur (Haar-Karten, Haar-Blätter) nach dem Volk. Mehrfach aufrufbar (macht nichts doppelt). */
	PORTALISGAME_API void Paint(USkeletalMeshComponent* Mesh, FName PeopleId);

	/** Dasselbe für alle Skelett-Netze eines Darsteller-Actors (z. B. die nachgeladene Gestalt). */
	PORTALISGAME_API void PaintActor(AActor* Look, FName PeopleId);
}
