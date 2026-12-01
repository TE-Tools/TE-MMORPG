#include "PortalisCharacters.h"

#include "Misc/ConfigCacheIni.h"

#define LOCTEXT_NAMESPACE "PortalisCharacters"

namespace PortalisCharacters
{
	const TArray<FPortalisCharacterDef>& All()
	{
		static const TArray<FPortalisCharacterDef> List = []()
		{
			TArray<FPortalisCharacterDef> L;
			{
				FPortalisCharacterDef C;
				C.Id = TEXT("mensch"); C.Name = LOCTEXT("NameMensch", "Ilka");
				C.People = LOCTEXT("Mensch", "Mensch von Aldren"); C.Element = LOCTEXT("Erde", "Erde");
				C.ClassName = LOCTEXT("Krieger", "Kriegerin – Felsklinge"); C.Role = LOCTEXT("Nahkampf", "Nahkampf");
				C.ClassId = TEXT("krieger"); C.Map = TEXT("Falkenrast"); C.Figure = TEXT("Echo"); C.Image = TEXT("falkenrast");
				C.Color = FLinearColor(0.72f, 0.55f, 0.28f); C.bPlayable = true;
				L.Add(C);
			}
			{
				FPortalisCharacterDef C;
				C.Id = TEXT("ezhari"); C.Name = LOCTEXT("NameEzhari", "Zerah");
				C.People = LOCTEXT("Ezhari", "Ezhari"); C.Element = LOCTEXT("Feuer", "Feuer");
				C.ClassName = LOCTEXT("Glutrufer", "Glutruferin"); C.Role = LOCTEXT("Fernkampf", "Fernkampf");
				C.ClassId = TEXT("glutrufer"); C.Map = TEXT("Glutkessel"); C.Figure = TEXT("Ezhari"); C.Image = TEXT("glutkessel");
				C.Color = FLinearColor(1.f, 0.42f, 0.1f); C.bPlayable = true;
				L.Add(C);
			}
			{
				FPortalisCharacterDef C;
				C.Id = TEXT("rhimen"); C.Name = LOCTEXT("NameRhimen", "Rhuna");
				C.People = LOCTEXT("Aeren", "Aeren"); C.Element = LOCTEXT("Luft", "Luft");   // E51: Luft statt Frost (Kennung rhimen bleibt bis zur Datenumstellung)
				C.ClassName = LOCTEXT("Sturmklinge", "Sturmklinge"); C.Role = LOCTEXT("NahkampfF", "Nahkampf");
				C.ClassId = TEXT("frostklinge"); C.Map = TEXT("Frostkamm"); C.Figure = TEXT("Quinn"); C.Image = TEXT("frostkamm");
				C.Color = FLinearColor(0.62f, 0.86f, 0.9f); C.bPlayable = true;   // Frostkamm steht (P2-14); bis zur Frostklinge mit Krieger-Fähigkeiten
				C.NotYet = LOCTEXT("FrostBald", "In Vorbereitung – der Windkamm wird gerade gebaut");
				L.Add(C);
			}
			{
				FPortalisCharacterDef C;
				C.Id = TEXT("velthari"); C.Name = LOCTEXT("NameVelthari", "Lyth");
				C.People = LOCTEXT("Velthari", "Velthari"); C.Element = LOCTEXT("Natur", "Natur");
				C.ClassName = LOCTEXT("Wurzelheiler", "Wurzelheilerin"); C.Role = LOCTEXT("Heiler", "Heilerin");
				C.ClassId = TEXT("wurzelheiler"); C.Map = TEXT("Gruenschleier"); C.Figure = TEXT("Quinn"); C.Image = TEXT("gruenschleier");
				C.Color = FLinearColor(0.45f, 0.85f, 0.35f); C.bPlayable = true;   // Grünschleier steht (P2-15); bis zur Wurzelheilerin mit Krieger-Fähigkeiten
				C.NotYet = LOCTEXT("NaturBald", "In Vorbereitung – der Grünschleier wird gerade gebaut");
				L.Add(C);
			}
			{
				// E52: Wasser als fünftes Volk (Thomas, 01.12.) – Tank mit Dreizack und Wasserschild; Welt baut PC 2 (P2-24)
				FPortalisCharacterDef C;
				C.Id = TEXT("nerai"); C.Name = LOCTEXT("NameNerai", "Maren");
				C.People = LOCTEXT("Nerai", "Nerai"); C.Element = LOCTEXT("Wasser", "Wasser");
				C.ClassName = LOCTEXT("Gezeitenwaechter", "Gezeitenwächterin"); C.Role = LOCTEXT("Tank", "Verteidigerin");
				C.ClassId = TEXT("gezeitenwaechter"); C.Map = TEXT("Gezeitenbucht"); C.Figure = TEXT("Quinn"); C.Image = TEXT("gezeitenbucht");
				C.Color = FLinearColor(0.2f, 0.55f, 0.95f); C.bPlayable = false;
				C.NotYet = LOCTEXT("WasserBald", "In Vorbereitung – die Gezeitenbucht wird gerade gebaut");
				L.Add(C);
			}
			return L;
		}();
		return List;
	}

	const FPortalisCharacterDef& Active()
	{
		FString Id = TEXT("mensch");
		GConfig->GetString(TEXT("Portalis.Spieler"), TEXT("Aktiv"), Id, GGameUserSettingsIni);
		for (const FPortalisCharacterDef& C : All())
		{
			if (C.Id == FName(*Id) && C.bPlayable)
			{
				return C;
			}
		}
		return All()[0];
	}

	void SetActive(FName Id)
	{
		GConfig->SetString(TEXT("Portalis.Spieler"), TEXT("Aktiv"), *Id.ToString(), GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}

	FString SectionOf(FName Id)
	{
		const FString S = FString(TEXT("Portalis.Char.")) + Id.ToString();
		// Übernahme des alten Einzelspielstands für die Menschen-Kriegerin
		int32 Dummy = 0;
		if (Id == TEXT("mensch") && !GConfig->GetInt(*S, TEXT("Stufe"), Dummy, GGameUserSettingsIni))
		{
			int32 Level = 1, Xp = 0;
			if (GConfig->GetInt(TEXT("Portalis.Spieler"), TEXT("Stufe"), Level, GGameUserSettingsIni))
			{
				GConfig->GetInt(TEXT("Portalis.Spieler"), TEXT("EP"), Xp, GGameUserSettingsIni);
				GConfig->SetInt(*S, TEXT("Stufe"), Level, GGameUserSettingsIni);
				GConfig->SetInt(*S, TEXT("EP"), Xp, GGameUserSettingsIni);
			}
		}
		return S;
	}

	FString Section()
	{
		return SectionOf(Active().Id);
	}

	int32 LevelOf(FName Id)
	{
		int32 Level = 1;
		GConfig->GetInt(*SectionOf(Id), TEXT("Stufe"), Level, GGameUserSettingsIni);
		return Level;
	}

	bool& ChosenThisSession()
	{
		static bool bChosen = false;
		return bChosen;
	}
}

#undef LOCTEXT_NAMESPACE
