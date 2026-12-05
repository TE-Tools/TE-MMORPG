#include "PortalisCharacters.h"

#include "PortalisOnline.h"
#include "Engine/World.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/DateTime.h"

#define LOCTEXT_NAMESPACE "PortalisCharacters"

namespace
{
	/** Offline: „Portalis.Konto“. Online (Launcher): eigene Liste je Konto und Server, damit sich nichts vermischt. */
	FString AccountSectionName()
	{
		if (!PortalisOnline::IsOnline())
		{
			return TEXT("Portalis.Konto");
		}
		FString Key = PortalisOnline::Account() + TEXT("@") + PortalisOnline::Server();
		for (TCHAR& Ch : Key) { if (!FChar::IsAlnum(Ch) && Ch != TEXT('@') && Ch != TEXT('_')) { Ch = TEXT('_'); } }
		return TEXT("Portalis.Konto.") + Key;
	}

	FPortalisPeopleDef People(const TCHAR* Id, FText Name, FText Element, FText Home, const TCHAR* Map, const TCHAR* Image, FLinearColor Color,
		bool bPlayable, FText Description, TArray<FName> Classes, TArray<FString> Female, TArray<FString> Male, TArray<FString> Surnames, FText NotYet = FText())
	{
		FPortalisPeopleDef P;
		P.Id = Id; P.Name = Name; P.Element = Element; P.Home = Home; P.Map = Map; P.Image = Image; P.Color = Color;
		P.bPlayable = bPlayable; P.Description = Description; P.Classes = MoveTemp(Classes);
		P.NamesFemale = MoveTemp(Female); P.NamesMale = MoveTemp(Male); P.Surnames = MoveTemp(Surnames); P.NotYet = NotYet;
		return P;
	}

	FPortalisClassDef Class(const TCHAR* Id, FText Female, FText Male, FText Role, FText Description, bool bPlayable = true)
	{
		FPortalisClassDef C;
		C.Id = Id; C.NameFemale = Female; C.NameMale = Male; C.Role = Role; C.Description = Description; C.bPlayable = bPlayable;
		return C;
	}

	TArray<FPortalisCharacterDef>& Cache()
	{
		static TArray<FPortalisCharacterDef> List;
		return List;
	}
	bool& CacheValid()
	{
		static bool bValid = false;
		return bValid;
	}

	TArray<FString> IdList()
	{
		FString Saved;
		TArray<FString> Ids;
		if (GConfig->GetString(*AccountSectionName(), TEXT("Charaktere"), Saved, GGameUserSettingsIni))
		{
			Saved.ParseIntoArray(Ids, TEXT(","));
		}
		return Ids;
	}

	void SaveIdList(const TArray<FString>& Ids)
	{
		GConfig->SetString(*AccountSectionName(), TEXT("Charaktere"), *FString::Join(Ids, TEXT(",")), GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
		CacheValid() = false;
	}

	void SetIfMissing(const FString& Section, const TCHAR* Key, const FString& Value)
	{
		FString Old;
		if (!GConfig->GetString(*Section, Key, Old, GGameUserSettingsIni) || Old.IsEmpty())
		{
			GConfig->SetString(*Section, Key, *Value, GGameUserSettingsIni);
		}
	}

	/** Erster Start mit dem neuen Menü: die vier bisherigen festen Charaktere (mit ihrem Fortschritt) übernehmen.
	 *  Seit Vor- und Nachname (Thomas, 01.12.) bekommen sie auch einen Nachnamen. */
	void MigrateOnce()
	{
		struct FOld { const TCHAR* Id; const TCHAR* First; const TCHAR* Last; const TCHAR* Class; const TCHAR* Figure; };
		const FOld Old[] = {
			{TEXT("mensch"), TEXT("Ilka"), TEXT("Falkner"), TEXT("krieger"), TEXT("Echo")},
			{TEXT("ezhari"), TEXT("Zerah"), TEXT("Aschenglut"), TEXT("glutrufer"), TEXT("Quinn")},
			{TEXT("rhimen"), TEXT("Rhuna"), TEXT("Windfeder"), TEXT("frostklinge"), TEXT("Quinn")},
			{TEXT("velthari"), TEXT("Lyth"), TEXT("Blattgrund"), TEXT("wurzelheiler"), TEXT("Quinn")},
		};
		if (PortalisOnline::IsOnline())
		{
			return;   // online kommt die Liste vom Server (PortalisOnline::Sync)
		}
		FString Dummy;
		if (GConfig->GetString(*AccountSectionName(), TEXT("Charaktere"), Dummy, GGameUserSettingsIni))
		{
			// Liste gibt es schon: alten Charakteren ohne Nachnamen einen geben
			for (const FOld& O : Old)
			{
				const FString S = PortalisCharacters::SectionOf(O.Id);
				FString First, Last;
				if (Dummy.Contains(O.Id) && !GConfig->GetString(*S, TEXT("Nachname"), Last, GGameUserSettingsIni)
					&& GConfig->GetString(*S, TEXT("Name"), First, GGameUserSettingsIni) && !First.Contains(TEXT(" ")))
				{
					GConfig->SetString(*S, TEXT("Vorname"), *First, GGameUserSettingsIni);
					GConfig->SetString(*S, TEXT("Nachname"), O.Last, GGameUserSettingsIni);
					GConfig->SetString(*S, TEXT("Name"), *(First + TEXT(" ") + O.Last), GGameUserSettingsIni);
				}
			}
			return;
		}
		TArray<FString> Ids;
		for (const FOld& O : Old)
		{
			const FString S = PortalisCharacters::SectionOf(O.Id);
			SetIfMissing(S, TEXT("Name"), FString(O.First) + TEXT(" ") + O.Last);
			SetIfMissing(S, TEXT("Vorname"), O.First);
			SetIfMissing(S, TEXT("Nachname"), O.Last);
			SetIfMissing(S, TEXT("Volk"), O.Id);
			SetIfMissing(S, TEXT("Klasse"), O.Class);
			SetIfMissing(S, TEXT("Figur"), O.Figure);
			SetIfMissing(S, TEXT("Weiblich"), TEXT("True"));
			Ids.Add(O.Id);
		}
		SaveIdList(Ids);
	}

	FPortalisCharacterDef MakeDef(FName Id, const FString& Name, const FPortalisPeopleDef& P, const FPortalisClassDef& C, const FString& Figure, bool bFemale)
	{
		FPortalisCharacterDef D;
		D.Id = Id;
		D.Name = FText::FromString(Name);
		D.PeopleId = P.Id;
		D.People = P.Name;
		D.Element = P.Element;
		D.ClassId = C.Id;
		D.ClassName = PortalisCharacters::SpecName(P.Id, C.Id);   // Beiname je Volk (E65)
		D.Role = C.Role;
		D.Map = P.Map;
		D.Home = P.Home;
		D.Figure = Figure;
		D.bFemale = bFemale;
		D.Image = P.Image;
		D.Color = P.Color;
		D.bPlayable = P.bPlayable && C.bPlayable;
		D.NotYet = P.bPlayable ? LOCTEXT("SkillungBald", "Diese Skillung ist noch in Arbeit") : P.NotYet;
		return D;
	}
}

namespace PortalisCharacters
{
	const TArray<FPortalisPeopleDef>& Peoples()
	{
		static const TArray<FPortalisPeopleDef> List = {
			People(TEXT("mensch"), LOCTEXT("Mensch", "Mensch von Aldren"), LOCTEXT("Erde", "Erde"), LOCTEXT("HeimMensch", "Falkenrast"),
				TEXT("Falkenrast"), TEXT("falkenrast"), FLinearColor(0.72f, 0.55f, 0.28f), true,
				LOCTEXT("DescMensch", "Ausdauernd und erfinderisch. Ihre Rüstungen tragen Stein, Holz und Runen der Erde."),
				{ TEXT("nahkampf"), TEXT("tank"), TEXT("fernkampf"), TEXT("heiler") }, { TEXT("Ilka"), TEXT("Maren"), TEXT("Hedda"), TEXT("Liesel"), TEXT("Brida") }, { TEXT("Halvard"), TEXT("Jorik"), TEXT("Rudger"), TEXT("Bastian"), TEXT("Tobin") },
				{ TEXT("Falkner"), TEXT("Rebholz"), TEXT("Hallmann"), TEXT("Steinbach"), TEXT("Grauhut"), TEXT("Brückner"), TEXT("Esch"), TEXT("Ried"), TEXT("Holm"), TEXT("Fenn") }),
			People(TEXT("ezhari"), LOCTEXT("Ezhari", "Ezhari"), LOCTEXT("Feuer", "Feuer"), LOCTEXT("HeimEzhari", "Asharra im Glutkessel"),
				TEXT("Glutkessel"), TEXT("glutkessel"), FLinearColor(1.f, 0.42f, 0.1f), true,
				LOCTEXT("DescEzhari", "Glut unter einer Haut aus Asche. Leidenschaftlich, stolz und unbeugsam."),
				{ TEXT("fernkampf"), TEXT("tank"), TEXT("nahkampf"), TEXT("heiler") }, { TEXT("Zerah"), TEXT("Ishka"), TEXT("Kessa"), TEXT("Sela"), TEXT("Oyun") }, { TEXT("Bakhar"), TEXT("Kesh"), TEXT("Tavor"), TEXT("Qorin"), TEXT("Mirun") },
				{ TEXT("Aschenglut"), TEXT("Glutfaden"), TEXT("Aschenhand"), TEXT("Rußwind"), TEXT("Kesselglut"), TEXT("Funkenschlag"), TEXT("Lavaschritt"), TEXT("Salzfeuer") }),
			People(TEXT("rhimen"), LOCTEXT("Aeren", "Aeren"), LOCTEXT("Luft", "Luft"), LOCTEXT("HeimAeren", "Velmhir im Windkamm"),
				TEXT("Frostkamm"), TEXT("frostkamm"), FLinearColor(0.62f, 0.86f, 0.9f), true,
				LOCTEXT("DescAeren", "Leicht, frei und neugierig. Sie bauen Brücken zwischen den Gipfeln und lesen das Wetter."),
				{ TEXT("nahkampf"), TEXT("tank"), TEXT("fernkampf"), TEXT("heiler") }, { TEXT("Rhuna"), TEXT("Ylva"), TEXT("Neyla"), TEXT("Silja"), TEXT("Aelis") }, { TEXT("Torvik"), TEXT("Brann"), TEXT("Joren"), TEXT("Halvi"), TEXT("Eskil") },
				{ TEXT("Windfeder"), TEXT("Wolkengang"), TEXT("Sturmmähne"), TEXT("Himmelsgrat"), TEXT("Böenruf"), TEXT("Lautwind"), TEXT("Hochflug"), TEXT("Wolkenreiter") }),
			People(TEXT("velthari"), LOCTEXT("Velthari", "Velthari"), LOCTEXT("Natur", "Natur"), LOCTEXT("HeimVelthari", "Lethwyn im Grünschleier"),
				TEXT("Gruenschleier"), TEXT("gruenschleier"), FLinearColor(0.45f, 0.85f, 0.35f), true,
				LOCTEXT("DescVelthari", "Rinde, Ranken und Blätter. Sie leben in Baumhäusern und hören, was der Wald erzählt."),
				{ TEXT("heiler"), TEXT("tank"), TEXT("nahkampf"), TEXT("fernkampf") }, { TEXT("Lyth"), TEXT("Aelin"), TEXT("Lisan"), TEXT("Faela"), TEXT("Sirwen") }, { TEXT("Tahren"), TEXT("Kerron"), TEXT("Orinth"), TEXT("Lioren"), TEXT("Saevin") },
				{ TEXT("Blattgrund"), TEXT("Moosweg"), TEXT("Rankengang"), TEXT("Silberrinde"), TEXT("Wurzelruf"), TEXT("Tauwind"), TEXT("Farnlicht"), TEXT("Hainhüter") }),
			People(TEXT("nerai"), LOCTEXT("Nerai", "Nerai"), LOCTEXT("Wasser", "Wasser"), LOCTEXT("HeimNerai", "Maelis in der Gezeitenbucht"),
				TEXT("Gezeitenbucht"), TEXT("gezeitenbucht"), FLinearColor(0.2f, 0.55f, 0.95f), true,   // spielbar seit P2-24 (Gezeitenbucht gebaut)
				LOCTEXT("DescNerai", "Blaue Haut, Flossenkamm und Schuppen. Sie reiten die Wellen und hüten die Küsten."),
				{ TEXT("tank"), TEXT("nahkampf"), TEXT("fernkampf"), TEXT("heiler") }, { TEXT("Maren"), TEXT("Nerys"), TEXT("Thalia"), TEXT("Ondra"), TEXT("Coralie") }, { TEXT("Kai"), TEXT("Thaleon"), TEXT("Morven"), TEXT("Ruan"), TEXT("Daelin") },
				{ TEXT("Wellenlied"), TEXT("Gischtfeder"), TEXT("Tiefenruf"), TEXT("Muschelglanz"), TEXT("Flutwind"), TEXT("Korallgrund"), TEXT("Perlmutt"), TEXT("Gezeitensang") },
				LOCTEXT("WasserBald", "In Vorbereitung – die Gezeitenbucht wird gerade gebaut")),
		};
		return List;
	}

	const TArray<FPortalisClassDef>& Classes()
	{
		// E65: keine festen Klassen – vier Skillungen für jeden Charakter (Namen je Volk über SpecName)
		static const TArray<FPortalisClassDef> List = {
			Class(TEXT("tank"), LOCTEXT("TankN", "Tank"), LOCTEXT("TankN2", "Tank"), LOCTEXT("TankRolle", "Tank"),
				LOCTEXT("DescTank", "Hält mit Schild und Einhandwaffe die Gegner von der Gruppe fern. Wut kommt aus eingesteckten Treffern. (Eigene Fähigkeiten folgen)")),
			Class(TEXT("nahkampf"), LOCTEXT("NahN", "Nahkampf"), LOCTEXT("NahN2", "Nahkampf"), LOCTEXT("NahRolle", "Nahkampf"),
				LOCTEXT("DescNah", "Wenige, schwere Schläge mit dem Zweihänder. Baut im Kampf Wut auf und stürmt auf Gegner zu.")),
			Class(TEXT("fernkampf"), LOCTEXT("FernN", "Fernkampf"), LOCTEXT("FernN2", "Fernkampf"), LOCTEXT("FernRolle", "Magier · Fernkampf"),
				LOCTEXT("DescFern", "Zaubert aus der Ferne, sammelt Funken und entlädt sie im Strahl des Urteils.")),
			Class(TEXT("heiler"), LOCTEXT("HeilN", "Heiler"), LOCTEXT("HeilN2", "Heiler"), LOCTEXT("HeilRolle", "Heiler"),
				LOCTEXT("DescHeil", "Heilt die Gruppe, schützt mit Schilden und entfernt Schwächungen. (Eigene Fähigkeiten folgen)")),
		};
		return List;
	}

	FText SpecName(FName People, FName Spec)
	{
		// Beinamen je Volk und Skillung (E47/E65, docs/planung/SKILLUNGEN-FAEHIGKEITEN.md Teil 1)
		static const TMap<FName, TArray<FText>> Names = {
			{ TEXT("mensch"),   { LOCTEXT("S_m_t", "Steinwall"), LOCTEXT("S_m_n", "Felsklinge"), LOCTEXT("S_m_f", "Kristallrufer"), LOCTEXT("S_m_h", "Kristallheiler") } },
			{ TEXT("ezhari"),   { LOCTEXT("S_e_t", "Glutwall"), LOCTEXT("S_e_n", "Flammenklinge"), LOCTEXT("S_e_f", "Glutrufer"), LOCTEXT("S_e_h", "Herdheiler") } },
			{ TEXT("rhimen"),   { LOCTEXT("S_r_t", "Sturmwall"), LOCTEXT("S_r_n", "Sturmklinge"), LOCTEXT("S_r_f", "Sturmrufer"), LOCTEXT("S_r_h", "Hauchheiler") } },
			{ TEXT("velthari"), { LOCTEXT("S_v_t", "Borkenwall"), LOCTEXT("S_v_n", "Dornenklinge"), LOCTEXT("S_v_f", "Rankenrufer"), LOCTEXT("S_v_h", "Wurzelheiler") } },
			{ TEXT("nerai"),    { LOCTEXT("S_w_t", "Gezeitenwächter"), LOCTEXT("S_w_n", "Wellenklinge"), LOCTEXT("S_w_f", "Flutrufer"), LOCTEXT("S_w_h", "Quellheiler") } },
		};
		const int32 Index = Spec == TEXT("tank") ? 0 : Spec == TEXT("nahkampf") ? 1 : Spec == TEXT("fernkampf") ? 2 : Spec == TEXT("heiler") ? 3 : -1;
		const TArray<FText>* Row = Names.Find(People);
		if (Row && Index >= 0)
		{
			return (*Row)[Index];
		}
		const FPortalisClassDef* C = FindClass(Spec);
		return C ? C->NameFemale : FText::FromName(Spec);
	}

	FName MigrateClass(const FString& Old)
	{
		// Alte Klassen-Kennungen (bis 01.12.) → Skillung (E65)
		if (Old == TEXT("krieger") || Old == TEXT("frostklinge")) { return TEXT("nahkampf"); }
		if (Old == TEXT("glutrufer")) { return TEXT("fernkampf"); }
		if (Old == TEXT("wurzelheiler")) { return TEXT("heiler"); }
		if (Old == TEXT("gezeitenwaechter")) { return TEXT("tank"); }
		return FName(*Old);
	}

	const FPortalisPeopleDef* FindPeople(FName Id)
	{
		return Peoples().FindByPredicate([Id](const FPortalisPeopleDef& P) { return P.Id == Id; });
	}

	const FPortalisClassDef* FindClass(FName Id)
	{
		return Classes().FindByPredicate([Id](const FPortalisClassDef& C) { return C.Id == Id; });
	}

	const TArray<FPortalisCharacterDef>& All()
	{
		TArray<FPortalisCharacterDef>& List = Cache();
		if (CacheValid())
		{
			return List;
		}
		MigrateOnce();
		List.Reset();
		for (const FString& IdStr : IdList())
		{
			const FString S = SectionOf(FName(*IdStr));
			FString Name, PeopleId, ClassId, Figure = TEXT("Echo");
			bool bFemale = true;
			GConfig->GetString(*S, TEXT("Name"), Name, GGameUserSettingsIni);
			GConfig->GetString(*S, TEXT("Volk"), PeopleId, GGameUserSettingsIni);
			// E65: Skillung statt Klasse (alte Einträge „Klasse=…“ werden übersetzt)
			if (!GConfig->GetString(*S, TEXT("Skillung"), ClassId, GGameUserSettingsIni) || ClassId.IsEmpty())
			{
				GConfig->GetString(*S, TEXT("Klasse"), ClassId, GGameUserSettingsIni);
				ClassId = MigrateClass(ClassId).ToString();
			}
			GConfig->GetString(*S, TEXT("Figur"), Figure, GGameUserSettingsIni);
			GConfig->GetBool(*S, TEXT("Weiblich"), bFemale, GGameUserSettingsIni);
			const FPortalisPeopleDef* P = FindPeople(FName(*PeopleId));
			const FPortalisClassDef* C = FindClass(FName(*ClassId));
			if (P && C && !Name.IsEmpty())
			{
				List.Add(MakeDef(FName(*IdStr), Name, *P, *C, Figure, bFemale));
			}
		}
		CacheValid() = true;
		return List;
	}

	const FPortalisCharacterDef& Active()
	{
		FString Id;
		GConfig->GetString(TEXT("Portalis.Spieler"), TEXT("Aktiv"), Id, GGameUserSettingsIni);
		const TArray<FPortalisCharacterDef>& L = All();
		for (const FPortalisCharacterDef& C : L)
		{
			if (C.Id == FName(*Id) && C.bPlayable)
			{
				return C;
			}
		}
		for (const FPortalisCharacterDef& C : L)
		{
			if (C.bPlayable) { return C; }
		}
		// Noch kein Charakter (alle gelöscht): neutraler Platzhalter, bis im Menü einer erstellt ist
		static const FPortalisCharacterDef Fallback = MakeDef(TEXT("gast"), TEXT("Abenteurerin"), Peoples()[0], Classes()[0], TEXT("Echo"), true);
		return Fallback;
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

	/** Ein Namensteil wie im Backend: /^[A-ZÄÖÜ][a-zäöüß]{1,15}$/ */
	FText ValidatePart(const FString& Part, const FText& What)
	{
		if (Part.Len() < 2) { return FText::Format(LOCTEXT("NameKurz", "Der {0} braucht mindestens 2 Buchstaben."), What); }
		if (Part.Len() > 16) { return FText::Format(LOCTEXT("NameLang", "Der {0} darf höchstens 16 Buchstaben haben."), What); }
		const FString Upper = TEXT("ABCDEFGHIJKLMNOPQRSTUVWXYZÄÖÜ");
		const FString Lower = TEXT("abcdefghijklmnopqrstuvwxyzäöüß");
		int32 Idx = 0;
		if (!Upper.FindChar(Part[0], Idx)) { return FText::Format(LOCTEXT("NameGross", "Der {0} beginnt mit einem Großbuchstaben."), What); }
		for (int32 i = 1; i < Part.Len(); ++i)
		{
			if (!Lower.FindChar(Part[i], Idx)) { return FText::Format(LOCTEXT("NameZeichen", "Im {0} nach dem ersten Buchstaben nur kleine Buchstaben – keine Ziffern, Leerzeichen oder Zeichen."), What); }
		}
		return FText::GetEmpty();
	}

	FText ValidateName(const FString& First, const FString& Last)
	{
		FText E = ValidatePart(First, LOCTEXT("Vorname", "Vorname"));
		if (E.IsEmpty()) { E = ValidatePart(Last, LOCTEXT("Nachname", "Nachname")); }
		if (!E.IsEmpty()) { return E; }
		const FString Full = First + TEXT(" ") + Last;
		for (const FPortalisCharacterDef& C : All())
		{
			if (C.Name.ToString().Equals(Full, ESearchCase::IgnoreCase)) { return LOCTEXT("NameVergeben", "Diesen Namen trägt schon einer deiner Charaktere."); }
		}
		return FText::GetEmpty();
	}

	FText CheckNew(const FString& First, const FString& Last, FName PeopleId, FName ClassId)
	{
		const FPortalisPeopleDef* P = FindPeople(PeopleId);
		const FPortalisClassDef* C = FindClass(ClassId);
		FText Error = ValidateName(First, Last);
		if (!Error.IsEmpty()) { return Error; }
		if (!P || !C || !P->Classes.Contains(ClassId)) { return LOCTEXT("SkillungFalsch", "Diese Skillung gibt es nicht."); }
		if (!P->bPlayable || !C->bPlayable) { return LOCTEXT("NochNicht", "Dieses Volk ist noch nicht spielbar."); }
		if (IdList().Num() >= MaxCharacters) { return LOCTEXT("ZuViele", "Du hast schon 10 Charaktere."); }
		return FText::GetEmpty();
	}

	FName Create(const FString& First, const FString& Last, FName PeopleId, FName ClassId, const FString& Figure, bool bFemale, FText& OutError)
	{
		OutError = CheckNew(First, Last, PeopleId, ClassId);
		if (!OutError.IsEmpty()) { return NAME_None; }
		const FString Id = FString::Printf(TEXT("c%llx"), FDateTime::UtcNow().GetTicks() / 10000);
		return WriteCharacter(Id, First, Last, PeopleId, ClassId, Figure, bFemale, true);
	}

	FName WriteCharacter(const FString& Id, const FString& First, const FString& Last, FName PeopleId, FName ClassId, const FString& Figure, bool bFemale, bool bFresh)
	{
		const FString Name = First.IsEmpty() ? Last : Last.IsEmpty() ? First : First + TEXT(" ") + Last;
		TArray<FString> Ids = IdList();
		const FString S = SectionOf(FName(*Id));
		if (!bFresh)
		{
			// Vom Server übernommen: nur die Grunddaten auffrischen, Fortschritt auf diesem Rechner behalten
			GConfig->SetString(*S, TEXT("Name"), *Name, GGameUserSettingsIni);
			GConfig->SetString(*S, TEXT("Vorname"), *First, GGameUserSettingsIni);
			GConfig->SetString(*S, TEXT("Nachname"), *Last, GGameUserSettingsIni);
			GConfig->SetString(*S, TEXT("Volk"), *PeopleId.ToString(), GGameUserSettingsIni);
			SetIfMissing(S, TEXT("Skillung"), ClassId.ToString());
			SetIfMissing(S, TEXT("FreieSkillungen"), ClassId.ToString());
			SetIfMissing(S, TEXT("Figur"), Figure);
			FString Old;
			if (!GConfig->GetString(*S, TEXT("Weiblich"), Old, GGameUserSettingsIni)) { GConfig->SetBool(*S, TEXT("Weiblich"), bFemale, GGameUserSettingsIni); }
			if (!Ids.Contains(Id)) { Ids.Add(Id); }
			SaveIdList(Ids);
			return FName(*Id);
		}
		GConfig->EmptySection(*S, GGameUserSettingsIni);
		GConfig->SetString(*S, TEXT("Name"), *Name, GGameUserSettingsIni);
		GConfig->SetString(*S, TEXT("Vorname"), *First, GGameUserSettingsIni);
		GConfig->SetString(*S, TEXT("Nachname"), *Last, GGameUserSettingsIni);
		GConfig->SetString(*S, TEXT("Volk"), *PeopleId.ToString(), GGameUserSettingsIni);
		GConfig->SetString(*S, TEXT("Skillung"), *ClassId.ToString(), GGameUserSettingsIni);
		GConfig->SetString(*S, TEXT("FreieSkillungen"), *ClassId.ToString(), GGameUserSettingsIni);   // E66: weitere per Lehrer-Questreihe
		GConfig->SetString(*S, TEXT("Figur"), *Figure, GGameUserSettingsIni);
		GConfig->SetBool(*S, TEXT("Weiblich"), bFemale, GGameUserSettingsIni);
		GConfig->SetInt(*S, TEXT("Stufe"), 1, GGameUserSettingsIni);
		GConfig->SetInt(*S, TEXT("EP"), 0, GGameUserSettingsIni);
		if (!Ids.Contains(Id)) { Ids.Add(Id); }
		SaveIdList(Ids);
		return FName(*Id);
	}

	void KeepOnly(const TArray<FString>& ServerIds)
	{
		// Reihenfolge wie auf dem Server; Abschnitte entfernter Charaktere bleiben liegen (nichts ohne Rückfrage löschen)
		SaveIdList(ServerIds);
	}

	const FPortalisLookOptions& LookOptions(FName People)
	{
		static TMap<FName, FPortalisLookOptions> All;
		if (All.Num() == 0)
		{
			auto C = [](float R, float G, float B) { return FLinearColor(R, G, B); };
			auto T = [](const TCHAR* K, const TCHAR* V) { return TPair<FText, FText>(FText::FromString(K), FText::FromString(V)); };
			auto O = [](const TCHAR* N, FLinearColor Col) { return TPair<FText, FLinearColor>(FText::FromString(N), Col); };
			{
				FPortalisLookOptions L;   // Menschen: Erde zeigt sich in Kultur und Ausrüstung (E53)
				L.bSkinMaterial = false;
				L.GlowLabel = LOCTEXT("GlowMensch", "Kristall-Amulett");
				L.Glows = { O(TEXT("Bernstein"), C(1.f, 0.62f, 0.2f)), O(TEXT("Bergkristall"), C(0.9f, 0.95f, 1.f)), O(TEXT("Sternblau"), C(0.35f, 0.55f, 1.f)), O(TEXT("Rosenquarz"), C(1.f, 0.55f, 0.65f)) };
				L.Traits = { T(TEXT("Körper"), TEXT("Fleisch und Blut, große Vielfalt, 1,55–1,90 m.")),
					T(TEXT("Erde"), TEXT("Stein, Metall und Kristall statt Element am Körper: Rüstung, Burgen, Bergbau.")),
					T(TEXT("Licht"), TEXT("Ein Kristall-Amulett der Sternwacht leuchtet sanft in der Farbe deiner Wahl.")),
					T(TEXT("Zeichen"), TEXT("Ordenszeichen auf Hand oder Hals: Stern, Schild oder Sonne.")) };
				L.EffectsLabel = LOCTEXT("EffMensch", "Amulett leuchtet");
				All.Add(TEXT("mensch"), L);
			}
			{
				FPortalisLookOptions L;   // Ezhari: Glut unter rissiger Aschehaut
				L.Skins = { O(TEXT("Ruß"), C(0.05f, 0.045f, 0.04f)), O(TEXT("Schiefer"), C(0.16f, 0.16f, 0.17f)), O(TEXT("Ocker"), C(0.32f, 0.2f, 0.08f)), O(TEXT("Rotbraun"), C(0.28f, 0.09f, 0.05f)) };
				L.Glows = { O(TEXT("Orange"), C(1.f, 0.42f, 0.06f)), O(TEXT("Rot"), C(1.f, 0.12f, 0.04f)), O(TEXT("Gold"), C(1.f, 0.75f, 0.2f)), O(TEXT("Weißblau (sehr heiß)"), C(0.45f, 0.7f, 1.f)) };
				L.GlowLabel = LOCTEXT("GlowEzhari", "Glutrisse");
				L.GlowLevels[0] = 3.f; L.GlowLevels[1] = 7.f; L.GlowLevels[2] = 12.f;
				L.Traits = { T(TEXT("Körper"), TEXT("Glut unter einer Haut aus dunkler, rissiger Asche – durch die Risse scheint Licht.")),
					T(TEXT("Haare"), TEXT("Keine Haare: Flammenkamm oder glimmende Strähnen.")),
					T(TEXT("Licht"), TEXT("Augen wie glühende Kohlen, die Glut wird im Kampf heller.")),
					T(TEXT("Zeichen"), TEXT("Herdzeichen: helle Linien an Armen und Brust zeigen die Sippe.")) };
				L.EffectsLabel = LOCTEXT("EffEzhari", "Flammen in den Händen");
				All.Add(TEXT("ezhari"), L);
			}
			{
				FPortalisLookOptions L;   // Aeren (Kennung rhimen): Luft, Windlinien
				L.Skins = { O(TEXT("Wolkenweiß"), C(0.8f, 0.82f, 0.85f)), O(TEXT("Silbergrau"), C(0.6f, 0.62f, 0.65f)), O(TEXT("Himmelblau"), C(0.5f, 0.62f, 0.78f)), O(TEXT("Sturmgrau"), C(0.3f, 0.32f, 0.38f)) };
				L.Glows = { O(TEXT("Türkis"), C(0.62f, 1.f, 0.92f)), O(TEXT("Silber"), C(0.9f, 0.92f, 1.f)), O(TEXT("Blitzblau"), C(0.45f, 0.7f, 1.f)), O(TEXT("Dämmerviolett"), C(0.8f, 0.6f, 1.f)) };
				L.GlowLabel = LOCTEXT("GlowAeren", "Windlinien");
				L.GlowLevels[0] = 1.2f; L.GlowLevels[1] = 2.4f; L.GlowLevels[2] = 4.f;
				L.Traits = { T(TEXT("Körper"), TEXT("Leicht und hochgewachsen, Haut blass wie Wolken, durchzogen von feinen Windlinien.")),
					T(TEXT("Haare"), TEXT("Haar wie Federn oder wehende Nebelfäden, die nie still liegen.")),
					T(TEXT("Licht"), TEXT("Die Linien schimmern kühl, wenn Wind aufkommt oder sie Luftmagie wirken.")),
					T(TEXT("Zeichen"), TEXT("Sturmzeichen: helle Bögen auf Schultern und Rücken.")) };
				L.EffectsLabel = LOCTEXT("EffAeren", "Kühles Windleuchten");
				All.Add(TEXT("rhimen"), L);
			}
			{
				FPortalisLookOptions L;   // Velthari: Rinde, Ranken, Leuchtadern
				L.Skins = { O(TEXT("Birkenweiß"), C(0.62f, 0.6f, 0.52f)), O(TEXT("Buchengrau"), C(0.35f, 0.33f, 0.3f)), O(TEXT("Eichenbraun"), C(0.2f, 0.13f, 0.07f)), O(TEXT("Kirschrot"), C(0.32f, 0.12f, 0.09f)) };
				L.Glows = { O(TEXT("Moosgrün"), C(0.5f, 0.95f, 0.35f)), O(TEXT("Bernstein"), C(1.f, 0.7f, 0.25f)), O(TEXT("Frühlingsgrün"), C(0.75f, 1.f, 0.4f)), O(TEXT("Blütenrosa"), C(1.f, 0.55f, 0.75f)) };
				L.GlowLabel = LOCTEXT("GlowVelthari", "Leuchtadern");
				L.GlowLevels[0] = 0.8f; L.GlowLevels[1] = 1.6f; L.GlowLevels[2] = 3.f;
				L.Traits = { T(TEXT("Körper"), TEXT("Gewachsen, nicht geboren: Haut aus junger Rinde, Borke an Schultern und Armen wie Rüstung.")),
					T(TEXT("Haare"), TEXT("Laub, Ranken oder Moos statt Haaren, mit Blüten und Beeren – ändert sich mit der Jahreszeit.")),
					T(TEXT("Licht"), TEXT("Feine Leuchtadern, nachts und beim Wirken von Naturmagie sichtbar.")),
					T(TEXT("Zeichen"), TEXT("Saftmalerei über Augen und Wangen zeigt den Kronenbaum der Herkunft.")) };
				L.EffectsLabel = LOCTEXT("EffVelthari", "Grünes Waldleuchten");
				All.Add(TEXT("velthari"), L);
			}
			{
				FPortalisLookOptions L;   // Nerai: Wasser, Perlmutt und Strömungslinien
				L.Skins = { O(TEXT("Seegrün"), C(0.14f, 0.38f, 0.42f)), O(TEXT("Perlmutt"), C(0.7f, 0.75f, 0.8f)), O(TEXT("Tiefseeblau"), C(0.07f, 0.14f, 0.32f)), O(TEXT("Korallengrau"), C(0.45f, 0.36f, 0.38f)) };
				L.Glows = { O(TEXT("Aqua"), C(0.3f, 0.9f, 1.f)), O(TEXT("Gischtweiß"), C(0.92f, 0.97f, 1.f)), O(TEXT("Lagunentürkis"), C(0.2f, 1.f, 0.75f)), O(TEXT("Tiefseeviolett"), C(0.55f, 0.45f, 1.f)) };
				L.GlowLabel = LOCTEXT("GlowNerai", "Strömungslinien");
				L.GlowLevels[0] = 1.5f; L.GlowLevels[1] = 3.f; L.GlowLevels[2] = 5.f;
				L.Traits = { T(TEXT("Körper"), TEXT("Geschmeidig, Haut mit feinem Schuppenschimmer wie Perlmutt, immer leicht feucht.")),
					T(TEXT("Haare"), TEXT("Lange Strähnen wie Seetang oder fließendes Wasser, mit Muscheln geschmückt.")),
					T(TEXT("Licht"), TEXT("Strömungslinien leuchten wie Wasser im Mondlicht, heller bei Gezeitenmagie.")),
					T(TEXT("Zeichen"), TEXT("Gezeitenringe: Kreise auf Armen und Stirn, je einer für eine große Reise.")) };
				L.EffectsLabel = LOCTEXT("EffNerai", "Wasserschimmer");
				All.Add(TEXT("nerai"), L);
			}
		}
		const FPortalisLookOptions* L = All.Find(People);
		return L ? *L : All[TEXT("mensch")];
	}

	FPortalisLook GetLook(FName CharId)
	{
		FPortalisLook L;
		const FString S = SectionOf(CharId);
		GConfig->GetInt(*S, TEXT("Haut"), L.Skin, GGameUserSettingsIni);
		GConfig->GetInt(*S, TEXT("Leuchtfarbe"), L.Glow, GGameUserSettingsIni);
		GConfig->GetInt(*S, TEXT("Leuchtstaerke"), L.Strength, GGameUserSettingsIni);
		GConfig->GetInt(*S, TEXT("Groesse"), L.Height, GGameUserSettingsIni);
		GConfig->GetBool(*S, TEXT("Effekte"), L.bEffects, GGameUserSettingsIni);
		L.Strength = FMath::Clamp(L.Strength, 0, 2);
		L.Height = FMath::Clamp(L.Height, 0, 2);
		return L;
	}

	void SetLook(FName CharId, const FPortalisLook& L)
	{
		const FString S = SectionOf(CharId);
		GConfig->SetInt(*S, TEXT("Haut"), L.Skin, GGameUserSettingsIni);
		GConfig->SetInt(*S, TEXT("Leuchtfarbe"), L.Glow, GGameUserSettingsIni);
		GConfig->SetInt(*S, TEXT("Leuchtstaerke"), L.Strength, GGameUserSettingsIni);
		GConfig->SetInt(*S, TEXT("Groesse"), L.Height, GGameUserSettingsIni);
		GConfig->SetBool(*S, TEXT("Effekte"), L.bEffects, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}

	float HeightScale(int32 Height)
	{
		return Height <= 0 ? 0.94f : (Height >= 2 ? 1.06f : 1.f);
	}

	bool IsMenuWorld(const UObject* WorldOrOuter)
	{
		const UWorld* World = Cast<UWorld>(WorldOrOuter);
		if (!World && WorldOrOuter) { World = WorldOrOuter->GetWorld(); }
		return World && World->GetName() == TEXT("Entry");
	}

	const TCHAR* MenuMap()
	{
		return TEXT("/Engine/Maps/Entry");
	}

	void Delete(FName Id)
	{
		TArray<FString> Ids = IdList();
		Ids.Remove(Id.ToString());
		GConfig->EmptySection(*SectionOf(Id), GGameUserSettingsIni);
		SaveIdList(Ids);
	}

	FString RandomFirstName(FName PeopleId, bool bFemale)
	{
		const FPortalisPeopleDef* P = FindPeople(PeopleId);
		const TArray<FString>* Names = P ? (bFemale ? &P->NamesFemale : &P->NamesMale) : nullptr;
		return Names && Names->Num() ? (*Names)[FMath::RandRange(0, Names->Num() - 1)] : FString();
	}

	FString RandomSurname(FName PeopleId)
	{
		const FPortalisPeopleDef* P = FindPeople(PeopleId);
		return P && P->Surnames.Num() ? P->Surnames[FMath::RandRange(0, P->Surnames.Num() - 1)] : FString();
	}

	bool& ChosenThisSession()
	{
		static bool bChosen = false;
		return bChosen;
	}
}

#undef LOCTEXT_NAMESPACE
