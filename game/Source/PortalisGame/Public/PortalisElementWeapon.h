// Element-Waffen je Volk (E71, P2-62): gleiche Waffe, Aussehen nach Element (Feuer, Luft, Natur, Wasser).
// Daten: content-data/grafik/waffen.json. Abschalten: "aktiv": false oder portalis.ElementWaffe 0 (gilt ab der nächsten Waffe).
#pragma once

#include "CoreMinimal.h"

class UStaticMeshComponent;

namespace PortalisElementWeapon
{
	/** Färbt die Waffe nach dem Volk ein und hängt Hülle, Licht und Anbauteile an. Ohne Eintrag für das Volk: nichts. */
	PORTALISGAME_API void Apply(UStaticMeshComponent* Weapon, FName PeopleId);
}
