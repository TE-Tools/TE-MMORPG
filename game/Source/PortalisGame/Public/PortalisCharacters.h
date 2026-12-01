#pragma once

#include "CoreMinimal.h"

/**
 * Die Spielfiguren zur Auswahl beim Start (Thomas, 30.11.): je Element ein Charakter, Start im eigenen Startgebiet.
 *   Erde  – Mensch,   Krieger (Felsklinge, Nahkampf)      → Falkenrast
 *   Feuer – Ezhari,   Glutrufer (Fernkampf)               → Glutkessel
 *   Luft  – Aeren (Kennung rhimen), Sturmklinge (Nahkampf) → Windkamm (bisher Frostkamm), E51
 *   Natur – Velthari, Wurzelheiler (Heiler)    [vorbereitet, Welt baut PC 2]
 *   Wasser – Nerai,   Gezeitenwächterin (Verteidigerin) → Gezeitenbucht [vorbereitet, E52]
 * Fortschritt (Stufe, EP, Leiste, Figur) liegt je Charakter in GameUserSettings.ini [Portalis.Char.<id>].
 */
struct FPortalisCharacterDef
{
	FName Id;
	FText Name;
	FText People;       // Volk
	FText Element;
	FText ClassName;    // z. B. „Krieger – Felsklinge“
	FText Role;         // Nahkampf / Fernkampf / Heiler
	FName ClassId;      // krieger | glutrufer | frostklinge | wurzelheiler
	FString Map;        // Startgebiet (Kartenname)
	FString Figure;     // portalis.Figur-Name (Echo, Ezhari …)
	FString Image;      // Kartenbild aus Content/Slate/Portal/<Image>.jpg
	FLinearColor Color;
	bool bPlayable = false;
	FText NotYet;       // Hinweis, solange nicht spielbar
};

namespace PortalisCharacters
{
	PORTALISGAME_API const TArray<FPortalisCharacterDef>& All();
	PORTALISGAME_API const FPortalisCharacterDef& Active();
	PORTALISGAME_API void SetActive(FName Id);
	/** Ini-Abschnitt des aktiven Charakters. */
	PORTALISGAME_API FString Section();
	PORTALISGAME_API FString SectionOf(FName Id);
	PORTALISGAME_API int32 LevelOf(FName Id);
	/** Auswahl wurde in diesem Programmlauf schon getroffen (nach dem Laden der Startkarte nicht noch einmal fragen). */
	PORTALISGAME_API bool& ChosenThisSession();
}
