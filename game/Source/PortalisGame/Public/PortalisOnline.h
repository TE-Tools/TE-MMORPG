#pragma once

#include "CoreMinimal.h"

/**
 * Verbindung zum Portalis-Server (Server-Roadmap Stufe 1, Schritt 2: „Charakterliste gegen /characters statt GameUserSettings.ini“).
 *
 * Online ist das Spiel, wenn der Launcher es gestartet hat:
 *   Startargumente  -PortalisServer=http://adresse:8080  -PortalisKonto=<Kontoname>
 *   Umgebungsvariable PORTALIS_TOKEN = Zugangsschlüssel (gilt 15 Minuten; reicht für das Charaktermenü beim Start)
 *
 * Online kommen Liste, Erstellen und Löschen der Charaktere vom Server (Name eindeutig auf dem ganzen Server).
 * Stufe, Erfahrung, Taschen, Aussehen usw. bleiben vorerst auf diesem Rechner (GameUserSettings.ini, Abschnitt je
 * Server-Kennung) – sie ziehen in den nächsten Schritten auf den Server um („Server entscheidet alles Wichtige“).
 * Ohne Launcher (Editor, Tests, Desktop-Verknüpfung) bleibt alles wie bisher offline.
 */
namespace PortalisOnline
{
	PORTALISGAME_API bool IsOnline();
	/** z. B. „http://192.168.0.128:8080“ (leer, wenn offline). */
	PORTALISGAME_API const FString& Server();
	PORTALISGAME_API const FString& Account();

	/** Liste schon einmal vom Server geholt (in diesem Programmlauf)? */
	PORTALISGAME_API bool IsSynced();
	/** Letzter Fehler als Text für Spieler (leer = alles gut). */
	PORTALISGAME_API const FText& LastError();

	/** Holt die Charakterliste vom Server und übernimmt sie in die lokale Liste. Done läuft im Spiel-Thread. */
	PORTALISGAME_API void Sync(TFunction<void(bool bOk)> Done);

	/** Legt den Charakter auf dem Server an; bei Erfolg auch lokal (mit der Server-Kennung). */
	PORTALISGAME_API void Create(const FString& First, const FString& Last, FName People, FName Spec, const FString& Figure, bool bFemale,
		TFunction<void(FName Id, const FText& Error)> Done);

	/** Löscht auf dem Server und danach lokal. */
	PORTALISGAME_API void Delete(FName Id, TFunction<void(const FText& Error)> Done);

	/**
	 * Mehrspieler (E69): mit dem aktiven Charakter ins Gebiet Map reisen. Online fragt das Spiel den Server nach dem
	 * Zonenserver für diese Karte (POST /world/enter) und verbindet sich mit Einmal-Ticket. Läuft dort keiner (oder offline),
	 * wird die Karte wie bisher allein geladen. Gibt false zurück, wenn offline (dann lädt der Aufrufer selbst).
	 */
	PORTALISGAME_API bool Travel(UWorld* World, const FString& Map);

	/** Hinweis der letzten Reise (z. B. „Kein Server für dieses Gebiet – du spielst allein.“), leer wenn verbunden. Wird beim Abholen gelöscht. */
	PORTALISGAME_API FText TakeTravelNote();
}
