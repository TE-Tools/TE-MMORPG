#pragma once

#include "CoreMinimal.h"

/**
 * Völker, Klassen und die Charaktere des Spielers (Thomas, 01.12.: „Menü nach Login mit Charakter erstellen und Charakterauswahl“).
 *
 * Völker (E31, E51, E52): Erde – Mensch (Falkenrast), Feuer – Ezhari (Glutkessel), Luft – Aeren (Kennung rhimen, Windkamm/Frostkamm),
 * Natur – Velthari (Grünschleier), Wasser – Nerai (Gezeitenbucht, vorbereitet).
 * Klassen: jedes Volk hat seine Hauptklasse; Krieger kann jedes Volk spielen (E40). Weitere Rollen je Volk folgen (E47).
 *
 * Charaktere sind Prototyp-Daten auf diesem Rechner (wie Stufe/EP): GameUserSettings.ini
 *   [Portalis.Konto] Charaktere=<id>,<id>,…      Reihenfolge der Liste
 *   [Portalis.Char.<id>] Name („Vorname Nachname“), Vorname, Nachname, Volk, Klasse, Figur, Weiblich, Stufe, EP, Leiste1, Inventar …
 * Regeln wie im Backend (backend/src/modules/characters): höchstens 10 Charaktere; Vor- und Nachname je 2–16 Buchstaben,
 * großer Anfangsbuchstabe, ganzer Name nicht doppelt (Backend auf Vor-/Nachname umstellen: P2-25). Später ersetzt die Server-Liste (GET/POST/DELETE /characters) diese Datei.
 */
struct FPortalisPeopleDef
{
	FName Id;
	FText Name;          // „Mensch von Aldren“
	FText Element;
	FText Description;
	FText Home;          // „Falkenrast“
	FString Map;         // Startgebiet (Kartenname)
	FString Image;       // Content/Slate/Portal/<Image>.jpg
	FLinearColor Color;
	bool bPlayable = false;
	FText NotYet;
	TArray<FName> Classes;   // Skillungen (E65: alle vier); erste = Vorschlag bei der Erstellung
	TArray<FString> NamesFemale, NamesMale;   // Vornamen für „Zufälliger Name“
	TArray<FString> Surnames;                 // Nachnamen
};

struct FPortalisClassDef
{
	FName Id;
	FText NameFemale, NameMale;
	FText Role;
	FText Description;
	bool bPlayable = true;
};

/** Ein Charakter des Spielers (Volk + Klasse + gespeicherte Angaben). */
struct FPortalisCharacterDef
{
	FName Id;
	FText Name;
	FName PeopleId;
	FText People;
	FText Element;
	FText ClassName;    // z. B. „Kriegerin“
	FText Role;
	FName ClassId;      // aktive Skillung (E65): tank | nahkampf | fernkampf | heiler
	FString Map;
	FText Home;
	FString Figure;     // Echo, Quinn, Twinblast, Kellan (Ezhari: Feuerhaut kommt vom Volk)
	bool bFemale = true;
	FString Image;
	FLinearColor Color;
	bool bPlayable = false;
	FText NotYet;
};

/** Aussehen eines Charakters (Thomas, 01.12.: „Feuer-Menschen mehr wie Feuer, Wasser mehr Wasser … mehr Details in der Erstellung“). */
struct FPortalisLook
{
	int32 Skin = 0;        // Hautton (Liste je Volk)
	int32 Glow = 0;        // Farbe der Risse/Adern/Linien bzw. bei Menschen des Kristall-Amuletts
	int32 Strength = 1;    // Leuchtstärke 0 schwach, 1 mittel, 2 stark
	int32 Height = 1;      // Größe 0 klein, 1 mittel, 2 groß
	bool bEffects = true;  // Element-Effekte (Flammen in den Händen, Leuchten …)
};

/** Wahlmöglichkeiten je Volk (VOELKER-AUSSEHEN.md) und die Merkmale für die Erstellung. */
struct FPortalisLookOptions
{
	bool bSkinMaterial = true;                     // false: Menschen behalten ihre Haut, nur das Amulett leuchtet
	TArray<TPair<FText, FLinearColor>> Skins;      // Hauttöne
	TArray<TPair<FText, FLinearColor>> Glows;      // Leuchtfarben
	FText GlowLabel;                               // „Glutrisse“, „Windlinien“ …
	float GlowLevels[3] = { 3.f, 7.f, 11.f };      // Material-Parameter Glut je Stärke
	TArray<TPair<FText, FText>> Traits;            // Merkmal → Beschreibung (Körper, Haare, Licht, Zeichen)
	FText EffectsLabel;                            // „Flammen in den Händen“ …
};

namespace PortalisCharacters
{
	constexpr int32 MaxCharacters = 10;

	PORTALISGAME_API const TArray<FPortalisPeopleDef>& Peoples();
	PORTALISGAME_API const TArray<FPortalisClassDef>& Classes();
	PORTALISGAME_API const FPortalisPeopleDef* FindPeople(FName Id);
	PORTALISGAME_API const FPortalisClassDef* FindClass(FName Id);
	/** Beiname einer Skillung im Volk, z. B. ezhari + fernkampf = „Glutrufer“ (E47/E65). */
	PORTALISGAME_API FText SpecName(FName People, FName Spec);

	/** Alle Charaktere des Spielers (neu gelesen nach Erstellen/Löschen). */
	PORTALISGAME_API const TArray<FPortalisCharacterDef>& All();
	PORTALISGAME_API const FPortalisCharacterDef& Active();
	PORTALISGAME_API void SetActive(FName Id);
	/** Ini-Abschnitt des aktiven Charakters. */
	PORTALISGAME_API FString Section();
	PORTALISGAME_API FString SectionOf(FName Id);
	PORTALISGAME_API int32 LevelOf(FName Id);

	/** Leerer Text = Vor- und Nachname sind erlaubt, sonst der Grund (Thomas, 01.12.: Vor- und Nachname). */
	PORTALISGAME_API FText ValidateName(const FString& First, const FString& Last);
	/** Legt einen Charakter an; Rückgabe NAME_None bei Fehler (OutError gefüllt). Name = „Vorname Nachname“. */
	PORTALISGAME_API FName Create(const FString& First, const FString& Last, FName People, FName Class, const FString& Figure, bool bFemale, FText& OutError);
	/** Prüft ein neues Paar Name/Volk/Skillung, ohne etwas zu speichern (leer = in Ordnung). */
	PORTALISGAME_API FText CheckNew(const FString& First, const FString& Last, FName People, FName Class);
	/** Schreibt einen Charakter mit fester Kennung (online: die Server-Kennung). bFresh=false: vorhandenen Fortschritt behalten. */
	PORTALISGAME_API FName WriteCharacter(const FString& Id, const FString& First, const FString& Last, FName People, FName Class, const FString& Figure, bool bFemale, bool bFresh);
	/** Online: Liste der Charaktere genau wie auf dem Server (Reihenfolge, nur diese Kennungen). */
	PORTALISGAME_API void KeepOnly(const TArray<FString>& ServerIds);
	/** Aussehen-Optionen eines Volkes (unbekannte Völker: die der Menschen). */
	PORTALISGAME_API const FPortalisLookOptions& LookOptions(FName People);
	PORTALISGAME_API FPortalisLook GetLook(FName CharId);
	PORTALISGAME_API void SetLook(FName CharId, const FPortalisLook& Look);
	/** Größe als Faktor für die Figur (0,94 / 1 / 1,06). */
	PORTALISGAME_API float HeightScale(int32 Height);

	/** Löscht Charakter und Fortschritt (nur nach Rückfrage im Menü). */
	PORTALISGAME_API void Delete(FName Id);
	PORTALISGAME_API FString RandomFirstName(FName People, bool bFemale);
	PORTALISGAME_API FString RandomSurname(FName People);

	/**
	 * Charakterauswahl in eigener, winziger Welt (Thomas, 01.12.: „warum so lange Ladezeit nur für die Charakterauswahl – vorher nur den
	 * eigenen Bereich für Charaktere laden, nicht schon alles, und dann das Gebiet“): Startkarte ist /Engine/Maps/Entry (leer, lädt sofort),
	 * Spielmodus APortalisMenuGameMode (ohne Figur). Dort laufen HUD, Kampf, Fenster usw. gar nicht erst an.
	 */
	PORTALISGAME_API bool IsMenuWorld(const UObject* WorldOrOuter);
	PORTALISGAME_API const TCHAR* MenuMap();

	/** Auswahl wurde in diesem Programmlauf schon getroffen (nach dem Laden der Startkarte nicht noch einmal fragen). */
	PORTALISGAME_API bool& ChosenThisSession();
}
