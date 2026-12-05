#pragma once

#include "CoreMinimal.h"

class AActor;
class FJsonObject;

/** Ausgewürfeltes Aussehen einer Figur (fest aus ihrer Id, damit sie immer gleich aussieht). */
struct FPortalisNpcLookRoll
{
	float Height = 1.f;
	FLinearColor Cloth = FLinearColor::White;    // Hemd, Rock
	FLinearColor Cloth2 = FLinearColor::White;   // Mantel, Schal
	FLinearColor Pants = FLinearColor::White;
	FLinearColor Hair = FLinearColor::Black;
	FLinearColor Skin = FLinearColor::White;     // Hauttönung (Multiplikator, 1 = unverändert)
};

/**
 * Abwechslung für NPCs und Bewohner (Thomas 05.12.: „viele verschiedene NPC, verschiedenes Aussehen, verschiedene Namen“).
 * Farben und Größen aus content-data/grafik/npc-aussehen.json, Namen aus content-data/namen/<volk>.json.
 */
namespace PortalisNpcLook
{
	/** Würfelt aus Seed (z. B. NPC-Id) ein Aussehen. Override = Block "aussehen" aus der NPC-Datei (darf leer sein). */
	PORTALISGAME_API FPortalisNpcLookRoll Roll(const FString& Seed, bool bChild, const TSharedPtr<FJsonObject>& Override = nullptr);

	/** Färbt die sichtbare Figur ein (Kleidung immer; Haare und Haut nur, wenn bHairAndSkin – sonst übernimmt das Volk). */
	PORTALISGAME_API void Apply(AActor* Look, const FPortalisNpcLookRoll& Roll, bool bHairAndSkin);

	/** Fester Name aus der Namensliste des Volks („Vorname Familienname“, bei Kindern nur der Vorname). Leer, wenn keine Liste da ist. */
	PORTALISGAME_API FString MakeName(FName People, bool bFemale, bool bChild, const FString& Seed);
}
