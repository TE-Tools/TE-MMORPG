#include "PortalisTourSubsystem.h"
#include "PortalisHUD.h"
#include "PortalisCharacters.h"
#include "PortalisInventory.h"
#include "Kismet/GameplayStatics.h"
#include "PortalisCharacterSelect.h"
#include "PortalisWindows.h"
#include "PortalisLog.h"
#include "PortalisDayNightSubsystem.h"
#include "PortalisMMOCamera.h"
#include "PortalisCombat.h"
#include "HAL/IConsoleManager.h"

#include "Camera/CameraActor.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/KismetMathLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ShaderCompiler.h"
#include "AssetCompilingManager.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "UnrealClient.h"

namespace
{
	const TCHAR* TourFlag = TEXT("PortalisTour");
	constexpr double SettleSeconds = 20.0;       // Texturen und Nanite nachladen lassen
	constexpr double PositionSeconds = 4.0;      // nach Kamerawechsel
	constexpr double CaptureSeconds = 2.0;       // Screenshot schreiben lassen
	constexpr double MaxShaderWaitSeconds = 4.0 * 3600.0;
}

bool UPortalisTourSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	return FParse::Param(FCommandLine::Get(), TourFlag) && Super::ShouldCreateSubsystem(Outer);
}

void UPortalisTourSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (!InWorld.IsGameWorld())
	{
		return;
	}

	Shots = {
		{TEXT("01_spielerkamera"), FVector::ZeroVector, FRotator::ZeroRotator, false},
		{TEXT("02_hinter_dem_spieler"), FVector(-450, 0, 180), FRotator::ZeroRotator, true},
		{TEXT("03_ueberblick"), FVector(-3500, -3500, 2500), FRotator::ZeroRotator, true},
		{TEXT("04_blick_nord"), FVector(0, 0, 250), FRotator(-4, 0, 0), false},
		{TEXT("05_blick_ost"), FVector(0, 0, 250), FRotator(-4, 90, 0), false},
		{TEXT("06_blick_sued"), FVector(0, 0, 250), FRotator(-4, 180, 0), false},
		{TEXT("07_blick_west"), FVector(0, 0, 250), FRotator(-4, 270, 0), false},
		{TEXT("08_morgen_0700"), FVector(-3500, -3500, 2500), FRotator::ZeroRotator, true, 7.0f},
		{TEXT("09_mittag_1230"), FVector(-3500, -3500, 2500), FRotator::ZeroRotator, true, 12.5f},
		{TEXT("10_abend_1820"), FVector(-3500, -3500, 2500), FRotator::ZeroRotator, true, 18.33f},
		{TEXT("11_nacht_2230"), FVector(-3500, -3500, 2500), FRotator::ZeroRotator, true, 22.5f},
		{TEXT("12_mmo_kamera"), FVector::ZeroVector, FRotator::ZeroRotator, false, 10.0f},
		// Wald zur Laufzeit (P2-60): Südrand des Nordwalds und Blick über den Graufichtenwald (Start bei 68, 19 m)
		{TEXT("W1_nordwald_rand"), FVector(-2840, 19800, 250), FRotator(-2, 90, 0), false, 10.0f},
		{TEXT("W2_graufichtenwald"), FVector(-18840, 10120, 1500), FRotator(-15, 135, 0), false, 10.0f},
		{TEXT("WA_waffe_nah"), FVector(110, 120, 60), FRotator::ZeroRotator, true, 10.0f},   // Element-Waffe (P2-62)
		{TEXT("W3_dorf_von_oben"), FVector(-4500, -2000, 2500), FRotator(-25, 45, 0), false, 10.0f},
		{TEXT("13_luftbild_weit"), FVector(-75000, -75000, 55000), FRotator::ZeroRotator, true, 10.0f},
		{TEXT("14_blick_zum_fluss"), FVector(0, 0, 2500), FRotator(-10, 0, 0), false, 10.0f},
		{TEXT("15_blick_zum_see"), FVector(0, 0, 2500), FRotator(-10, 221, 0), false, 10.0f},
		{TEXT("16_am_fluss"), FVector(23000, 950, 600), FRotator(-8, 90, 0), false, 10.0f},
		{TEXT("17_menue"), FVector::ZeroVector, FRotator::ZeroRotator, false, 10.0f},
		{TEXT("18_dauerlauf"), FVector::ZeroVector, FRotator::ZeroRotator, false, 10.0f},
		{TEXT("19_kampf"), FVector::ZeroVector, FRotator::ZeroRotator, false, 10.0f},
		{TEXT("20_oberflaeche_anpassen"), FVector::ZeroVector, FRotator::ZeroRotator, false, 10.0f},
		{TEXT("21_waffe_a"), FVector(-190, -90, 140), FRotator::ZeroRotator, true, 10.0f},
		{TEXT("21_waffe_b"), FVector(-190, -90, 140), FRotator::ZeroRotator, true, 10.0f},
		{TEXT("21_waffe_c"), FVector(-190, -90, 140), FRotator::ZeroRotator, true, 10.0f},
		{TEXT("21_waffe_d"), FVector(-190, -90, 140), FRotator::ZeroRotator, true, 10.0f},
		{TEXT("22_schlag"), FVector(160, -260, 140), FRotator::ZeroRotator, true, 10.0f},
		{TEXT("23_monsterlager"), FVector::ZeroVector, FRotator::ZeroRotator, false, 10.0f},
		{TEXT("24_monsterkampf"), FVector::ZeroVector, FRotator::ZeroRotator, false, 10.0f},
		{TEXT("25_stufenaufstieg"), FVector::ZeroVector, FRotator::ZeroRotator, false, 10.0f},
		{TEXT("26_karte_gebiet"), FVector::ZeroVector, FRotator::ZeroRotator, false, 10.0f},
		{TEXT("27_torwahl"), FVector::ZeroVector, FRotator::ZeroRotator, false, 10.0f},
		{TEXT("29_taschen"), FVector::ZeroVector, FRotator::ZeroRotator, false, 10.0f},
		{TEXT("30_charakterfenster"), FVector::ZeroVector, FRotator::ZeroRotator, false, 10.0f},
		{TEXT("31_abenteuerfuehrer"), FVector::ZeroVector, FRotator::ZeroRotator, false, 10.0f},
		{TEXT("32_gruppe"), FVector::ZeroVector, FRotator::ZeroRotator, false, 10.0f},
		{TEXT("33_fuehrer_geschichte"), FVector::ZeroVector, FRotator::ZeroRotator, false, 10.0f},
		{TEXT("34_namensschilder_ziel"), FVector::ZeroVector, FRotator::ZeroRotator, false, 10.0f},
		{TEXT("35_ausruestung"), FVector::ZeroVector, FRotator::ZeroRotator, false, 10.0f},
		{TEXT("28_tor_frostkamm"), FVector::ZeroVector, FRotator::ZeroRotator, false, 10.0f},
		{TEXT("38_sturz"), FVector::ZeroVector, FRotator::ZeroRotator, false, 10.0f},   // Fallschaden (P2-31, PC 2)
		{TEXT("37_dorfbewohner"), FVector(500, 300, 350), FRotator(-14, -115, 0), false, 10.0f},   // neue Figuren am Platz (PC 2)
		{TEXT("37b_figuren_nah"), FVector(-150, -250, 40), FRotator(-6, -98, 0), false, 10.0f},   // Aussehen der NPCs aus der Nähe (Farben, Größe)
		{TEXT("36_hieb_a"), FVector(40, 260, 110), FRotator::ZeroRotator, true, 10.0f},   // Schwerthieb von der Seite (PC 2)
		{TEXT("36_hieb_b"), FVector(40, 260, 110), FRotator::ZeroRotator, true, 10.0f},
		{TEXT("36_hieb_c"), FVector(40, 260, 110), FRotator::ZeroRotator, true, 10.0f},
		{TEXT("36_hieb_d"), FVector(40, 260, 110), FRotator::ZeroRotator, true, 10.0f},
		{TEXT("36_hieb_e"), FVector(40, 260, 110), FRotator::ZeroRotator, true, 10.0f},
	};
	if (InWorld.GetMapName().Contains(TEXT("Glutkessel")))
	{
		// Zauber-Bilder GD/GE brauchen eine Fernkampf-Figur (Zerah): sonst einmal umschalten und die Karte neu laden (Test T-5, PC 2)
		static bool bSwitchedForCaster = false;
		FString Only;
		FParse::Value(FCommandLine::Get(), TEXT("PortalisTourNur="), Only);
		if (!bSwitchedForCaster && (Only.IsEmpty() || Only.Contains(TEXT("GD")) || Only.Contains(TEXT("GE"))) && PortalisCharacters::Active().ClassId != TEXT("fernkampf"))
		{
			if (const FPortalisCharacterDef* Caster = PortalisCharacters::All().FindByPredicate([](const FPortalisCharacterDef& C) { return C.ClassId == TEXT("fernkampf") && C.bPlayable; }))
			{
				bSwitchedForCaster = true;
				PortalisCharacters::SetActive(Caster->Id);
				UE_LOG(LogPortalis, Display, TEXT("[Tour] für GD/GE auf %s umgeschaltet, lade neu"), *Caster->Name.ToString());
				UGameplayStatics::OpenLevel(&InWorld, FName(TEXT("Glutkessel")), true, TEXT("?PortalisTour"));
				return;
			}
		}
		// Feuer-Startgebiet: Start auf Asharra (10, −20 m); Versätze relativ dazu
		Shots = {
			{TEXT("G0_charakterwahl"), FVector::ZeroVector, FRotator::ZeroRotator, false, 14.0f},
			{TEXT("GK_charakter_erstellen"), FVector::ZeroVector, FRotator::ZeroRotator, false, 14.0f},
			{TEXT("G1_spielerkamera"), FVector::ZeroVector, FRotator::ZeroRotator, false, 14.0f},
			{TEXT("G2_hinter_dem_spieler"), FVector(-450, 0, 180), FRotator::ZeroRotator, true, 14.0f},
			{TEXT("G3_asharra_von_oben"), FVector(-14000, 14000, 9000), FRotator::ZeroRotator, true, 14.0f},
			{TEXT("G4_lavasee"), FVector(29000, 22000, 1600), FRotator(-9, 51, 0), false, 14.0f},
			{TEXT("G5_krater_luftbild"), FVector(0, -78000, 60000), FRotator(-35, 90, 0), false, 14.0f},
			{TEXT("G6_lavarinne"), FVector(29000, -10000, -1400), FRotator(-4, 23, 0), false, 14.0f},
			{TEXT("G7_nacht"), FVector(-14000, 14000, 9000), FRotator::ZeroRotator, true, 22.5f},
			{TEXT("G8_karte"), FVector::ZeroVector, FRotator::ZeroRotator, false, 14.0f},
			{TEXT("G9_feuergestalt"), FVector(260, 120, 120), FRotator::ZeroRotator, true, 22.5f},
			{TEXT("GA_portal"), FVector(-500, -700, 230), FRotator(-6, 45, 0), false, 14.0f},
			{TEXT("GB_asharra_strasse"), FVector(-1500, -9000, -1400), FRotator(2, 100, 0), false, 14.0f},
			{TEXT("GC_glutlinge"), FVector(48000, -3000, 800), FRotator(-8, 10, 0), false, 14.0f},
			{TEXT("GD_glutrufer_kampf"), FVector(-420, 220, 190), FRotator::ZeroRotator, true, 14.0f},
			{TEXT("GE_glutrufer_strahl"), FVector(-150, 480, 160), FRotator::ZeroRotator, true, 14.0f},
			{TEXT("GF_herdstein_figuren"), FVector(-1000, -300, 450), FRotator(-10, 90, 0), false, 14.0f},
			{TEXT("GG_obsidianhain"), FVector::ZeroVector, FRotator::ZeroRotator, false, 14.0f},
			{TEXT("GH_dampfquellen"), FVector::ZeroVector, FRotator::ZeroRotator, false, 14.0f},
			{TEXT("GI_lava"), FVector::ZeroVector, FRotator::ZeroRotator, false, 14.0f},
		};
	}
	if (InWorld.GetMapName().Contains(TEXT("Frostkamm")))
	{
		// Frost-Startgebiet (P2-14, PC 2): Start vor der Halle des Stillen Frosts (−140, 0 m); Versätze relativ dazu
		Shots = {
			{TEXT("F1_spielerkamera"), FVector::ZeroVector, FRotator::ZeroRotator, false, 11.0f},
			{TEXT("F2_hinter_dem_spieler"), FVector(-450, 0, 180), FRotator::ZeroRotator, true, 11.0f},
			{TEXT("F3_velmhir_von_oben"), FVector(16000, -12000, 7000), FRotator::ZeroRotator, true, 11.0f},
			{TEXT("F4_gefrorener_see"), FVector(36000, -12000, 1500), FRotator(-6, 70, 0), false, 11.0f},
			{TEXT("F5_tal_luftbild"), FVector(14000, -105000, 52000), FRotator(-28, 90, 0), false, 11.0f},
			{TEXT("F6_gletscherzunge"), FVector(16000, 30000, 4500), FRotator(-8, 80, 0), false, 11.0f},
			{TEXT("F7_nacht"), FVector(16000, -12000, 7000), FRotator::ZeroRotator, true, 22.5f},
			{TEXT("F8_eisfall"), FVector(-32000, 26000, 1800), FRotator(-4, 175, 0), false, 11.0f},
			{TEXT("F9_heisse_quellen"), FVector(56000, -36000, 1800), FRotator(-22, -80, 0), false, 11.0f},
			{TEXT("F10_velmhir_markt"), FVector(10000, -2500, 900), FRotator(-9, 180, 0), false, 11.0f},
			{TEXT("F11_halle_und_galerie"), FVector(2500, 9000, 2600), FRotator(-14, -150, 0), false, 11.0f},
			{TEXT("F12_velmhir_abend"), FVector(10000, -2500, 900), FRotator(-9, 180, 0), false, 19.5f},
			{TEXT("F13_reiflinge_am_eisfall"), FVector(-38000, 30000, 0), FRotator(-6, 180, 0), false, 11.0f},
			{TEXT("F14_seeschatten"), FVector(51000, 2000, -300), FRotator(-6, 10, 0), false, 11.0f},
			{TEXT("F15_raureifwaechter_pforte"), FVector(39000, 72500, 7200), FRotator(-9, 90, 0), false, 11.0f},
			{TEXT("F16_schneewoelfe"), FVector(-24000, -38000, 0), FRotator(-6, -135, 0), false, 11.0f},
			{TEXT("F17_eisweberin_neyla"), FVector(-1400, -650, 120), FRotator(-4, 133, 0), false, 11.0f},
			{TEXT("F18_schneehuehner"), FVector(21500, -42500, -400), FRotator(-10, -135, 0), false, 11.0f},
			{TEXT("F19_schwebefelsen"), FVector(20000, 15000, 3400), FRotator(-5, 146, 0), false, 11.0f},   // Windkamm (P2-23)
			{TEXT("F20_haengebruecken"), FVector(-3800, 20500, 4100), FRotator(-4, 56, 0), false, 11.0f},
			// Questsystem (P2-19): „!“ über Neyla, dann Gespräch, Verfolger, Questbuch, Abgabe, Abschluss (portalis.QuestTest 1–5)
			{TEXT("FQ0_questzeichen"), FVector(-1900, -300, 200), FRotator(-2, 150, 0), false, 11.0f},
			{TEXT("FQ1_quest_angebot"), FVector::ZeroVector, FRotator::ZeroRotator, false, 11.0f},
			{TEXT("FQ2_quest_verfolger"), FVector::ZeroVector, FRotator::ZeroRotator, false, 11.0f},
			{TEXT("FQ3_questbuch"), FVector::ZeroVector, FRotator::ZeroRotator, false, 11.0f},
			{TEXT("FQ4_quest_abgabe"), FVector::ZeroVector, FRotator::ZeroRotator, false, 11.0f},
			{TEXT("FQ5_quest_fertig"), FVector::ZeroVector, FRotator::ZeroRotator, false, 11.0f},
		};
	}
	if (InWorld.GetMapName().Contains(TEXT("Zollfeste")))
	{
		// Dungeon „Die Zollfeste“ (P2-44): Start in der Eingangshalle (0, −3 m)
		Shots = {
			{TEXT("Z1_eingangshalle"), FVector(0, -400, 250), FRotator(-5, 90, 0), false, 10.0f},
			{TEXT("Z2_torhof"), FVector(-1400, 3200, 900), FRotator(-22, 60, 0), false, 10.0f},
			{TEXT("Z3_lagerhalle_marga"), FVector(4000, 3300, 700), FRotator(-15, 20, 0), false, 10.0f},
			{TEXT("Z4_staubgrube_brutmutter"), FVector(-1200, 8400, -200), FRotator(-15, 70, 0), false, 10.0f},
			{TEXT("Z5_zollhalle"), FVector(-1500, 13800, 700), FRotator(-18, 60, 0), false, 10.0f},
		};
	}
	if (InWorld.GetMapName().Contains(TEXT("HoheMark")))
	{
		// Die Hohe Mark (Akt I, PC 2 02.12.): Start auf der Marktstraße (−40, 6 m); Versätze relativ dazu
		Shots = {
			{TEXT("H1_spielerkamera"), FVector::ZeroVector, FRotator::ZeroRotator, false, 10.0f},
			{TEXT("H2_bruecke"), FVector(1000, -6600, 1100), FRotator(-8, 56, 0), false, 10.0f},
			{TEXT("H3_marktplatz"), FVector(-7000, -600, 2100), FRotator(-23, 45, 0), false, 10.0f},
			{TEXT("H4_falkenwehr_ruine"), FVector(-39000, 53400, 6000), FRotator(-9, 130, 0), false, 10.0f},
			{TEXT("H5_nordwachturm"), FVector(13000, 71400, 5000), FRotator(-9, 53, 0), false, 10.0f},
			{TEXT("H6_zollfeste"), FVector(60000, -64600, 4800), FRotator(-5, 0, 0), false, 10.0f},
			{TEXT("H7_luftbild"), FVector(4000, -60600, 24000), FRotator(-25, 90, 0), false, 10.0f},
			{TEXT("H8_weidenufer"), FVector(0, -22100, 200), FRotator(-5, 238, 0), false, 10.0f},
		};
	}
	if (InWorld.GetMapName().Contains(TEXT("Gruenschleier")))
	{
		// Natur-Startgebiet (P2-15, PC 2): Start auf dem Platz von Lethwyn (0, −30 m); Versätze relativ dazu
		Shots = {
			{TEXT("N1_spielerkamera"), FVector::ZeroVector, FRotator::ZeroRotator, false, 10.0f},
			{TEXT("N2_hinter_dem_spieler"), FVector(-450, 0, 180), FRotator::ZeroRotator, true, 10.0f},
			{TEXT("N3_lethwyn_von_oben"), FVector(-9000, -15000, 9000), FRotator::ZeroRotator, true, 10.0f},
			{TEXT("N4_kronenbaeume"), FVector(6000, 7000, 1800), FRotator(6, 140, 0), false, 10.0f},
			{TEXT("N5_wasserfall"), FVector(33000, 36000, -200), FRotator(4, 113, 0), false, 10.0f},
			{TEXT("N6_luftbild"), FVector(0, -107000, 39000), FRotator(-25, 90, 0), false, 10.0f},
			{TEXT("N7_nacht"), FVector(-9000, -15000, 9000), FRotator::ZeroRotator, true, 22.5f},
			{TEXT("N8_pilzhain"), FVector(-34000, -53000, 1100), FRotator(-8, -146, 0), false, 21.0f},
			{TEXT("N9_moor_morgens"), FVector(47000, -40000, 0), FRotator(-6, -41, 0), false, 7.0f},
			{TEXT("N10_lichtung"), FVector(-43000, 5000, 1300), FRotator(-12, 196, 0), false, 10.0f},
			{TEXT("N11_verwurzelte_pforte"), FVector(-60000, 57000, 3800), FRotator(-6, 90, 0), false, 10.0f},
			{TEXT("N12_wurzelsprecher_tahren"), FVector(-300, 3300, 120), FRotator(-4, 70, 0), false, 10.0f},
			{TEXT("N13_dornfuechse"), FVector(-42500, 10000, 1000), FRotator(-10, 135, 0), false, 10.0f},
			{TEXT("N14_blumenwiese"), FVector(-1800, -1200, 220), FRotator(-8, 40, 0), false, 10.0f},
			{TEXT("N15_feen_abend"), FVector(-1800, -1200, 220), FRotator(-8, 40, 0), false, 19.8f},
			{TEXT("N16_gasthaus"), FVector(0, 4600, 350), FRotator(-3, 90, 0), false, 10.0f},
			{TEXT("N17_schankraum"), FVector(500, 8300, 250), FRotator(-6, 105, 0), false, 10.0f},
			{TEXT("N18_stadt_von_oben"), FVector(0, -6000, 5500), FRotator(-28, 90, 0), false, 10.0f},
			{TEXT("V1_tiervergleich"), FVector(0, 250, 220), FRotator(-6, 90, 0), false, 10.0f},   // nur mit -PortalisTierVergleich
		};
	}
	if (InWorld.GetMapName().Contains(TEXT("KalteKammer")))
	{
		// Erste Instanz (P2-18, PC 2): Start in der Eingangshalle (0, −3 m); Versätze relativ dazu
		Shots = {
			{TEXT("K1_spielerkamera"), FVector::ZeroVector, FRotator::ZeroRotator, false, 12.0f},
			{TEXT("K2_eingangshalle"), FVector(0, 1100, 400), FRotator(-12, -90, 0), false, 12.0f},
			{TEXT("K3_frosthalle"), FVector(1300, 4000, -500), FRotator(-12, 140, 0), false, 12.0f},
			{TEXT("K4_schmelzgrotte"), FVector(-3900, 5100, -600), FRotator(-10, 180, 0), false, 12.0f},
			{TEXT("K5_wachhalle"), FVector(2500, 8000, -1200), FRotator(-14, 150, 0), false, 12.0f},
			{TEXT("K6_kammer_der_pforte"), FVector(1000, 12000, -1700), FRotator(0, 90, 0), false, 12.0f},
		};
	}
	if (InWorld.GetMapName().Contains(TEXT("Gezeitenbucht")))
	{
		// Wasser-Startgebiet der Nerai (P2-24, PC 2): Start am Nordrand des Hauptplatzes von Maelis (0, 2 m, Deck 2,2 m),
		// Blick nach Süden; Versätze relativ dazu (Ziel in Weltmetern minus Start)
		Shots = {
			{TEXT("M1_spielerkamera"), FVector::ZeroVector, FRotator::ZeroRotator, false, 10.0f},
			{TEXT("M2_hinter_dem_spieler"), FVector(0, 450, 180), FRotator::ZeroRotator, true, 10.0f},
			{TEXT("M3_maelis_von_oben"), FVector(-6000, 9000, 6000), FRotator::ZeroRotator, true, 10.0f},
			{TEXT("M4_strand"), FVector(15000, 7300, 0), FRotator(-4, 212, 0), false, 10.0f},
			{TEXT("M5_luftbild"), FVector(0, -70200, 24700), FRotator(-22, 90, 0), false, 10.0f},
			{TEXT("M6_leuchtturm"), FVector(-9500, -9700, 300), FRotator(14, 219, 0), false, 10.0f},
			{TEXT("M7_hafen"), FVector(3000, -6200, 200), FRotator(-8, 305, 0), false, 10.0f},
			{TEXT("M8_gezeitentuempel"), FVector(-18000, 4800, 100), FRotator(-15, 144, 0), false, 10.0f},
			{TEXT("M9_grotte"), FVector(-36000, 9800, 0), FRotator(2, 120, 0), false, 10.0f},
			{TEXT("M10_flussdelta"), FVector(25000, 11800, 900), FRotator(-10, 45, 0), false, 10.0f},
			{TEXT("M11_steinkreis"), FVector(-16000, 28800, 3100), FRotator(-12, 135, 0), false, 10.0f},
			{TEXT("M12_riffhaie"), FVector(12000, -17200, 100), FRotator(-10, 315, 0), false, 10.0f},
			{TEXT("M13_strandviertel"), FVector(0, 4300, 300), FRotator(-8, 90, 0), false, 10.0f},
			{TEXT("M14_lehrer"), FVector(0, 8600, 150), FRotator(-3, 90, 0), false, 10.0f},
			{TEXT("M15_abend"), FVector(-6000, 9000, 6000), FRotator::ZeroRotator, true, 19.5f},
			{TEXT("M16_nacht"), FVector(-6000, 9000, 6000), FRotator::ZeroRotator, true, 22.5f},
			// Blick schräg nach unten aufs Meer (Thomas 06.12.: „wenn man das Bild nach unten neigt, ist das Wasser weg“)
			{TEXT("M17_meer_schraeg"), FVector(3000, -6200, 600), FRotator(-35, 270, 0), false, 10.0f},
			{TEXT("M18_meer_steil"), FVector(3000, -6200, 900), FRotator(-70, 270, 0), false, 10.0f},
			{TEXT("M19_kamera_unter_wasser"), FVector(3000, -6200, -360), FRotator(5, 270, 0), false, 10.0f},   // Start-Figur auf 3,2 m → Kamera 40 cm unter Wasser
		};
	}
	// -PortalisTourNur=18+19 macht nur die Bilder, deren Name so beginnt (schneller Test)
	FString Only;
	if (FParse::Value(FCommandLine::Get(), TEXT("PortalisTourNur="), Only))
	{
		TArray<FString> Prefixes;
		Only.ParseIntoArray(Prefixes, TEXT("+"));
		Shots.RemoveAll([&Prefixes](const FShot& S) { return !Prefixes.ContainsByPredicate([&S](const FString& P) { return S.Name.StartsWith(P); }); });
	}
	if (Shots.Num() == 0)
	{
		// -PortalisTourNur passte auf kein Bild dieser Karte (jede Karte hat eigene Namen, z. B. G1_ im Glutkessel): beenden statt abstürzen
		Report(FString::Printf(TEXT("Keine Bilder für %s mit diesem Filter – Tour fertig nach 0 s"), *InWorld.GetMapName()));
		FPlatformMisc::RequestExit(false, TEXT("PortalisTour"));
		return;
	}
	// Zeit anhalten, damit Bilder vergleichbar sind
	if (IConsoleVariable* DayLen = IConsoleManager::Get().FindConsoleVariable(TEXT("portalis.Tageslaenge")))
	{
		DayLen->Set(0.f);
	}

	Report(FString::Printf(TEXT("Tour gestartet auf Karte %s"), *InWorld.GetMapName()));
	TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UPortalisTourSubsystem::Tick));
}

void UPortalisTourSubsystem::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
	Super::Deinitialize();
}

void UPortalisTourSubsystem::Report(const FString& Line)
{
	UE_LOG(LogPortalis, Display, TEXT("[Tour] %s"), *Line);
	ReportLines.Add(Line);
	const FString Path = FPaths::ProjectSavedDir() / TEXT("Rundgang/tour.txt");
	FFileHelper::SaveStringArrayToFile(ReportLines, *Path, FFileHelper::EEncodingOptions::ForceUTF8);
}

void UPortalisTourSubsystem::BeginShot()
{
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC)
	{
		return;
	}
	const FShot& Shot = Shots[ShotIndex];
	bShotActionDone = false;
	bShotAction2Done = false;
	if (Shot.Name.StartsWith(TEXT("21_waffe_")))
	{
		// Haltung des Schwerts ausprobieren
		const TCHAR* Rots[] = {TEXT("90,0,0"), TEXT("-90,0,0"), TEXT("0,0,90"), TEXT("0,0,-90")};
		const int32 Index = FMath::Clamp(int32(Shot.Name[Shot.Name.Len() - 1] - TEXT('a')), 0, 3);
		if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("portalis.WaffeDrehung")))
		{
			V->Set(Rots[Index], ECVF_SetByCode);
		}
	}
	if (Shot.Hours >= 0.f)
	{
		if (UPortalisDayNightSubsystem* DN = World->GetSubsystem<UPortalisDayNightSubsystem>())
		{
			DN->SetTimeOfDay(Shot.Hours);
		}
	}
	UPortalisHUDSubsystem::SetMapOpen(Shot.Name.StartsWith(TEXT("G8_")) || Shot.Name.StartsWith(TEXT("26_")));
	if (Shot.Name.StartsWith(TEXT("27_")))
	{
		GEngine->Exec(World, TEXT("portalis.Ansprechen"));             // Elwine fragt nach dem Ziel
	}
	if (Shot.Name.StartsWith(TEXT("GG_")))
	{
		GEngine->Exec(World, TEXT("portalis.Teleport -505 225"));   // Obsidianhain
	}
	if (Shot.Name.StartsWith(TEXT("GH_")))
	{
		GEngine->Exec(World, TEXT("portalis.Teleport -180 -522"));  // Dampfquellen, Lager der Fremden
	}
	UPortalisInventorySubsystem::SetOpen(Shot.Name.StartsWith(TEXT("29_")));
	UPortalisWindowsSubsystem::SetCharacterOpen(Shot.Name.StartsWith(TEXT("30_")));
	UPortalisWindowsSubsystem::SetGuideOpen(Shot.Name.StartsWith(TEXT("31_")));
	GEngine->Exec(World, Shot.Name.StartsWith(TEXT("32_")) ? TEXT("portalis.TestGruppe") : TEXT("portalis.TestGruppe 0"));
	if (Shot.Name.StartsWith(TEXT("33_"))) { GEngine->Exec(World, TEXT("portalis.Fuehrer 1")); }
	if (Shot.Name.StartsWith(TEXT("38_")))
	{
		GEngine->Exec(World, TEXT("portalis.Sturz 14"));   // aus 14 m fallen: rote Zahl „Sturz -…“
	}
	if (Shot.Name.StartsWith(TEXT("36_hieb_")))
	{
		// Schwerthieb von der Seite in fünf Stellungen (a = 10 % … e = 90 %), Thomas 01.12.: „Schwertangriff sieht schlecht aus“
		const int32 Step = FMath::Clamp(int32(Shot.Name[Shot.Name.Len() - 1] - TEXT('a')), 0, 4);
		GEngine->Exec(World, *FString::Printf(TEXT("portalis.Hiebpose Hieb_Seite %.2f"), 0.1f + 0.2f * Step));
	}
	if (Shot.Name.StartsWith(TEXT("FQ")) && Shot.Name.Len() > 2 && FChar::IsDigit(Shot.Name[2]) && Shot.Name[2] != TEXT('0'))
	{
		GEngine->Exec(World, *FString::Printf(TEXT("portalis.QuestTest %c"), Shot.Name[2]));   // Questsystem-Test (P2-19)
	}
	if (Shot.Name.StartsWith(TEXT("35_")))
	{
		// Startausrüstung geben, einen Teil anlegen (Stufe 3): Schwert, Panzer, Stiefel, Ring; Kapuze (Stufe 4) und Handschuhe (5) bleiben in den Taschen
		// Test T-2 (PC 2): neuer Charakter ist Stufe 1 – auf Stufe 3 bringen (400 + 1200 EP), damit Schwert und Ring passen
		if (PortalisCharacters::LevelOf(PortalisCharacters::Active().Id) < 3) { GEngine->Exec(World, TEXT("portalis.EP 1600")); }
		const TCHAR* Items[] = { TEXT("graufichten-kurzschwert"), TEXT("rekrutenpanzer"), TEXT("beschlagene-hofstiefel"), TEXT("rehhorn-ring"), TEXT("leinenkapuze"), TEXT("kupferbeschlagene-handschuhe"), TEXT("fuhrmannsaxt") };
		for (const TCHAR* I : Items) { GEngine->Exec(World, *FString::Printf(TEXT("portalis.Gib %s"), I)); }
		for (int32 i = 0; i < 4; ++i) { GEngine->Exec(World, *FString::Printf(TEXT("portalis.Anlegen %s"), Items[i])); }
		GEngine->Exec(World, TEXT("portalis.Anlegen leinenkapuze"));   // muss abgelehnt werden (Stufe 4)
		UPortalisWindowsSubsystem::SetCharacterOpen(true);
		UPortalisInventorySubsystem::SetOpen(true);
	}
	GEngine->Exec(World, Shot.Name.StartsWith(TEXT("34_")) ? TEXT("portalis.Namensschilder 2") : TEXT("portalis.Namensschilder 0"));
	if (Shot.Name.StartsWith(TEXT("34_"))) { GEngine->Exec(World, TEXT("portalis.NaechsterGegner")); }   // Test T-1: ohne Ziel gibt es kein Schild
	if (Shot.Name.StartsWith(TEXT("29_")))
	{
		// Beute von je 8 Strauchdieben, Wildererinnen und Felslingen würfeln, dann Taschen zeigen
		GEngine->Exec(World, TEXT("portalis.Beute strauchdieb 8"));
		GEngine->Exec(World, TEXT("portalis.Beute wildererin 8"));
		GEngine->Exec(World, TEXT("portalis.Beute felsling 8"));
	}
	if (Shot.Name.StartsWith(TEXT("28_")))
	{
		GEngine->Exec(World, TEXT("portalis.TorTest Frostkamm"));      // Tor öffnen und wirklich hindurchgehen
	}
	// Charaktermenü: G0 Auswahl, GK Erstellen, bei allen anderen Bildern geschlossen (Test T-5, PC 2: GK blieb offen)
	if (UPortalisCharacterSelectSubsystem* Sel = World->GetSubsystem<UPortalisCharacterSelectSubsystem>())
	{
		Sel->Hide();
		if (Shot.Name.StartsWith(TEXT("G0_"))) { Sel->Show(false); }
		else if (Shot.Name.StartsWith(TEXT("GK_"))) { Sel->Show(true); }
	}
	if (Shot.Name.StartsWith(TEXT("GD_")))
	{
		// Glutruferin bei den Glutlingen: Glutwort sofort, dann Lichtschlag (Bild mitten im Zaubern)
		GEngine->Exec(World, TEXT("portalis.Teleport 585 -75"));
		APortalisMMOCamera::bSuspended = true;
	}
	if (Shot.Name.StartsWith(TEXT("GA_")))
	{
		GEngine->Exec(World, TEXT("portalis.Ansprechen"));   // Portalmagierin öffnet das Tor
	}
	if (Shot.Name.StartsWith(TEXT("17_")))
	{
		// Einstellungsmenü öffnen und mit Oberfläche fotografieren
		APortalisMMOCamera::bSuspended = false;
		GEngine->Exec(World, TEXT("portalis.Menue 1"));
		return;
	}
	if (Shot.Name.StartsWith(TEXT("18_")))
	{
		// WoW-Steuerung: Dauerlauf einschalten, Figur läuft mit der MMO-Kamera los
		GEngine->Exec(World, TEXT("portalis.Menue 0"));
		APortalisMMOCamera::bSuspended = false;
		if (IConsoleVariable* AutoRun = IConsoleManager::Get().FindConsoleVariable(TEXT("portalis.Dauerlauf")))
		{
			AutoRun->Set(true, ECVF_SetByCode);
		}
		return;
	}
	if (Shot.Name.StartsWith(TEXT("19_")))
	{
		// Kampf: nächsten Gegner anvisieren, Felsenhieb, mit Oberfläche fotografieren
		if (IConsoleVariable* AutoRun = IConsoleManager::Get().FindConsoleVariable(TEXT("portalis.Dauerlauf")))
		{
			AutoRun->Set(false, ECVF_SetByCode);
		}
		APortalisMMOCamera::bSuspended = false;
		GEngine->Exec(World, TEXT("portalis.NaechsterGegner"));
		GEngine->Exec(World, TEXT("portalis.Taste 1"));
		GEngine->Exec(World, TEXT("portalis.Wut 100"));
		return;
	}
	if (Shot.Name.StartsWith(TEXT("23_")))
	{
		// Zum ersten Monsterlager springen; Kamera wird in Positioning hinter den Spieler mit Blick aufs Lager gesetzt
		GEngine->Exec(World, TEXT("portalis.ZuMonstern 1"));
		APortalisMMOCamera::bSuspended = true;
		if (!Camera.IsValid())
		{
			Camera = World->SpawnActor<ACameraActor>(Anchor, FRotator::ZeroRotator);
		}
		PC->SetViewTarget(Camera.Get());
		return;
	}
	if (Shot.Name.StartsWith(TEXT("24_")))
	{
		APortalisMMOCamera::bSuspended = true;
		GEngine->Exec(World, TEXT("portalis.NaechsterGegner"));
		GEngine->Exec(World, TEXT("portalis.Taste 2"));
		return;
	}
	if (Shot.Name.StartsWith(TEXT("25_")))
	{
		APortalisMMOCamera::bSuspended = false;
		GEngine->Exec(World, TEXT("portalis.EP 400"));
		return;
	}
	if (Shot.Name.StartsWith(TEXT("20_")))
	{
		APortalisMMOCamera::bSuspended = false;
		GEngine->Exec(World, TEXT("portalis.Oberflaeche 1"));
		return;
	}
	if (Shot.Name.StartsWith(TEXT("12_")) || Shot.Name.StartsWith(TEXT("GG_")) || Shot.Name.StartsWith(TEXT("GH_")) || Shot.Name.StartsWith(TEXT("GI_"))
		|| Shot.Name.StartsWith(TEXT("26_")) || Shot.Name.StartsWith(TEXT("27_")) || Shot.Name.StartsWith(TEXT("28_")) || Shot.Name.StartsWith(TEXT("29_")) || Shot.Name.StartsWith(TEXT("30_")) || Shot.Name.StartsWith(TEXT("31_")) || Shot.Name.StartsWith(TEXT("32_")) || Shot.Name.StartsWith(TEXT("33_")) || Shot.Name.StartsWith(TEXT("34_")) || Shot.Name.StartsWith(TEXT("35_"))
		|| (Shot.Name.StartsWith(TEXT("FQ")) && !Shot.Name.StartsWith(TEXT("FQ0"))) || Shot.Name.StartsWith(TEXT("38_")))
	{
		// MMO-Kamera wie im Spiel
		APortalisMMOCamera::bSuspended = false;
		return;
	}
	APortalisMMOCamera::bSuspended = true;
	if (Shot.Name.StartsWith(TEXT("01_")))
	{
		// Kamera des Game Animation Sample
		if (APawn* Pawn = PC->GetPawn())
		{
			PC->SetViewTarget(Pawn);
		}
		return;
	}
	if (!Camera.IsValid())
	{
		Camera = World->SpawnActor<ACameraActor>(Anchor, FRotator::ZeroRotator);
	}
	const FVector Location = Anchor + Shot.Offset;
	const FRotator Rotation = Shot.bLookAtPlayer
		? UKismetMathLibrary::FindLookAtRotation(Location, Anchor + FVector(0, 0, 90))
		: Shot.Rotation;
	Camera->SetActorLocationAndRotation(Location, Rotation);
	PC->SetViewTarget(Camera.Get());
}

bool UPortalisTourSubsystem::Tick(float DeltaSeconds)
{
	TotalTime += DeltaSeconds;
	PhaseTime += DeltaSeconds;

	switch (Phase)
	{
	case EPhase::WaitForShaders:
	{
		// Fertig erst, wenn Shader UND Assets (Texturen, Meshes aus älteren Versionen) 60 s am Stück fertig sind.
		const int32 Shaders = GShaderCompilingManager ? GShaderCompilingManager->GetNumRemainingJobs() : 0;
		const int32 Assets = FAssetCompilingManager::Get().GetNumRemainingAssets();
		static double LastNote = -1000.0;
		static double IdleSince = -1.0;
		if (TotalTime - LastNote > 60.0)
		{
			LastNote = TotalTime;
			Report(FString::Printf(TEXT("Warte: noch %d Shader, %d Assets (nach %.0f s)"), Shaders, Assets, TotalTime));
		}
		if (Shaders > 0 || Assets > 0)
		{
			IdleSince = -1.0;
		}
		else if (IdleSince < 0.0)
		{
			IdleSince = TotalTime;
		}
		if ((IdleSince >= 0.0 && TotalTime - IdleSince > 60.0) || TotalTime > MaxShaderWaitSeconds)
		{
			Report(FString::Printf(TEXT("Shader und Assets fertig nach %.0f s"), TotalTime));
			Phase = EPhase::Settle;
			PhaseTime = 0.0;
		}
		break;
	}
	case EPhase::Settle:
		if (PhaseTime > SettleSeconds * 0.5)
		{
			FrameTimeSum += DeltaSeconds;
			GameMsSum += FPlatformTime::ToMilliseconds(GGameThreadTime);
			RenderMsSum += FPlatformTime::ToMilliseconds(GRenderThreadTime);
			GpuMsSum += FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
			++FrameCount;
		}
		if (PhaseTime > SettleSeconds)
		{
			if (FrameCount > 0)
			{
				const double AvgMs = 1000.0 * FrameTimeSum / FrameCount;
				Report(FString::Printf(TEXT("Bildrate an der Spielerkamera: %.1f FPS (%.1f ms je Bild)"), 1000.0 / AvgMs, AvgMs));
				Report(FString::Printf(TEXT("  davon Spiellogik %.1f ms, Zeichen-Vorbereitung %.1f ms, Grafikkarte %.1f ms"),
					GameMsSum / FrameCount, RenderMsSum / FrameCount, GpuMsSum / FrameCount));
			}
			UWorld* World = GetWorld();
			APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
			if (APawn* Pawn = PC ? PC->GetPawn() : nullptr)
			{
				Anchor = Pawn->GetActorLocation();
				Report(FString::Printf(TEXT("Spieler bei %s, Figur %s"), *Anchor.ToCompactString(), *Pawn->GetClass()->GetName()));
				// Wegetest (-PortalisWegeTest=<Datei>): je Zeile „Name;x0;y0;x1;y1;z“ in Metern. Eine Figur in Spielergröße wird
				// die Strecke entlang geschoben; Ergebnis FREI oder SPERRT im Protokoll (prüft z. B. Lücken in Steg-Sperren).
				FString TestFile;
				if (FParse::Value(FCommandLine::Get(), TEXT("PortalisWegeTest="), TestFile))
				{
					TArray<FString> Rows;
					FFileHelper::LoadFileToStringArray(Rows, *TestFile);
					FCollisionQueryParams Q(SCENE_QUERY_STAT(PortalisWegeTest), false, Pawn);
					for (const FString& Row : Rows)
					{
						TArray<FString> F;
						Row.ParseIntoArray(F, TEXT(";"));
						if (F.Num() < 6)
						{
							continue;
						}
						const float Z = FCString::Atof(*F[5]) * 100.f;
						const FVector A(FCString::Atof(*F[1]) * 100.f, FCString::Atof(*F[2]) * 100.f, Z);
						const FVector B(FCString::Atof(*F[3]) * 100.f, FCString::Atof(*F[4]) * 100.f, Z);
						FHitResult Hit;
						const bool bBlocked = World->SweepSingleByChannel(Hit, A, B, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(34.f, 80.f), Q);
						Report(bBlocked
							? FString::Printf(TEXT("[Wegetest] SPERRT %s bei (%.1f, %.1f) durch %s"), *F[0], Hit.Location.X / 100.f, Hit.Location.Y / 100.f, Hit.GetActor() ? *Hit.GetActor()->GetName() : TEXT("?"))
							: FString::Printf(TEXT("[Wegetest] FREI %s"), *F[0]));
					}
				}
			}
			else
			{
				Report(TEXT("WARNUNG: keine Spielfigur gefunden"));
			}
			Phase = EPhase::Positioning;
			PhaseTime = 0.0;
			BeginShot();
		}
		break;
	case EPhase::Positioning:
		if ((Shots[ShotIndex].Name.StartsWith(TEXT("23_")) || Shots[ShotIndex].Name.StartsWith(TEXT("24_"))) && PhaseTime > 1.0 && Camera.IsValid())
		{
			// Kamera hinter dem Spieler, Blick zum Lager
			UWorld* W = GetWorld();
			APlayerController* P = W ? W->GetFirstPlayerController() : nullptr;
			UPortalisCombatSubsystem* C = W ? W->GetSubsystem<UPortalisCombatSubsystem>() : nullptr;
			if (P && P->GetPawn() && C)
			{
				const FVector Me = P->GetPawn()->GetActorLocation();
				const FVector Camp = C->GetCampLocation(0) + FVector(0, 0, 120);
				const FVector Dir = (Camp - Me).GetSafeNormal2D();
				const FVector Eye = Me - Dir * 450.f + FVector(0, 0, 260);
				Camera->SetActorLocationAndRotation(Eye, (Camp - Eye).Rotation());
			}
		}
		if (Shots[ShotIndex].Name.StartsWith(TEXT("GD_")) && PhaseTime > PositionSeconds - 1.6 && !bShotActionDone)
		{
			bShotActionDone = true;
			GEngine->Exec(GetWorld(), TEXT("portalis.NaechsterGegner"));
			GEngine->Exec(GetWorld(), TEXT("portalis.Taste 2"));
		}
		if (Shots[ShotIndex].Name.StartsWith(TEXT("GD_")) && PhaseTime > PositionSeconds - 0.6 && bShotActionDone && !bShotAction2Done)
		{
			bShotAction2Done = true;
			GEngine->Exec(GetWorld(), TEXT("portalis.Taste 1"));
		}
		if (Shots[ShotIndex].Name.StartsWith(TEXT("GE_")) && PhaseTime > PositionSeconds - 0.3 && !bShotActionDone)
		{
			bShotActionDone = true;
			GEngine->Exec(GetWorld(), TEXT("portalis.NaechsterGegner"));
			GEngine->Exec(GetWorld(), TEXT("portalis.Funken 3"));
			GEngine->Exec(GetWorld(), TEXT("portalis.Taste 4"));
		}
		if (Shots[ShotIndex].Name.StartsWith(TEXT("GI_")) && PhaseTime > PositionSeconds - 3.0 && !bShotActionDone)
		{
			// in den Lavasee stellen: Lava verbrennt (Leben sinkt, Warnung oben)
			bShotActionDone = true;
			GEngine->Exec(GetWorld(), TEXT("portalis.Teleport 470 420"));
		}
		if (Shots[ShotIndex].Name.StartsWith(TEXT("22_")) && PhaseTime > PositionSeconds - 0.45 && !bShotActionDone)
		{
			// Felsenhieb mitten in der Bewegung fotografieren
			bShotActionDone = true;
			GEngine->Exec(GetWorld(), TEXT("portalis.NaechsterGegner"));
			GEngine->Exec(GetWorld(), TEXT("portalis.Taste 1"));
		}
		if (Shots[ShotIndex].Name.StartsWith(TEXT("19_")) && PhaseTime > PositionSeconds - 0.5 && !bShotActionDone)
		{
			// Erdstoß kurz vor dem Bild auslösen, damit Effekt und Brocken zu sehen sind
			bShotActionDone = true;
			GEngine->Exec(GetWorld(), TEXT("portalis.Taste 3"));
		}
		if (PhaseTime > PositionSeconds)
		{
			const FString File = FPaths::ProjectSavedDir() / TEXT("Rundgang/Screenshots") / (Shots[ShotIndex].Name + TEXT(".png"));
			FScreenshotRequest::RequestScreenshot(File, Shots[ShotIndex].Name.StartsWith(TEXT("17_")) || Shots[ShotIndex].Name.StartsWith(TEXT("G8_")) || Shots[ShotIndex].Name.StartsWith(TEXT("GA_")) || Shots[ShotIndex].Name.StartsWith(TEXT("G0_")) || Shots[ShotIndex].Name.StartsWith(TEXT("GK_")) || Shots[ShotIndex].Name.StartsWith(TEXT("GD_")) || Shots[ShotIndex].Name.StartsWith(TEXT("GE_")) || Shots[ShotIndex].Name.StartsWith(TEXT("19_")) || Shots[ShotIndex].Name.StartsWith(TEXT("20_"))
				|| Shots[ShotIndex].Name.StartsWith(TEXT("23_")) || Shots[ShotIndex].Name.StartsWith(TEXT("24_")) || Shots[ShotIndex].Name.StartsWith(TEXT("25_")) || Shots[ShotIndex].Name.StartsWith(TEXT("26_")) || Shots[ShotIndex].Name.StartsWith(TEXT("27_")) || Shots[ShotIndex].Name.StartsWith(TEXT("29_")) || Shots[ShotIndex].Name.StartsWith(TEXT("30_")) || Shots[ShotIndex].Name.StartsWith(TEXT("31_")) || Shots[ShotIndex].Name.StartsWith(TEXT("32_")) || Shots[ShotIndex].Name.StartsWith(TEXT("33_")) || Shots[ShotIndex].Name.StartsWith(TEXT("34_")) || Shots[ShotIndex].Name.StartsWith(TEXT("35_")) || Shots[ShotIndex].Name.StartsWith(TEXT("GI_"))
				|| Shots[ShotIndex].Name.StartsWith(TEXT("FQ")) || Shots[ShotIndex].Name.StartsWith(TEXT("38_")), false);   // Questsystem (P2-19): mit Oberfläche
			Report(FString::Printf(TEXT("Screenshot %s"), *File));
			if (Shots[ShotIndex].Name.StartsWith(TEXT("18_")))
			{
				APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
				if (APawn* Pawn = PC ? PC->GetPawn() : nullptr)
				{
					Report(FString::Printf(TEXT("Dauerlauf: Figur %.1f m vom Start entfernt"), FVector::Dist2D(Pawn->GetActorLocation(), Anchor) / 100.0));
				}
			}
			Phase = EPhase::Capture;
			PhaseTime = 0.0;
		}
		break;
	case EPhase::Capture:
		if (PhaseTime > CaptureSeconds)
		{
			if (++ShotIndex < Shots.Num())
			{
				Phase = EPhase::Positioning;
				PhaseTime = 0.0;
				BeginShot();
			}
			else
			{
				Report(FString::Printf(TEXT("Tour fertig nach %.0f s"), TotalTime));
				Phase = EPhase::Done;
				FPlatformMisc::RequestExit(false, TEXT("PortalisTour"));
				return false;
			}
		}
		break;
	case EPhase::Done:
		return false;
	}
	return true;
}
