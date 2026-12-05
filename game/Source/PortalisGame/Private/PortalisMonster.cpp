#include "PortalisMonster.h"
#include "PortalisCombat.h"
#include "PortalisDungeons.h"
#include "PortalisLog.h"
#include "PortalisUnit.h"

#include "EngineUtils.h"

#include "Animation/AnimSequenceBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/PointLightComponent.h"
#include "Misc/Paths.h"
#include "HAL/IConsoleManager.h"
#include "UObject/ConstructorHelpers.h"
#include "PortalisNpcLook.h"
#include "PortalisWater.h"

#define LOCTEXT_NAMESPACE "PortalisMonster"

namespace
{
	const TCHAR* AnimRoot = TEXT("/Game/Characters/UEFN_Mannequin/Animations/");

	TAutoConsoleVariable<bool> CVarRoam(TEXT("portalis.MonsterStreifen"), true, TEXT("Monster streifen umher (0 = bleiben am Lager stehen, z. B. für Filmaufnahmen)"));

	UAnimSequenceBase* Anim(const TCHAR* Relative)
	{
		const FString R(Relative);
		return LoadObject<UAnimSequenceBase>(nullptr, *(FString(AnimRoot) + R + TEXT(".") + FPaths::GetBaseFilename(R)));
	}

	// Tiermodelle (P2-21/P2-26): Modell, Vorsilbe der Bewegungen (+ Name), Namen der Bewegungen, Maßstab des Modells.
	//  - „Animal Variety Pack“ (Fab, realistisch, nicht im Repo): Wolf, Fox, Crow, Stag, Doe, Pig
	//  - Quaternius „Ultimate Animated Animals“ (CC0, Low-Poly, im Repo unter Content/Quaternius): Q…
	struct FAnimalSet
	{
		const TCHAR* Key; const TCHAR* Mesh; const TCHAR* AnimPrefix;
		const TCHAR* Idle; const TCHAR* Walk; const TCHAR* Run; const TCHAR* Attack; const TCHAR* Hit; const TCHAR* Death;
		float MeshScale;
		// Optional: zweiter Angriff (wird mit Attack abgewechselt) und Kampfhaltung zwischen den Angriffen
		const TCHAR* Attack2 = nullptr;
		const TCHAR* CombatIdle = nullptr;
	};
#define PORTALIS_AVP(Folder, Name) TEXT("/Game/AnimalVarietyPack/" Folder "/Meshes/SK_" Name), TEXT("/Game/AnimalVarietyPack/" Folder "/Animations/ANIM_" Name "_")
#define PORTALIS_QUAT(Name) TEXT("/Game/Quaternius/ultimateanimatedanimals/" Name "/" Name), TEXT("/Game/Quaternius/ultimateanimatedanimals/" Name "/" Name "AnimalArmature_")
	const FAnimalSet AnimalSets[] = {
		{ TEXT("Wolf"), PORTALIS_AVP("Wolf", "Wolf"), TEXT("IdleBreathe"), TEXT("Walk"), TEXT("Run"), TEXT("Bite"), TEXT("GetHitFront"), TEXT("Death"), 1.f, TEXT("JumpBite"), TEXT("IdleAggressive") },
		{ TEXT("Fox"), PORTALIS_AVP("Fox", "Fox"), TEXT("IdleBreathe"), TEXT("Walk"), TEXT("Run"), TEXT("Bite"), TEXT("GetHitFront"), TEXT("Death"), 1.f, TEXT("JumpBite"), TEXT("IdleAggressive") },
		{ TEXT("Crow"), PORTALIS_AVP("Crow", "Crow"), TEXT("IdleLookAround"), TEXT("Walk"), TEXT("Hop"), TEXT("FlyingAttack"), nullptr, TEXT("DeathHitTheGround"), 1.f },
		{ TEXT("Stag"), PORTALIS_AVP("DeerStagAndDoe", "DeerStag"), TEXT("IdleBreathe"), TEXT("Walk"), TEXT("Run"), TEXT("AntlersAttack"), TEXT("GetHit"), TEXT("Death"), 1.f, TEXT("AntlersComboAttack") },
		{ TEXT("Doe"), PORTALIS_AVP("DeerStagAndDoe", "DeerDoe"), TEXT("IdleBreathe"), TEXT("Walk"), TEXT("Run"), nullptr, TEXT("GetHit"), TEXT("Death"), 1.f },
		{ TEXT("Pig"), PORTALIS_AVP("Pig", "Pig"), TEXT("IdleBreathe"), TEXT("Walk"), TEXT("Run"), TEXT("attack"), TEXT("GetHit"), TEXT("Death"), 1.f, TEXT("ComboAttackForward") },
		{ TEXT("QWolf"), PORTALIS_QUAT("Wolf"), TEXT("Idle"), TEXT("Walk"), TEXT("Gallop"), TEXT("Attack"), TEXT("Idle_HitReact_Left"), TEXT("Death"), 0.32f },
		{ TEXT("QFox"), PORTALIS_QUAT("Fox"), TEXT("Idle"), TEXT("Walk"), TEXT("Gallop"), TEXT("Attack"), TEXT("Idle_HitReact_Left"), TEXT("Death"), 0.2f },
		{ TEXT("QHusky"), PORTALIS_QUAT("Husky"), TEXT("Idle"), TEXT("Walk"), TEXT("Gallop"), TEXT("Attack"), TEXT("Idle_HitReact_Left"), TEXT("Death"), 0.27f },
		{ TEXT("QDeer"), PORTALIS_QUAT("Deer"), TEXT("Idle"), TEXT("Walk"), TEXT("Gallop"), TEXT("Attack_Headbutt"), TEXT("Idle_HitReact_Left"), TEXT("Death"), 0.3f },
		{ TEXT("QStag"), PORTALIS_QUAT("Stag"), TEXT("Idle"), TEXT("Walk"), TEXT("Gallop"), TEXT("Attack_Headbutt"), TEXT("Idle_HitReact_Left"), TEXT("Death"), 0.35f },
		{ TEXT("QBull"), PORTALIS_QUAT("Bull"), TEXT("Idle"), TEXT("Walk"), TEXT("Gallop"), TEXT("Attack_Headbutt"), TEXT("Idle_HitReact_Left"), TEXT("Death"), 0.35f },
	};
#undef PORTALIS_AVP
#undef PORTALIS_QUAT
	// Fab „Quadruped Fantasy Creatures“ (nicht im Repo): Greif, Bergdrache, Barghest
	const FAnimalSet FantasySets[] = {
		{ TEXT("Griffon"), TEXT("/Game/QuadrapedCreatures/Griffon/Meshes/SK_Griffon"), TEXT("/Game/QuadrapedCreatures/Griffon/Animations/ANIM_Griffon_"),
			TEXT("Idle"), TEXT("Walk"), TEXT("Gallop"), TEXT("BiteAttack"), TEXT("GetHit1"), TEXT("Death"), 1.f, TEXT("LeftClawsAttack") },
		{ TEXT("Dragon"), TEXT("/Game/QuadrapedCreatures/MountainDragon/Meshes/SK_MOUNTAIN_DRAGON"), TEXT("/Game/QuadrapedCreatures/MountainDragon/Animations/ANIM_MOUNTAIN_DRAGON_"),
			TEXT("idleBreathe"), TEXT("walk"), TEXT("run"), TEXT("bite"), TEXT("getHitFront"), TEXT("death"), 1.f, TEXT("ClawsAttack2HitComboForward") },
		{ TEXT("Barghest"), TEXT("/Game/QuadrapedCreatures/Barghest/Meshes/SK_BARGHEST"), TEXT("/Game/QuadrapedCreatures/Barghest/Animations/BARGHEST_"),
			TEXT("idleBreathe"), TEXT("walk"), TEXT("run"), TEXT("biteAggressive"), TEXT("getHitNormal"), TEXT("deathNormal"), 1.f, TEXT("jumpBiteAggressive"), TEXT("idleAggressive") },
	};

	template <class T>
	T* LoadByPath(const FString& Path)
	{
		return LoadObject<T>(nullptr, *(Path + TEXT(".") + FPaths::GetBaseFilename(Path)));
	}

	UAnimSequenceBase* AnimalAnim(const FAnimalSet& S, const TCHAR* Name)
	{
		return Name ? LoadByPath<UAnimSequenceBase>(FString(S.AnimPrefix) + Name) : nullptr;
	}

	// Werte nach den Regeln aus docs/technik/FALKENRAST-MONSTER.md (PC 2, P2-5):
	//   Leben 60 + 30 × Stufe, Schaden (3 + 2 × Stufe) – (5 + 3 × Stufe), EP 40 + 10 × Stufe; Abweichungen als Faktor je Art.
	FPortalisMonsterType ByRule(const TCHAR* Id, const FText& Name, int32 Level, float HealthFactor, float DamageFactor)
	{
		FPortalisMonsterType M;
		M.Id = Id;
		M.Name = Name;
		M.Level = Level;
		M.Health = FMath::RoundToFloat((60.f + 30.f * Level) * HealthFactor);
		M.DamageMin = FMath::RoundToFloat((3.f + 2.f * Level) * DamageFactor);
		M.DamageMax = FMath::RoundToFloat((5.f + 3.f * Level) * DamageFactor);
		M.Xp = 40 + 10 * Level;
		return M;
	}

	// Schwert der Spielerfigur (PortalisCombat EquipWeapon) – Haltung in der Hand dort erprobt
	const TCHAR* MonsterSwordPath = TEXT("/Game/FreeMeleeWeaps/Static_Meshes/SM_Sword.SM_Sword");

	TArray<FPortalisMonsterType> MakeTypes()
	{
		TArray<FPortalisMonsterType> T;
		{
			FPortalisMonsterType M = ByRule(TEXT("strauchdieb"), LOCTEXT("Strauchdieb", "Strauchdieb"), 1, 1.f, 1.f);
			M.AttackInterval = 2.2f; M.AggroRadius = 900.f; M.Roam = 11000.f;
			M.LookClass = TEXT("/Game/MetaHumans/Kellan/BP_Kellan.BP_Kellan_C");
			T.Add(M);
		}
		{
			FPortalisMonsterType M = ByRule(TEXT("wildererin"), LOCTEXT("Wildererin", "Wildererin"), 2, 1.f, 1.f);
			M.AttackInterval = 2.0f; M.AggroRadius = 1100.f; M.Roam = 13000.f;
			M.LookClass = TEXT("/Game/Blueprints/RetargetedCharacters/BP_Echo.BP_Echo_C");   // bekleidet (Quinn ist die silberne Grundpuppe)
			T.Add(M);
		}
		{
			// Platzhalter für den Graufichtenwolf (Rudel), bis es ein Wolfsmodell gibt
			FPortalisMonsterType M = ByRule(TEXT("soeldner"), LOCTEXT("Graufichtenwolf", "Graufichtenwolf"), 3, 1.f, 1.f);
			M.AttackInterval = 2.2f; M.AggroRadius = 1200.f; M.Roam = 12500.f;
			M.LookClass = TEXT("/Game/Blueprints/RetargetedCharacters/BP_Twinblast.BP_Twinblast_C");   // Ersatz, falls das Tierpaket fehlt
			M.Animal = TEXT("Wolf"); M.WalkSpeed = 170.f; M.RunSpeed = 520.f;   // grauer Wolf (P2-26, Freigabe PC 1); Kennung bleibt vorerst soeldner
			T.Add(M);
		}
		{
			// Erdwesen: zäh (Leben × 1,4), friedlich, langsam
			FPortalisMonsterType M = ByRule(TEXT("felsling"), LOCTEXT("Felsling", "Felsling"), 2, 1.4f, 1.f);
			M.Build = TEXT("Golem");   // E67: aus Teilen statt Spielerpuppe
			M.AttackInterval = 2.6f; M.AggroRadius = 0.f; M.Roam = 10000.f;
			M.Scale = 1.25f; M.WalkSpeed = 110.f; M.RunSpeed = 330.f;
			T.Add(M);
		}
		// --- Glutkessel (Feuer, Ezhari-Prolog), Daten: content-data/creatures ---
		{
			// junger-glutling (St. 2–4, aggressiv): kleine Feuerwesen der Schlackenfelder, verwirrt und gereizt
			FPortalisMonsterType M = ByRule(TEXT("junger-glutling"), LOCTEXT("JungerGlutling", "Junger Glutling"), 3, 0.85f, 1.f);
			M.Build = TEXT("Elementar");   // E67: aus Teilen statt Spielerpuppe
			M.AttackInterval = 1.8f; M.AggroRadius = 1000.f; M.Roam = 6000.f;
			M.Scale = 0.72f; M.WalkSpeed = 170.f; M.RunSpeed = 480.f;
			M.MaterialPath = TEXT("/Game/Portalis/Materialien/M_Portalis_Ezhari_Haut.M_Portalis_Ezhari_Haut");
			M.Glow = 16.f; M.CrackColor = FLinearColor(1.f, 0.55f, 0.08f); M.SkinColor = FLinearColor(0.12f, 0.03f, 0.01f);
			M.LightIntensity = 1800.f;
			T.Add(M);
		}
		{
			// schlackenkriecher (St. 4–6, revierhaft): schwerfällige Wesen aus Schlacke im Obsidianbruch
			FPortalisMonsterType M = ByRule(TEXT("schlackenkriecher"), LOCTEXT("Schlackenkriecher", "Schlackenkriecher"), 5, 1.3f, 1.f);
			M.Build = TEXT("Golem");   // E67: aus Teilen statt Spielerpuppe
			M.AttackInterval = 2.8f; M.AggroRadius = 550.f; M.Roam = 5000.f;
			M.Scale = 1.35f; M.WalkSpeed = 90.f; M.RunSpeed = 300.f;
			M.MaterialPath = TEXT("/Game/Portalis/Materialien/M_Portalis_Ezhari_Haut.M_Portalis_Ezhari_Haut");
			M.Glow = 3.f; M.CrackColor = FLinearColor(0.9f, 0.12f, 0.02f); M.SkinColor = FLinearColor(0.05f, 0.045f, 0.045f);
			T.Add(M);
		}
		// --- Frostkamm (Frost, Rhimen-Prolog; P2-14, PC 2), Daten: content-data/creatures – Stufen steigen vom Tal zum Gletscher ---
		const TCHAR* FrostSkin = TEXT("/Game/Portalis/Materialien/M_Portalis_Ezhari_Haut.M_Portalis_Ezhari_Haut");
		{
			// schneehuhn (St. 1–2, neutral): weiße Hühner der Moränenhügel – Platzhalter in Puppenform, klein
			FPortalisMonsterType M = ByRule(TEXT("schneehuhn"), LOCTEXT("Schneehuhn", "Schneehuhn"), 1, 0.6f, 0.6f);
			M.AttackInterval = 2.0f; M.AggroRadius = 0.f; M.Roam = 6000.f;
			M.Scale = 0.45f; M.WalkSpeed = 160.f; M.RunSpeed = 520.f;
			M.MaterialPath = FrostSkin; M.Glow = 0.3f; M.CrackColor = FLinearColor(0.9f, 0.8f, 0.6f); M.SkinColor = FLinearColor(0.72f, 0.73f, 0.76f);
			M.Animal = TEXT("Crow"); M.Scale = 1.5f; M.WalkSpeed = 90.f; M.RunSpeed = 300.f;   // Vogel-Platzhalter (Krähe), bis es ein Huhn gibt
			T.Add(M);
		}
		{
			// schneewolf (St. 2–4, revierhaft): weiße Wölfe des Frostwalds, deren Fell blau schimmert (Puppe als Platzhalter bis zum Wolfsmodell)
			FPortalisMonsterType M = ByRule(TEXT("schneewolf"), LOCTEXT("Schneewolf", "Schneewolf"), 3, 1.f, 1.f);
			M.AttackInterval = 1.9f; M.AggroRadius = 750.f; M.Roam = 9000.f;
			M.Scale = 0.9f; M.WalkSpeed = 170.f; M.RunSpeed = 520.f;
			M.MaterialPath = FrostSkin; M.Glow = 5.f; M.CrackColor = FLinearColor(0.3f, 0.62f, 1.f); M.SkinColor = FLinearColor(0.6f, 0.64f, 0.7f);
			M.Animal = TEXT("Wolf"); M.Scale = 1.05f;   // grauer Bergwolf (P2-23 Windkamm; Kennung bleibt, bis die Daten auf bergwolf umgestellt sind)
			T.Add(M);
		}
		{
			// erschrockener-reifling (St. 3–5, aggressiv): kleine Eiswesen vom Eisfall, verstört
			FPortalisMonsterType M = ByRule(TEXT("erschrockener-reifling"), LOCTEXT("ErschrockenerReifling", "Erschrockener Reifling"), 4, 0.85f, 1.f);
			M.Build = TEXT("Elementar");   // E67: aus Teilen statt Spielerpuppe
			M.AttackInterval = 1.8f; M.AggroRadius = 1000.f; M.Roam = 5000.f;
			M.Scale = 0.7f; M.WalkSpeed = 170.f; M.RunSpeed = 480.f;
			// Windkamm (P2-23): helle Windwesen am Wasserfall (später erschrockener-windling), weiß-türkis statt eisblau
			M.MaterialPath = FrostSkin; M.Glow = 9.f; M.CrackColor = FLinearColor(0.55f, 1.f, 0.9f); M.SkinColor = FLinearColor(0.78f, 0.82f, 0.82f);
			M.LightIntensity = 1000.f;
			T.Add(M);
		}
		{
			// seeschatten (St. 5–7, aggressiv): dunkle Gestalten aus den Eislöchern des Sees
			FPortalisMonsterType M = ByRule(TEXT("seeschatten"), LOCTEXT("Seeschatten", "Seeschatten"), 6, 1.f, 1.05f);
			M.Build = TEXT("Elementar");   // E67: aus Teilen statt Spielerpuppe
			M.AttackInterval = 2.1f; M.AggroRadius = 1100.f; M.Roam = 7000.f;
			M.Scale = 1.1f;
			// Windkamm (P2-23): Nebelgestalten aus dem Bergsee (später nebelschatten) – grau wie Nebel, schwach türkis
			M.MaterialPath = FrostSkin; M.Glow = 4.f; M.CrackColor = FLinearColor(0.5f, 0.85f, 0.8f); M.SkinColor = FLinearColor(0.3f, 0.32f, 0.34f);
			T.Add(M);
		}
		{
			// spaltenwurm (St. 6–8, revierhaft): blasse Wesen, die sich durch das Gletschereis schmelzen
			// Windkamm (P2-23): Klippenschwinge – Greif aus „Quadruped Fantasy Creatures“ (Kennung bleibt bis zur Datenumstellung)
			FPortalisMonsterType M = ByRule(TEXT("spaltenwurm"), LOCTEXT("Klippenschwinge", "Klippenschwinge"), 7, 1.1f, 1.f);
			M.AttackInterval = 2.4f; M.AggroRadius = 600.f; M.Roam = 4000.f;
			M.Scale = 0.95f; M.WalkSpeed = 110.f; M.RunSpeed = 360.f;
			// Windkamm (P2-23): bis zur Klippenschwinge (Raubvogel, Greif aus „Quadruped Fantasy Creatures“) felsfarbene Gestalten am alten Gletscherhang
			M.MaterialPath = FrostSkin; M.Glow = 2.f; M.CrackColor = FLinearColor(0.9f, 0.75f, 0.45f); M.SkinColor = FLinearColor(0.36f, 0.32f, 0.27f);
			M.Animal = TEXT("Griffon"); M.WalkSpeed = 150.f; M.RunSpeed = 520.f;
			T.Add(M);
		}
		{
			// erwachter-raureifwaechter (St. 8–9, revierhaft): große Eiswesen mit steinernen Bannringen vor der Eingeschlossenen Pforte
			FPortalisMonsterType M = ByRule(TEXT("erwachter-raureifwaechter"), LOCTEXT("ErwachterRaureifwaechter", "Erwachter Raureifwächter"), 9, 1.6f, 1.1f);
			M.Build = TEXT("Golem");   // E67: aus Teilen statt Spielerpuppe
			M.AttackInterval = 3.0f; M.AggroRadius = 700.f; M.Roam = 3000.f;
			M.Scale = 1.6f; M.WalkSpeed = 90.f; M.RunSpeed = 300.f;
			// Windkamm (P2-23): Sturmwächter (später erwachter-sturmwaechter) – helle Steinhaut mit leuchtenden türkis-weißen Linien
			M.MaterialPath = FrostSkin; M.Glow = 12.f; M.CrackColor = FLinearColor(0.6f, 1.f, 0.95f); M.SkinColor = FLinearColor(0.62f, 0.64f, 0.66f);
			M.LightIntensity = 2200.f;
			T.Add(M);
		}
		// --- Die Kalte Kammer (erste Instanz, St. 8–10; P2-18, PC 2), Daten: content-data/dungeons/kalte-kammer.json ---
		{
			// kammerfrost (St. 8–10, aggressiv): wirbelnder Frost aus der Kammer, bleibt in seinem Raum
			FPortalisMonsterType M = ByRule(TEXT("kammerfrost"), LOCTEXT("Kammerfrost", "Kammerfrost"), 9, 0.9f, 1.f);
			M.Build = TEXT("Elementar");   // E67: aus Teilen statt Spielerpuppe
			M.AttackInterval = 1.9f; M.AggroRadius = 1300.f; M.Roam = 900.f;
			M.Scale = 0.95f; M.WalkSpeed = 160.f; M.RunSpeed = 470.f;
			M.MaterialPath = FrostSkin; M.Glow = 16.f; M.CrackColor = FLinearColor(0.6f, 0.9f, 1.f); M.SkinColor = FLinearColor(0.55f, 0.7f, 0.85f);
			M.LightIntensity = 1500.f;
			T.Add(M);
		}
		{
			// Boss 1 – Der Spaltenvater: der älteste und größte Spaltenwurm (für den Einzelspieler-Prototyp Leben ×4 statt Gruppenwerte)
			FPortalisMonsterType M = ByRule(TEXT("der-spaltenvater"), LOCTEXT("Spaltenvater", "Der Spaltenvater"), 10, 4.f, 1.15f);
			M.AttackInterval = 2.6f; M.AggroRadius = 1600.f; M.Roam = 500.f;
			M.Scale = 2.3f; M.WalkSpeed = 90.f; M.RunSpeed = 320.f;
			M.MaterialPath = FrostSkin; M.Glow = 3.f; M.CrackColor = FLinearColor(1.f, 0.5f, 0.4f); M.SkinColor = FLinearColor(0.72f, 0.68f, 0.64f);
			M.Xp = 600;
			M.Animal = TEXT("Dragon"); M.Scale = 1.f;   // Bergdrache aus „Quadruped Fantasy Creatures“ als erster Boss
			T.Add(M);
		}
		{
			// Endgegner – Der Eingefrorene: ein riesiger Gebundener, 800 Jahre in der Wand der Kammer eingefroren
			FPortalisMonsterType M = ByRule(TEXT("der-eingefrorene"), LOCTEXT("Eingefrorene", "Der Eingefrorene"), 10, 6.f, 1.25f);
			M.Build = TEXT("Golem");   // E67: aus Teilen statt Spielerpuppe
			M.AttackInterval = 3.0f; M.AggroRadius = 1800.f; M.Roam = 600.f;
			M.Scale = 3.0f; M.WalkSpeed = 80.f; M.RunSpeed = 280.f;
			M.MaterialPath = FrostSkin; M.Glow = 20.f; M.CrackColor = FLinearColor(0.45f, 0.8f, 1.f); M.SkinColor = FLinearColor(0.3f, 0.45f, 0.62f);
			M.LightIntensity = 5000.f; M.Xp = 1000;
			T.Add(M);
		}
		// --- Grünschleier (Natur, Velthari-Prolog; P2-15, PC 2), Daten: content-data/creatures ---
		{
			// rindenkaefer (St. 1–2, neutral): große, gemächliche Käfer, auf deren Rücken Blätter wachsen
			FPortalisMonsterType M = ByRule(TEXT("rindenkaefer"), LOCTEXT("Rindenkaefer", "Rindenkäfer"), 1, 0.9f, 0.8f);
			M.Build = TEXT("Kaefer");   // E67: aus Teilen statt Spielerpuppe
			M.AttackInterval = 2.4f; M.AggroRadius = 0.f; M.Roam = 7000.f;
			M.Scale = 1.0f; M.WalkSpeed = 90.f; M.RunSpeed = 300.f;
			M.MaterialPath = FrostSkin; M.Glow = 1.f; M.CrackColor = FLinearColor(0.35f, 0.8f, 0.2f); M.SkinColor = FLinearColor(0.11f, 0.075f, 0.035f);
			T.Add(M);
		}
		{
			// dornfuchs (St. 2–4, revierhaft): Füchse mit dornigem Fell an der Blütenlichtung
			FPortalisMonsterType M = ByRule(TEXT("dornfuchs"), LOCTEXT("Dornfuchs", "Dornfuchs"), 3, 0.95f, 1.f);
			M.AttackInterval = 1.8f; M.AggroRadius = 700.f; M.Roam = 7000.f;
			M.Scale = 0.62f; M.WalkSpeed = 180.f; M.RunSpeed = 540.f;
			M.MaterialPath = FrostSkin; M.Glow = 1.5f; M.CrackColor = FLinearColor(0.95f, 0.5f, 0.15f); M.SkinColor = FLinearColor(0.24f, 0.09f, 0.04f);
			M.Animal = TEXT("Fox"); M.Scale = 1.25f;
			T.Add(M);
		}
		{
			// welkling (St. 3–5, aggressiv): kleine Pflanzenwesen aus welkem Laub
			FPortalisMonsterType M = ByRule(TEXT("welkling"), LOCTEXT("Welkling", "Welkling"), 4, 0.85f, 1.f);
			M.Build = TEXT("Pflanze");   // E67: aus Teilen statt Spielerpuppe
			M.AttackInterval = 1.9f; M.AggroRadius = 950.f; M.Roam = 5000.f;
			M.Scale = 0.75f; M.WalkSpeed = 150.f; M.RunSpeed = 450.f;
			M.MaterialPath = FrostSkin; M.Glow = 2.f; M.CrackColor = FLinearColor(0.7f, 0.5f, 0.1f); M.SkinColor = FLinearColor(0.28f, 0.2f, 0.07f);
			T.Add(M);
		}
		{
			// leuchtschnecke (St. 4–6, neutral): Schnecken aus dem Pilzhain, leuchten jetzt blau
			FPortalisMonsterType M = ByRule(TEXT("leuchtschnecke"), LOCTEXT("Leuchtschnecke", "Leuchtschnecke"), 5, 0.9f, 0.9f);
			M.Build = TEXT("Schnecke");   // E67: aus Teilen statt Spielerpuppe
			M.AttackInterval = 2.6f; M.AggroRadius = 0.f; M.Roam = 4000.f;
			M.Scale = 0.8f; M.WalkSpeed = 60.f; M.RunSpeed = 200.f;
			M.MaterialPath = FrostSkin; M.Glow = 10.f; M.CrackColor = FLinearColor(0.3f, 0.6f, 1.f); M.SkinColor = FLinearColor(0.14f, 0.14f, 0.17f);
			M.LightIntensity = 800.f;
			T.Add(M);
		}
		{
			// erwachter-moorgeist (St. 5–7, aggressiv): Lichter in Hüllen aus Moos
			FPortalisMonsterType M = ByRule(TEXT("erwachter-moorgeist"), LOCTEXT("ErwachterMoorgeist", "Erwachter Moorgeist"), 6, 1.f, 1.05f);
			M.Build = TEXT("Elementar");   // E67: aus Teilen statt Spielerpuppe
			M.AttackInterval = 2.0f; M.AggroRadius = 1100.f; M.Roam = 7000.f;
			M.Scale = 1.05f;
			M.MaterialPath = FrostSkin; M.Glow = 12.f; M.CrackColor = FLinearColor(0.5f, 1.f, 0.6f); M.SkinColor = FLinearColor(0.05f, 0.11f, 0.035f);
			M.LightIntensity = 1500.f;
			T.Add(M);
		}
		{
			// steinwurzel (St. 7–9, revierhaft): Wurzelwesen, mit alten Pfortenbauer-Steinen verwachsen
			FPortalisMonsterType M = ByRule(TEXT("steinwurzel"), LOCTEXT("Steinwurzel", "Steinwurzel"), 8, 1.4f, 1.05f);
			M.Build = TEXT("Golem");   // E67: aus Teilen statt Spielerpuppe
			M.AttackInterval = 2.8f; M.AggroRadius = 650.f; M.Roam = 3500.f;
			M.Scale = 1.4f; M.WalkSpeed = 90.f; M.RunSpeed = 300.f;
			M.MaterialPath = FrostSkin; M.Glow = 3.f; M.CrackColor = FLinearColor(0.6f, 0.9f, 0.3f); M.SkinColor = FLinearColor(0.17f, 0.15f, 0.11f);
			T.Add(M);
		}
		// --- Wildtiere für alle Gebiete (Thomas 01.12.: „mehr Kreaturen“): meist friedlich, machen die Gegend lebendig ---
		{
			FPortalisMonsterType M = ByRule(TEXT("rothirsch"), LOCTEXT("Rothirsch", "Rothirsch"), 2, 1.1f, 0.8f);   // wehrt sich mit dem Geweih
			M.AggroRadius = 0.f; M.Roam = 9000.f; M.WalkSpeed = 140.f; M.RunSpeed = 620.f; M.Animal = TEXT("Stag");
			T.Add(M);
		}
		{
			FPortalisMonsterType M = ByRule(TEXT("hirschkuh"), LOCTEXT("Hirschkuh", "Hirschkuh"), 1, 0.8f, 0.5f);
			M.AggroRadius = 0.f; M.Roam = 9000.f; M.WalkSpeed = 140.f; M.RunSpeed = 620.f; M.Animal = TEXT("Doe");
			M.bFlee = true;   // kein Angriff im Modell: flieht vor dem Angreifer
			T.Add(M);
		}
		{
			FPortalisMonsterType M = ByRule(TEXT("wildschwein"), LOCTEXT("Wildschwein", "Wildschwein"), 3, 1.1f, 1.f);
			M.AttackInterval = 2.2f; M.AggroRadius = 450.f; M.Roam = 7000.f; M.WalkSpeed = 110.f; M.RunSpeed = 460.f;
			M.Animal = TEXT("Pig"); M.AnimalSkin = TEXT("Dirty"); M.Scale = 1.1f;
			T.Add(M);
		}
		{
			FPortalisMonsterType M = ByRule(TEXT("kraehe"), LOCTEXT("Kraehe", "Krähe"), 1, 0.5f, 0.5f);
			M.AggroRadius = 0.f; M.Roam = 5000.f; M.WalkSpeed = 80.f; M.RunSpeed = 280.f; M.Animal = TEXT("Crow"); M.Scale = 1.2f;
			T.Add(M);
		}
		// --- Die Hohe Mark (Akt I, St. 10–14; content-data/creatures, PC 2 02.12.) ---
		{
			// schlickzange (St. 10–11, neutral): flache Flusskrebse im Uferschlamm
			FPortalisMonsterType M = ByRule(TEXT("schlickzange"), LOCTEXT("Schlickzange", "Schlickzange"), 10, 1.f, 0.9f);
			M.Build = TEXT("Krebs");   // E67: aus Teilen statt Spielerpuppe
			M.AttackInterval = 2.2f; M.AggroRadius = 0.f; M.Roam = 3500.f;
			M.Scale = 0.9f; M.WalkSpeed = 80.f; M.RunSpeed = 280.f;
			M.MaterialPath = FrostSkin; M.Glow = 1.f; M.CrackColor = FLinearColor(0.9f, 0.45f, 0.25f); M.SkinColor = FLinearColor(0.12f, 0.09f, 0.06f);
			T.Add(M);
		}
		{
			// rissbrut (St. 10–13, aggressiv): Brut aus den Rissen am Weidenufer, violettes Licht
			FPortalisMonsterType M = ByRule(TEXT("rissbrut"), LOCTEXT("Rissbrut", "Rissbrut"), 11, 0.9f, 1.f);
			M.AttackInterval = 1.8f; M.AggroRadius = 1000.f; M.Roam = 3500.f; M.WalkSpeed = 150.f; M.RunSpeed = 480.f;
			M.Animal = TEXT("Barghest"); M.Scale = 0.75f;
			M.LightIntensity = 700.f; M.CrackColor = FLinearColor(0.6f, 0.3f, 1.f);
			T.Add(M);
		}
		{
			// graubaer (St. 12–14, revierhaft): bis ein Bärenmodell da ist, ein großes graues Tier (Barghest-Körper)
			FPortalisMonsterType M = ByRule(TEXT("graubaer"), LOCTEXT("Graubaer", "Graubär"), 13, 1.5f, 1.15f);
			M.AttackInterval = 2.6f; M.AggroRadius = 650.f; M.Roam = 5000.f; M.WalkSpeed = 110.f; M.RunSpeed = 420.f;
			M.Animal = TEXT("Barghest"); M.Scale = 1.35f;
			T.Add(M);
		}
		{
			// huegelluchs (St. 10–12, revierhaft): großer Fuchs-Körper als Luchs
			FPortalisMonsterType M = ByRule(TEXT("huegelluchs"), LOCTEXT("Huegelluchs", "Hügelluchs"), 11, 0.9f, 1.f);
			M.AttackInterval = 1.7f; M.AggroRadius = 800.f; M.Roam = 6000.f; M.WalkSpeed = 160.f; M.RunSpeed = 520.f;
			M.Animal = TEXT("QFox"); M.Scale = 1.5f;
			T.Add(M);
		}
		{
			FPortalisMonsterType M = ByRule(TEXT("schmuggler"), LOCTEXT("Schmuggler", "Varn-Schmuggler"), 13, 1.1f, 1.05f);
			M.AttackInterval = 2.0f; M.AggroRadius = 1100.f; M.Roam = 4500.f;
			M.LookClass = TEXT("/Game/MetaHumans/Kellan/BP_Kellan.BP_Kellan_C");
			M.Weapon = MonsterSwordPath;
			T.Add(M);
		}
		{
			// turmwaechter (St. 12–14, revierhaft): erwachte Steinwächter der Pfortenbauer an den Wachtürmen
			FPortalisMonsterType M = ByRule(TEXT("turmwaechter"), LOCTEXT("Turmwaechter", "Erwachter Turmwächter"), 13, 1.6f, 1.1f);
			M.Build = TEXT("Golem");   // E67: aus Teilen statt Spielerpuppe
			M.AttackInterval = 2.8f; M.AggroRadius = 700.f; M.Roam = 2500.f;
			M.Scale = 1.4f; M.WalkSpeed = 90.f; M.RunSpeed = 300.f;
			T.Add(M);
		}
		// --- Dungeon „Die Zollfeste“ (P2-44, St. 14, content-data/dungeons/zollfeste.json): drei Bosse, Mechaniken in PortalisBossMechanics.cpp ---
		{
			FPortalisMonsterType M = ByRule(TEXT("marga-russfinger"), LOCTEXT("Marga", "Marga Rußfinger"), 14, 4.f, 1.15f);
			M.AttackInterval = 2.0f; M.AggroRadius = 1400.f; M.Roam = 400.f; M.Scale = 1.1f;
			M.LookClass = TEXT("/Game/Blueprints/RetargetedCharacters/BP_Echo.BP_Echo_C");
			M.Weapon = MonsterSwordPath;
			M.Xp = 900;
			T.Add(M);
		}
		{
			FPortalisMonsterType M = ByRule(TEXT("rissbrutmutter"), LOCTEXT("Brutmutter", "Die Brutmutter"), 14, 5.f, 1.2f);
			M.AttackInterval = 2.4f; M.AggroRadius = 1500.f; M.Roam = 300.f; M.WalkSpeed = 80.f; M.RunSpeed = 260.f;
			M.Animal = TEXT("Barghest"); M.Scale = 2.4f;
			M.LightIntensity = 4000.f; M.CrackColor = FLinearColor(0.6f, 0.3f, 1.f);
			M.Xp = 1100;
			T.Add(M);
		}
		{
			// der-zollwaechter: steinerner Wächter der Pfortenbauer (Steingestalt wie der Felsling, sehr groß)
			FPortalisMonsterType M = ByRule(TEXT("der-zollwaechter"), LOCTEXT("Zollwaechter", "Der Zollwächter"), 14, 6.f, 1.3f);
			M.Build = TEXT("Golem");   // E67: aus Teilen statt Spielerpuppe
			M.AttackInterval = 2.8f; M.AggroRadius = 1800.f; M.Roam = 400.f; M.WalkSpeed = 80.f; M.RunSpeed = 260.f;
			M.Scale = 2.8f;
			M.Xp = 1400;
			T.Add(M);
		}
		// --- Fehlende Quest-Gegner der Startgebiete (P2-43, PC 2; content-data/creatures) ---
		{
			// aschekaefer (St. 1, Glutkessel): Käfer im Aschefeld, Panzer für den Kessel (Quest „Käfer für den Kessel“)
			FPortalisMonsterType M = ByRule(TEXT("aschekaefer"), LOCTEXT("Aschekaefer", "Aschekäfer"), 1, 0.85f, 0.7f);
			M.Build = TEXT("Kaefer");   // E67: aus Teilen statt Spielerpuppe
			M.AttackInterval = 2.4f; M.AggroRadius = 0.f; M.Roam = 5000.f;
			M.Scale = 0.75f; M.WalkSpeed = 90.f; M.RunSpeed = 300.f;
			M.MaterialPath = FrostSkin; M.Glow = 2.f; M.CrackColor = FLinearColor(1.f, 0.4f, 0.08f); M.SkinColor = FLinearColor(0.05f, 0.045f, 0.04f);
			T.Add(M);
		}
		{
			// rissranke (St. 4–5, Graufichtenwald, revierhaft): Ranke aus einem Riss, bleiche Blüten (Quest „Was die Rehe meiden“)
			FPortalisMonsterType M = ByRule(TEXT("rissranke"), LOCTEXT("Rissranke", "Rissranke"), 4, 1.f, 0.9f);
			M.Build = TEXT("Pflanze");   // E67: aus Teilen statt Spielerpuppe
			M.AttackInterval = 2.2f; M.AggroRadius = 600.f; M.Roam = 1500.f;
			M.Scale = 0.95f; M.WalkSpeed = 60.f; M.RunSpeed = 220.f;
			M.MaterialPath = FrostSkin; M.Glow = 6.f; M.CrackColor = FLinearColor(0.75f, 0.45f, 1.f); M.SkinColor = FLinearColor(0.06f, 0.08f, 0.05f);
			T.Add(M);
		}
		// --- Lebendige Waldstadt Lethwyn (P2-40, Thomas 01.12.: „Leute laufen rum, Kinder spielen, liebe Kreaturen“) ---
		// friedlich: nicht angreifbar, kein Ziel, laufen nur in ihrem kleinen Bereich umher
		auto Friendly = [&T](const TCHAR* Id, const FText& Name, float Roam, float Walk, float Scale, const TCHAR* Look, const TCHAR* Animal)
		{
			FPortalisMonsterType M = ByRule(Id, Name, 1, 1.f, 0.1f);
			M.bFriendly = true; M.AggroRadius = 0.f; M.Roam = Roam; M.WalkSpeed = Walk; M.RunSpeed = Walk * 2.f; M.Scale = Scale;
			M.LookClass = Look; M.Animal = Animal; M.Xp = 0;
			T.Add(M);
		};
		Friendly(TEXT("waldbewohner"), LOCTEXT("Waldbewohner", "Waldbewohner"), 3500.f, 120.f, 1.f, TEXT("/Game/Blueprints/RetargetedCharacters/BP_Twinblast.BP_Twinblast_C"), nullptr);
		Friendly(TEXT("waldbewohnerin"), LOCTEXT("Waldbewohnerin", "Waldbewohnerin"), 3500.f, 115.f, 0.97f, TEXT("/Game/Blueprints/RetargetedCharacters/BP_Echo.BP_Echo_C"), nullptr);
		Friendly(TEXT("velthari-kind"), LOCTEXT("VeltharKind", "Velthari-Kind"), 1300.f, 230.f, 0.62f, TEXT("/Game/Blueprints/RetargetedCharacters/BP_Echo.BP_Echo_C"), nullptr);
		Friendly(TEXT("velthari-junge"), LOCTEXT("VeltharJunge", "Velthari-Junge"), 1300.f, 230.f, 0.6f, TEXT("/Game/Blueprints/RetargetedCharacters/BP_Twinblast.BP_Twinblast_C"), nullptr);
		// Leute auf dem Brückenmarkt (Hohe Mark, Menschen)
		Friendly(TEXT("buerger"), LOCTEXT("Buerger", "Bürger"), 2500.f, 120.f, 1.f, TEXT("/Game/MetaHumans/Kellan/BP_Kellan.BP_Kellan_C"), nullptr);
		Friendly(TEXT("buergerin"), LOCTEXT("Buergerin", "Bürgerin"), 2500.f, 115.f, 0.97f, TEXT("/Game/Blueprints/RetargetedCharacters/BP_Echo.BP_Echo_C"), nullptr);
		Friendly(TEXT("stadtkind"), LOCTEXT("Stadtkind", "Kind"), 1200.f, 220.f, 0.6f, TEXT("/Game/Blueprints/RetargetedCharacters/BP_Twinblast.BP_Twinblast_C"), nullptr);
		// Kinder im Sandkasten (Thomas 02.12.: „im Sand spielende Kinder“): bleiben auf 2–3 m, langsam
		Friendly(TEXT("sandkind"), LOCTEXT("Sandkind", "Velthari-Kind"), 250.f, 55.f, 0.58f, TEXT("/Game/Blueprints/RetargetedCharacters/BP_Echo.BP_Echo_C"), nullptr);
		Friendly(TEXT("sandjunge"), LOCTEXT("Sandjunge", "Velthari-Junge"), 250.f, 55.f, 0.6f, TEXT("/Game/Blueprints/RetargetedCharacters/BP_Twinblast.BP_Twinblast_C"), nullptr);
		Friendly(TEXT("lichtreh"), LOCTEXT("Lichtreh", "Lichtreh"), 4000.f, 110.f, 0.9f, nullptr, TEXT("Doe"));
		Friendly(TEXT("moosfuchs"), LOCTEXT("Moosfuchs", "Moosfuchs"), 3000.f, 130.f, 1.f, nullptr, TEXT("QFox"));
		Friendly(TEXT("waldhirsch"), LOCTEXT("Waldhirsch", "Waldhirsch"), 4500.f, 110.f, 1.f, nullptr, TEXT("QDeer"));
		// --- Glutkessel: fehlende Quest-Gegner (Prolog Ezhari, Daten content-data/creatures; PC 2) ---
		{
			// funkenhaeher: krähengroße Vögel mit glühenden Federspitzen
			FPortalisMonsterType M = ByRule(TEXT("funkenhaeher"), LOCTEXT("Funkenhaeher", "Funkenhäher"), 4, 0.8f, 0.9f);
			M.AttackInterval = 1.7f; M.AggroRadius = 600.f; M.Roam = 5000.f; M.WalkSpeed = 100.f; M.RunSpeed = 360.f;
			M.Animal = TEXT("Crow"); M.Scale = 1.4f;
			M.LightIntensity = 500.f; M.CrackColor = FLinearColor(1.f, 0.45f, 0.08f);
			T.Add(M);
		}
		{
			// rauchpirscher: Schatten aus kaltem Rauch vom Riss am Lavasee – wo sie gehen, brennt das Feuer blau
			FPortalisMonsterType M = ByRule(TEXT("rauchpirscher"), LOCTEXT("Rauchpirscher", "Rauchpirscher"), 6, 1.f, 1.05f);
			M.Build = TEXT("Elementar");   // E67: aus Teilen statt Spielerpuppe
			M.AttackInterval = 1.9f; M.AggroRadius = 1100.f; M.Roam = 5000.f; M.Scale = 1.1f;
			M.MaterialPath = TEXT("/Game/Portalis/Materialien/M_Portalis_Ezhari_Haut.M_Portalis_Ezhari_Haut");
			M.Glow = 8.f; M.CrackColor = FLinearColor(0.25f, 0.45f, 1.f); M.SkinColor = FLinearColor(0.03f, 0.03f, 0.035f);
			M.LightIntensity = 1200.f;
			T.Add(M);
		}
		{
			// erwachter-glutwaechter: große, uralte Glutwesen mit steinernen Bannringen vor der Erloschenen Pforte
			FPortalisMonsterType M = ByRule(TEXT("erwachter-glutwaechter"), LOCTEXT("ErwGlutwaechter", "Erwachter Glutwächter"), 9, 1.6f, 1.1f);
			M.Build = TEXT("Golem");   // E67: aus Teilen statt Spielerpuppe
			M.AttackInterval = 3.0f; M.AggroRadius = 700.f; M.Roam = 3000.f; M.Scale = 1.6f; M.WalkSpeed = 90.f; M.RunSpeed = 300.f;
			M.MaterialPath = TEXT("/Game/Portalis/Materialien/M_Portalis_Ezhari_Haut.M_Portalis_Ezhari_Haut");
			M.Glow = 14.f; M.CrackColor = FLinearColor(1.f, 0.5f, 0.1f); M.SkinColor = FLinearColor(0.08f, 0.06f, 0.05f);
			M.LightIntensity = 2500.f;
			T.Add(M);
		}
		// --- Falkenrast/Graufichtenwald: weitere Arten aus content-data/creatures (Thomas 01.12.: „mehr Monster“) ---
		{
			FPortalisMonsterType M = ByRule(TEXT("reh"), LOCTEXT("Reh", "Reh"), 1, 0.8f, 0.5f);   // scheu: wehrt sich nur
			M.AggroRadius = 0.f; M.Roam = 9000.f; M.WalkSpeed = 150.f; M.RunSpeed = 600.f; M.Animal = TEXT("Doe");
			M.bFlee = true;   // kein Angriff im Modell: flieht vor dem Angreifer
			T.Add(M);
		}
		// Junge Tiere vor dem Dorf (St. 1–2): ersetzen die Menschenlager Strauchdieb/Wildererin als erste Gegner
		{
			FPortalisMonsterType M = ByRule(TEXT("jungwolf"), LOCTEXT("Jungwolf", "Junger Graufichtenwolf"), 1, 0.9f, 0.9f);
			M.AttackInterval = 2.2f; M.AggroRadius = 700.f; M.Roam = 11000.f; M.WalkSpeed = 160.f; M.RunSpeed = 480.f;
			M.Animal = TEXT("Wolf"); M.Scale = 0.8f;
			T.Add(M);
		}
		{
			FPortalisMonsterType M = ByRule(TEXT("frischling"), LOCTEXT("Frischling", "Frischling"), 1, 0.9f, 0.8f);   // wehrt sich nur
			M.AttackInterval = 2.4f; M.AggroRadius = 0.f; M.Roam = 9000.f; M.WalkSpeed = 100.f; M.RunSpeed = 400.f;
			M.Animal = TEXT("Pig"); M.AnimalSkin = TEXT("Dirty"); M.Scale = 0.65f;   // borstig wie der Keiler
			T.Add(M);
		}
		{
			FPortalisMonsterType M = ByRule(TEXT("jungfuchs"), LOCTEXT("Jungfuchs", "Junger Rotfuchs"), 2, 0.9f, 1.f);   // revierhaft
			M.AttackInterval = 2.0f; M.AggroRadius = 500.f; M.Roam = 10000.f; M.WalkSpeed = 170.f; M.RunSpeed = 500.f;
			M.Animal = TEXT("Fox"); M.Scale = 1.f;
			T.Add(M);
		}
		{
			FPortalisMonsterType M = ByRule(TEXT("keiler"), LOCTEXT("Keiler", "Graufichtenkeiler"), 3, 1.2f, 1.f);
			M.AttackInterval = 2.2f; M.AggroRadius = 500.f; M.Roam = 7000.f; M.WalkSpeed = 120.f; M.RunSpeed = 480.f;
			M.Animal = TEXT("Pig"); M.AnimalSkin = TEXT("Dirty"); M.Scale = 1.2f;   // M_Pig → M_PigDirty: borstig, dunkel
			T.Add(M);
		}
		{
			FPortalisMonsterType M = ByRule(TEXT("graufichtenwolf"), LOCTEXT("GFWolf", "Graufichtenwolf"), 3, 1.f, 1.f);
			M.AttackInterval = 2.0f; M.AggroRadius = 800.f; M.Roam = 9000.f; M.WalkSpeed = 170.f; M.RunSpeed = 520.f;
			M.Animal = TEXT("Wolf");
			T.Add(M);
		}
		{
			FPortalisMonsterType M = ByRule(TEXT("schimmerwolf"), LOCTEXT("Schimmerwolf", "Schimmerwolf"), 5, 1.05f, 1.05f);
			M.AttackInterval = 1.8f; M.AggroRadius = 1100.f; M.Roam = 8000.f; M.WalkSpeed = 180.f; M.RunSpeed = 560.f;
			M.Animal = TEXT("Wolf"); M.AnimalSkin = TEXT("Dark"); M.Scale = 1.1f;   // dunkles Fell, blaues Schimmern als Licht
			M.LightIntensity = 600.f; M.CrackColor = FLinearColor(0.3f, 0.55f, 1.f);
			T.Add(M);
		}
		{
			FPortalisMonsterType M = ByRule(TEXT("wegelagerer"), LOCTEXT("Wegelagerer", "Wegelagerer"), 5, 1.1f, 1.f);
			M.AttackInterval = 2.0f; M.AggroRadius = 1100.f; M.Roam = 6000.f;
			M.LookClass = TEXT("/Game/MetaHumans/Kellan/BP_Kellan.BP_Kellan_C");
			M.Weapon = MonsterSwordPath;   // einzige Menschen-Bande in Falkenrast, bewaffnet
			T.Add(M);
		}
		{
			// risskriecher: Wesen der Anderen Seite aus den Rissen – dämonischer Hund (Barghest)
			FPortalisMonsterType M = ByRule(TEXT("risskriecher"), LOCTEXT("Risskriecher", "Risskriecher"), 7, 1.1f, 1.05f);
			M.AttackInterval = 1.9f; M.AggroRadius = 1200.f; M.Roam = 6000.f; M.WalkSpeed = 160.f; M.RunSpeed = 540.f;
			M.Animal = TEXT("Barghest");
			M.LightIntensity = 900.f; M.CrackColor = FLinearColor(0.55f, 0.3f, 1.f);
			T.Add(M);
		}
		// --- Gezeitenbucht (Wasser, Nerai-Prolog, St. 1–8; P2-24, PC 2), Daten: content-data/creatures ---
		// Alle aus Teilen (E67) mit dem Hautmaterial (Glut = Leuchtlinien): Krebs, Hai, Elementar, Schnecke, Pflanze, Golem
		{
			// strandkrabbe (St. 1–2, neutral): orangerote Krabben am Sandstrand, zwicken nur, wenn man sie ärgert
			FPortalisMonsterType M = ByRule(TEXT("strandkrabbe"), LOCTEXT("Strandkrabbe", "Strandkrabbe"), 1, 0.85f, 0.75f);
			M.Build = TEXT("Krebs");
			M.AttackInterval = 2.2f; M.AggroRadius = 0.f; M.Roam = 4500.f;
			M.Scale = 0.85f; M.WalkSpeed = 110.f; M.RunSpeed = 330.f;
			M.MaterialPath = FrostSkin; M.Glow = 0.8f; M.CrackColor = FLinearColor(1.f, 0.75f, 0.4f); M.SkinColor = FLinearColor(0.75f, 0.18f, 0.06f);
			T.Add(M);
		}
		{
			// riffhai (St. 3–4, revierhaft): kleine graublaue Haie in der flachen Lagune, nur die Rückenflosse schaut heraus
			FPortalisMonsterType M = ByRule(TEXT("riffhai"), LOCTEXT("Riffhai", "Riffhai"), 3, 1.f, 1.05f);
			M.Build = TEXT("Hai");
			M.AttackInterval = 1.9f; M.AggroRadius = 700.f; M.Roam = 5000.f;
			M.Scale = 1.45f; M.WalkSpeed = 140.f; M.RunSpeed = 460.f;
			M.MaterialPath = FrostSkin; M.Glow = 1.5f; M.CrackColor = FLinearColor(0.75f, 0.95f, 1.f); M.SkinColor = FLinearColor(0.28f, 0.36f, 0.45f);
			T.Add(M);
		}
		{
			// gischtgeist (St. 4–5, aggressiv): Wesen aus Gischt und Meerschaum an Felsinseln und Klippenfuß, weiß-türkis leuchtend
			FPortalisMonsterType M = ByRule(TEXT("gischtgeist"), LOCTEXT("Gischtgeist", "Gischtgeist"), 4, 0.85f, 1.f);
			M.Build = TEXT("Elementar");
			M.AttackInterval = 1.8f; M.AggroRadius = 1000.f; M.Roam = 4500.f;
			M.Scale = 0.85f; M.WalkSpeed = 160.f; M.RunSpeed = 470.f;
			M.MaterialPath = FrostSkin; M.Glow = 10.f; M.CrackColor = FLinearColor(0.55f, 1.f, 0.95f); M.SkinColor = FLinearColor(0.82f, 0.9f, 0.92f);
			M.LightIntensity = 1000.f;
			T.Add(M);
		}
		{
			// schlickkriecher (St. 5–6, neutral): träge Schlammschnecken im Flussdelta, Haus voller Muscheln
			FPortalisMonsterType M = ByRule(TEXT("schlickkriecher"), LOCTEXT("Schlickkriecher", "Schlickkriecher"), 5, 1.15f, 0.95f);
			M.Build = TEXT("Schnecke");
			M.AttackInterval = 2.6f; M.AggroRadius = 0.f; M.Roam = 3500.f;
			M.Scale = 1.0f; M.WalkSpeed = 60.f; M.RunSpeed = 200.f;
			M.MaterialPath = FrostSkin; M.Glow = 2.f; M.CrackColor = FLinearColor(0.6f, 0.85f, 0.35f); M.SkinColor = FLinearColor(0.2f, 0.17f, 0.09f);
			T.Add(M);
		}
		{
			// tiefenrufer (St. 6–7, revierhaft): riesige Seeanemonen an Grotte und äußerem Riff, rufen mit violettblauem Licht
			FPortalisMonsterType M = ByRule(TEXT("tiefenrufer"), LOCTEXT("Tiefenrufer", "Tiefenrufer"), 6, 1.05f, 1.05f);
			M.Build = TEXT("Pflanze");
			M.AttackInterval = 2.2f; M.AggroRadius = 650.f; M.Roam = 1200.f;
			M.Scale = 1.1f; M.WalkSpeed = 50.f; M.RunSpeed = 200.f;
			M.MaterialPath = FrostSkin; M.Glow = 9.f; M.CrackColor = FLinearColor(0.5f, 0.45f, 1.f); M.SkinColor = FLinearColor(0.16f, 0.1f, 0.3f);
			M.LightIntensity = 900.f;
			T.Add(M);
		}
		{
			// gezeitenwaechter-golem (St. 8, revierhaft): alte Steinwächter am Steinkreis der Gezeiten, blau-türkise Leuchtlinien
			FPortalisMonsterType M = ByRule(TEXT("gezeitenwaechter-golem"), LOCTEXT("GezeitenGolem", "Gezeitenwächter-Golem"), 8, 1.5f, 1.05f);
			M.Build = TEXT("Golem");
			M.AttackInterval = 2.8f; M.AggroRadius = 650.f; M.Roam = 2500.f;
			M.Scale = 1.5f; M.WalkSpeed = 90.f; M.RunSpeed = 300.f;
			M.MaterialPath = FrostSkin; M.Glow = 12.f; M.CrackColor = FLinearColor(0.3f, 0.85f, 1.f); M.SkinColor = FLinearColor(0.28f, 0.42f, 0.5f);
			M.LightIntensity = 2000.f;
			T.Add(M);
		}
		// friedlich: Möwen am Strand und auf den Stegen von Maelis (Krähen-Modell als Platzhalter, bis es ein Möwenmodell gibt)
		Friendly(TEXT("moewe"), LOCTEXT("Moewe", "Möwe"), 3000.f, 90.f, 1.1f, nullptr, TEXT("Crow"));
		// Test-Arten für den Stilvergleich (-PortalisTierVergleich): je Tiermodell ein friedliches Tier „tier-<Kürzel>“
		for (const FAnimalSet& A : FantasySets)
		{
			FPortalisMonsterType M = ByRule(*FString::Printf(TEXT("tier-%s"), A.Key).ToLower(), FText::FromString(A.Key), 1, 1.f, 1.f);
			M.AggroRadius = 0.f; M.Roam = 300.f; M.Animal = A.Key;
			T.Add(M);
		}
		for (const FAnimalSet& A : AnimalSets)
		{
			FPortalisMonsterType M = ByRule(*FString::Printf(TEXT("tier-%s"), A.Key).ToLower(), FText::FromString(A.Key), 1, 1.f, 1.f);
			M.AggroRadius = 0.f; M.Roam = 300.f; M.Animal = A.Key;
			T.Add(M);
		}
		return T;
	}
}

const FPortalisMonsterType* FPortalisMonsterType::Find(FName Id)
{
	static const TArray<FPortalisMonsterType> Types = MakeTypes();
	return Types.FindByPredicate([Id](const FPortalisMonsterType& T) { return T.Id == Id; });
}

APortalisMonster::APortalisMonster()
{
	PrimaryActorTick.bCanEverTick = true;
	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Kapsel"));
	Capsule->InitCapsuleSize(36.f, 90.f);
	Capsule->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Capsule->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	RootComponent = Capsule;

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> Mannequin(TEXT("/Game/Characters/UEFN_Mannequin/Meshes/SKM_UEFN_Mannequin.SKM_UEFN_Mannequin"));
	Driver = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Puppe"));
	Driver->SetupAttachment(Capsule);
	Driver->SetSkeletalMesh(Mannequin.Object);
	Driver->SetRelativeLocationAndRotation(FVector(0, 0, -90.f), FRotator(0, -90.f, 0));
	Driver->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Driver->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Driver->bSuppressNotifyEventDispatch = true; // keine Schrittgeräusche aus den Animationen (waren überall zu hören)

	Unit = CreateDefaultSubobject<UPortalisUnitComponent>(TEXT("Einheit"));
	Unit->bHostile = true;
}

void APortalisMonster::Setup(FName TypeId, const FVector& Home, float RoamRadius)
{
	Type = FPortalisMonsterType::Find(TypeId);
	HomeLocation = Home;
	Roam = RoamRadius;
}

void APortalisMonster::BeginPlay()
{
	Super::BeginPlay();
	if (!Type)
	{
		Type = FPortalisMonsterType::Find(TEXT("strauchdieb"));
	}
	if (HomeLocation.IsZero())
	{
		HomeLocation = GetActorLocation();
	}
	Unit->DisplayName = Type->Name;
	Unit->bHostile = !Type->bFriendly;
	Unit->Level = Type->Level;
	Unit->MaxHealth = Unit->Health = Type->Health;
	if (UPortalisDungeonSubsystem::IsHeroic(GetWorld()))
	{
		// Heroische Instanz: mehr Leben und Schaden (PortalisDungeons.h)
		Unit->MaxHealth = Unit->Health = FMath::RoundToFloat(Type->Health * UPortalisDungeonSubsystem::HeroicHealth);
		DamageMult = UPortalisDungeonSubsystem::HeroicDamage;
	}
	Unit->HeightCm = 185.f * Type->Scale;
	SetActorScale3D(FVector(Type->Scale));

	IdleAnim = Anim(TEXT("Idle/M_Neutral_Stand_Idle_Loop"));
	WalkAnim = Anim(TEXT("Walk/M_Neutral_Walk_Loop_F"));
	RunAnim = Anim(TEXT("Run/M_Neutral_Run_Loop_F"));
	AttackAnim = Anim(TEXT("Interactions/Takedowns/M_relaxed_takedown_stand_F_A_"));
	HitAnim = Anim(TEXT("Interactions/Shoves/M_relaxed_ragdoll_shove_stand_F_V_"));
	DeathAnim = Anim(TEXT("Interactions/Takedowns/M_relaxed_takedown_stand_F_V_"));

	UClass* LookClass = Type->LookClass ? LoadClass<AActor>(nullptr, Type->LookClass) : nullptr;
	if (Type->Build)
	{
		BuildParts();   // E67: Wesen aus Teilen (PortalisMonsterParts.cpp)
	}
	else if (Type->Animal && SetupAnimal())
	{
		// Tiermodell gesetzt (Modell, Fell, Bewegungen, kleinere Kapsel)
	}
	else if (LookClass)
	{
		Driver->SetHiddenInGame(true); // Bewegungsquelle; sichtbar ist die Figur, die daran hängt
		FActorSpawnParameters P;
		P.Owner = this;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Look = GetWorld()->SpawnActor<AActor>(LookClass, Driver->GetComponentTransform(), P);
		if (Look)
		{
			Look->AttachToComponent(Driver, FAttachmentTransformRules::SnapToTargetIncludingScale);
			Look->SetActorEnableCollision(false);
			VaryLook();
		}
		if (Look && Type->Weapon)
		{
			// Bewaffnet: Waffe an die rechte Hand der sichtbaren Figur (wie EquipWeapon beim Spieler, PortalisCombat.cpp)
			UStaticMesh* WeaponMesh = LoadObject<UStaticMesh>(nullptr, Type->Weapon);
			USkeletalMeshComponent* Body = nullptr;
			TArray<USkeletalMeshComponent*> Meshes;
			Look->GetComponents(Meshes);
			for (USkeletalMeshComponent* M : Meshes)
			{
				if (M->DoesSocketExist(TEXT("weapon_r")) || M->DoesSocketExist(TEXT("hand_r")))
				{
					Body = M;
					if (M->IsVisible())
					{
						break;
					}
				}
			}
			if (WeaponMesh && Body)
			{
				WeaponComp = NewObject<UStaticMeshComponent>(Look, TEXT("PortalisGegnerWaffe"));
				WeaponComp->SetStaticMesh(WeaponMesh);
				WeaponComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				WeaponComp->SetupAttachment(Body, Body->DoesSocketExist(TEXT("weapon_r")) ? FName(TEXT("weapon_r")) : FName(TEXT("hand_r")));
				WeaponComp->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));   // Klinge nach vorn wie beim Spieler (portalis.WaffeDrehung 0,0,90)
				WeaponComp->RegisterComponent();
				// Schwerthiebe der Spielerfigur (UEFN-Skelett wie die Puppe); je Angriff zufällig einer
				for (const TCHAR* Hieb : {TEXT("A_Hieb_Seite"), TEXT("A_Hieb_Hoch"), TEXT("A_Hieb_Mitte"), TEXT("A_Hieb_Schlag")})
				{
					if (UAnimSequenceBase* A = LoadObject<UAnimSequenceBase>(nullptr, *FString::Printf(TEXT("/Game/Portalis/Animationen/Schwert/%s.%s"), Hieb, Hieb)))
					{
						AttackAnims.Add(A);
					}
				}
				if (AttackAnims.Num() > 0)
				{
					AttackAnim = AttackAnims[0];
				}
			}
			else
			{
				UE_LOG(LogPortalis, Warning, TEXT("[Monster] %s: %s"), *Type->Id.ToString(), !WeaponMesh ? TEXT("Waffe fehlt") : TEXT("keine Hand gefunden"));
			}
		}
	}
	else
	{
		// Felsling: die Puppe selbst, mit Steinoberfläche aus dem Dorf-Paket; Feuerwesen: Glutmaterial
		Driver->SetHiddenInGame(false);
		UMaterialInterface* Custom = Type->MaterialPath ? LoadObject<UMaterialInterface>(nullptr, Type->MaterialPath) : nullptr;
		if (Custom)
		{
			UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Custom, this);
			MID->SetScalarParameterValue(TEXT("Glut"), Type->Glow);
			MID->SetVectorParameterValue(TEXT("RissFarbe"), Type->CrackColor);
			MID->SetVectorParameterValue(TEXT("HautFarbe"), Type->SkinColor);
			for (int32 i = 0; i < Driver->GetNumMaterials(); ++i)
			{
				Driver->SetMaterial(i, MID);
			}
			if (Type->LightIntensity > 0.f)
			{
				UPointLightComponent* L = NewObject<UPointLightComponent>(this);
				L->SetupAttachment(Driver, TEXT("spine_03"));
				L->SetIntensity(Type->LightIntensity);
				L->SetAttenuationRadius(380.f);
				L->SetLightColor(Type->CrackColor);
				L->SetCastShadows(false);
				L->RegisterComponent();
			}
		}
		else if (UStaticMesh* Stone = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ElderboomVillage/Meshes/SM_Mossy_Stone_Wall_ukhgdfyga_lod3_Var1.SM_Mossy_Stone_Wall_ukhgdfyga_lod3_Var1")))
		{
			if (UMaterialInterface* Mat = Stone->GetMaterial(0))
			{
				for (int32 i = 0; i < Driver->GetNumMaterials(); ++i)
				{
					Driver->SetMaterial(i, Mat);
				}
			}
		}
	}
	DamageHandle = UPortalisUnitComponent::OnDamage.AddUObject(this, &APortalisMonster::OnDamage);
	SetState(EState::Wait);
	FVector Start = GetActorLocation();
	FloatOnWater(Start);
	if (!Start.Equals(GetActorLocation()))
	{
		SetActorLocation(Start, false);   // Möwe über Wasser gesetzt: gleich auf die Oberfläche
	}
}

void APortalisMonster::FloatOnWater(FVector& Pos) const
{
	if (!Type || Type->Id != FName(TEXT("moewe")))
	{
		return;
	}
	const float Half = Capsule->GetScaledCapsuleHalfHeight();
	float WaterZ = 0.f;
	if (UPortalisWaterSubsystem::SurfaceAt(GetWorld(), Pos, WaterZ) && Pos.Z - Half < WaterZ)
	{
		Pos.Z = WaterZ + Half - 6.f;   // Bauch knapp im Wasser
	}
}

void APortalisMonster::VaryLook()
{
	if (!Look || !Type)
	{
		return;
	}
	// Fest aus Art und Heimatplatz: gleiche Figur sieht bei jedem Start gleich aus, Nachbarn sehen verschieden aus
	const FString TypeId = Type->Id.ToString();
	const bool bChild = Type->Scale < 0.75f;
	const FString Seed = FString::Printf(TEXT("%s_%d_%d"), *TypeId, FMath::RoundToInt(HomeLocation.X / 100.f), FMath::RoundToInt(HomeLocation.Y / 100.f));
	const FPortalisNpcLookRoll Roll = PortalisNpcLook::Roll(Seed, bChild);
	PortalisNpcLook::Apply(Look, Roll, true);
	if (!Type->bFriendly)
	{
		return;
	}
	// Friedliche Bewohner: etwas verschieden groß und mit eigenem Namen; die Art („Bürgerin“) steht als Titel darunter
	SetActorScale3D(FVector(Type->Scale * Roll.Height));
	Unit->HeightCm = 185.f * Type->Scale * Roll.Height;
	const bool bFemale = Type->LookClass && FString(Type->LookClass).Contains(TEXT("Echo"));
	const FName People = (TypeId.StartsWith(TEXT("velthari")) || TypeId.StartsWith(TEXT("sand")) || TypeId.StartsWith(TEXT("waldbewohner"))) ? FName(TEXT("velthari"))
		: TypeId.StartsWith(TEXT("nerai")) ? FName(TEXT("nerai")) : FName(TEXT("mensch"));
	const FString Name = PortalisNpcLook::MakeName(People, bFemale, bChild, Seed);
	if (!Name.IsEmpty())
	{
		Unit->Title = Type->Name;
		Unit->DisplayName = FText::FromString(Name);
	}
}

bool APortalisMonster::SetupAnimal()
{
	const FAnimalSet* S = nullptr;
	for (const FAnimalSet& A : AnimalSets)
	{
		if (FCString::Stricmp(A.Key, Type->Animal) == 0)
		{
			S = &A;
		}
	}
	for (const FAnimalSet& A : FantasySets)
	{
		if (FCString::Stricmp(A.Key, Type->Animal) == 0)
		{
			S = &A;
		}
	}
	USkeletalMesh* Mesh = S ? LoadByPath<USkeletalMesh>(S->Mesh) : nullptr;
	if (!Mesh)
	{
		UE_LOG(LogPortalis, Warning, TEXT("[Monster] Tiermodell %s fehlt (Fab-Paket nicht kopiert?) – %s bleibt Puppe"), Type->Animal, *Type->Id.ToString());
		return false;
	}
	Driver->SetSkeletalMesh(Mesh);
	Driver->SetHiddenInGame(false);
	// Fellvariante: M_Wolf → M_WolfArctic, M_WolfFur → M_WolfFurArctic
	if (Type->AnimalSkin)
	{
		for (int32 i = 0; i < Driver->GetNumMaterials(); ++i)
		{
			if (const UMaterialInterface* M = Driver->GetMaterial(i))
			{
				const FString Variant = FPaths::GetPath(M->GetPathName()) / (M->GetName() + Type->AnimalSkin);
				if (UMaterialInterface* V = LoadByPath<UMaterialInterface>(Variant))
				{
					Driver->SetMaterial(i, V);
				}
			}
		}
	}
	// Kapsel an die Tiergröße anpassen (Füße am Kapselboden), Namensschild knapp über dem Rücken
	Driver->SetRelativeScale3D(FVector(S->MeshScale));
	const float MeshHeight = Mesh->GetBounds().BoxExtent.Z * 2.f * S->MeshScale;
	const float Half = FMath::Max(30.f, MeshHeight * 0.5f);
	Capsule->SetCapsuleSize(FMath::Min(Half, 45.f), Half);
	Driver->SetRelativeLocation(FVector(0, 0, -Half));
	Unit->HeightCm = MeshHeight * Type->Scale;
	// Lager setzen Monster für eine Puppenkapsel (halbe Höhe 90) auf den Boden – um den Unterschied absenken
	const FVector Drop(0, 0, (90.f - Half) * Type->Scale);
	SetActorLocation(GetActorLocation() - Drop);
	HomeLocation -= Drop;

	if (Type->LightIntensity > 0.f)
	{
		// Schimmern (Schimmerwolf, Risskriecher): schwaches farbiges Licht am Körper
		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetupAttachment(Driver);
		L->SetRelativeLocation(FVector(0, 0, MeshHeight * 0.6f / FMath::Max(0.01f, S->MeshScale)));
		L->SetIntensity(Type->LightIntensity);
		L->SetAttenuationRadius(320.f);
		L->SetLightColor(Type->CrackColor);
		L->SetCastShadows(false);
		L->RegisterComponent();
	}
	IdleAnim = AnimalAnim(*S, S->Idle);
	WalkAnim = AnimalAnim(*S, S->Walk);
	RunAnim = AnimalAnim(*S, S->Run);
	AttackAnim = AnimalAnim(*S, S->Attack);
	HitAnim = AnimalAnim(*S, S->Hit);
	DeathAnim = AnimalAnim(*S, S->Death);
	// Angriffe abwechseln (Biss + Sprungbiss/Kombo), Kampfhaltung zwischen den Angriffen
	AttackAnims.Reset();
	if (AttackAnim)
	{
		AttackAnims.Add(AttackAnim);
	}
	if (UAnimSequenceBase* Second = AnimalAnim(*S, S->Attack2))
	{
		AttackAnims.Add(Second);
	}
	CombatIdleAnim = AnimalAnim(*S, S->CombatIdle);
	return true;
}

void APortalisMonster::EndPlay(const EEndPlayReason::Type Reason)
{
	UPortalisUnitComponent::OnDamage.Remove(DamageHandle);
	if (Look)
	{
		Look->Destroy();
	}
	Super::EndPlay(Reason);
}

APawn* APortalisMonster::GetPlayerPawn() const
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	return PC ? PC->GetPawn() : nullptr;
}

void APortalisMonster::PlayLoop(UAnimSequenceBase* A)
{
	if (A && CurrentLoop != A && GetWorld()->GetTimeSeconds() >= ActionUntil)
	{
		CurrentLoop = A;
		Driver->PlayAnimation(A, true);
	}
}

void APortalisMonster::PlayOnce(UAnimSequenceBase* A, float BlockSeconds)
{
	if (A)
	{
		CurrentLoop = nullptr;
		Driver->PlayAnimation(A, false);
		if (A == AttackAnim) { PartAttackAt = GetWorld()->GetTimeSeconds(); }
		else if (A == HitAnim) { PartHitAt = GetWorld()->GetTimeSeconds(); }
		ActionUntil = GetWorld()->GetTimeSeconds() + BlockSeconds;
	}
}

void APortalisMonster::SetState(EState NewState)
{
	State = NewState;
	const double Now = GetWorld()->GetTimeSeconds();
	switch (State)
	{
	case EState::Wait:
		StateUntil = Now + FMath::FRandRange(3.0, 9.0);
		break;
	case EState::Roam:
		RoamGoal = PickRoamPoint();
		StateUntil = Now + 25.0;
		break;
	case EState::Return:
		Unit->Health = Unit->MaxHealth; // wie WoW: zurücklaufen und heilen
		bTaggedByPlayer = false;        // Markierung erlischt
		ProgressPos = GetActorLocation();
		ProgressTime = Now;
		break;
	case EState::Chase:
		ProgressPos = GetActorLocation();
		ProgressTime = Now;
		break;
	case EState::Flee:
		StateUntil = Now + FMath::FRandRange(4.0, 6.0);
		break;
	default:
		break;
	}
}

FVector APortalisMonster::PickRoamPoint() const
{
	const float Angle = FMath::FRand() * 2.f * PI;
	const float Dist = FMath::Sqrt(FMath::FRand()) * Roam;
	return HomeLocation + FVector(FMath::Cos(Angle) * Dist, FMath::Sin(Angle) * Dist, 0.f);
}

bool APortalisMonster::MoveTowards(const FVector& Goal, float Speed, float DeltaSeconds, float StopDistance)
{
	const FVector Pos = GetActorLocation();
	FVector Dir = Goal - Pos;
	Dir.Z = 0.f;
	const float Dist = Dir.Size();
	if (Dist <= StopDistance)
	{
		return true;
	}
	Dir /= Dist;
	if (Unit->IsRooted())
	{
		// festgehalten (Rankengriff): nur zum Ziel drehen
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.f, Dir.Rotation().Yaw, 0.f), DeltaSeconds, 8.f));
		return false;
	}
	if (Unit->IsSlowed())
	{
		Speed *= 0.7f;
	}
	const bool bHunting = State == EState::Chase || State == EState::Return;
	const double Now = GetWorld()->GetTimeSeconds();
	FVector Next = Pos + Dir * FMath::Min(Speed * DeltaSeconds, Dist - StopDistance);
	// Bodenhöhe: Kapselmitte = Boden + halbe Höhe. Nur echte Welt (Gelände, Häuser, Felsen) – keine anderen
	// Monster oder Figuren: sonst hält ein Rudel den Nachbarn für eine hohe Stufe und bleibt stehen (P2-46, Thomas 03.12.)
	FHitResult Ground;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(PortalisMonsterGround), false, this);
	if (Look)
	{
		Q.AddIgnoredActor(Look);
	}
	const FCollisionObjectQueryParams Statics(ECC_TO_BITFIELD(ECC_WorldStatic) | ECC_TO_BITFIELD(ECC_WorldDynamic));
	const float Half = Capsule->GetScaledCapsuleHalfHeight();
	const float MaxRise = (bHunting ? 160.f : 55.f) * FMath::Max(1.f, Type->Scale);   // im Kampf auch über Steine und Stufen
	if (GetWorld()->LineTraceSingleByObjectType(Ground, Next + FVector(0, 0, MaxRise + Half + 20.f), Next - FVector(0, 0, Half + 300.f), Statics, Q))
	{
		// Beim Umherlaufen höchstens eine Stufe hinauf – höher ist eine Wand, Kiste oder ein Zaun
		const float Rise = (Ground.Location.Z + Half + 2.f) - Pos.Z;
		if (Rise > MaxRise)
		{
			if (State == EState::Roam)
			{
				SetState(EState::Wait);   // anderes Ziel suchen
			}
			const FRotator Face(0.f, Dir.Rotation().Yaw, 0.f);
			SetActorRotation(FMath::RInterpTo(GetActorRotation(), Face, DeltaSeconds, 8.f));
			if (!bHunting)
			{
				return false;
			}
			Next = Pos + FVector(-Dir.Y, Dir.X, 0.f) * Speed * DeltaSeconds;   // Verfolgung: seitlich um das Hindernis
		}
		else
		{
			Next.Z = Ground.Location.Z + Half + 2.f;
		}
	}
	FloatOnWater(Next);
	FHitResult Block;
	SetActorLocation(Next, true, &Block);
	if (Block.bBlockingHit && bHunting)
	{
		// an der Wand/am Nachbarn entlang gleiten statt stehen zu bleiben
		const FVector Slide = FVector::VectorPlaneProject(Next - Pos, Block.ImpactNormal.GetSafeNormal2D());
		SetActorLocation(Pos + Slide, true);
	}
	const FRotator Face(0.f, Dir.Rotation().Yaw, 0.f);
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), Face, DeltaSeconds, 8.f));
	if (Block.bBlockingHit && State == EState::Roam)
	{
		SetState(EState::Wait); // gegen eine Wand gelaufen: kurz warten, dann neues Ziel
	}
	// Notlösung ohne Wegesuche: kommt der Verfolger 2 s lang keinen halben Meter voran, geht er ohne Kollision weiter
	if (bHunting)
	{
		if (FVector::Dist2D(GetActorLocation(), ProgressPos) > 50.f || Now - ProgressTime > 10.0)
		{
			ProgressPos = GetActorLocation();
			ProgressTime = Now;
		}
		else if (Now - ProgressTime > 2.0)
		{
			FVector Step = Pos + Dir * FMath::Min(Speed * DeltaSeconds, Dist - StopDistance);
			if (GetWorld()->LineTraceSingleByObjectType(Ground, Step + FVector(0, 0, 400.f), Step - FVector(0, 0, Half + 600.f), Statics, Q))
			{
				Step.Z = Ground.Location.Z + Half + 2.f;
			}
			SetActorLocation(Step, false);
		}
	}
	return false;
}

void APortalisMonster::OnDamage(UPortalisUnitComponent* Target, float Amount, bool bCritical)
{
	if (Target != Unit || State == EState::Dead)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	LastHurtTime = Now;
	bTaggedByPlayer = true;   // wer zuerst trifft, markiert (im Prototyp schlägt nur der Spieler Gegner)
	if (!Unit->IsAlive())
	{
		SetState(EState::Dead);
		StateUntil = Now + 20.0;
		PlayOnce(DeathAnim, 30.f);
		Capsule->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		if (UPortalisCombatSubsystem* C = GetWorld()->GetSubsystem<UPortalisCombatSubsystem>())
		{
			C->OnMonsterKilled(this);
		}
		return;
	}
	if (State == EState::Return)
	{
		return;
	}
	if (Type->bFlee)
	{
		// Scheues Tier: davonlaufen statt kämpfen (jeder Treffer verlängert die Flucht)
		SetState(EState::Flee);
		if (Amount > 0.f && HitAnim && Now >= ActionUntil && FMath::FRand() < 0.5f)
		{
			PlayOnce(HitAnim, 0.5f);
		}
		return;
	}
	if (State != EState::Chase && State != EState::Attack)
	{
		SetState(EState::Chase);
		// Rudel hilft: angreifende Nachbarn derselben Art im Umkreis von 10 m kommen mit
		if (Type->AggroRadius > 0.f)
		{
			for (TActorIterator<APortalisMonster> It(GetWorld()); It; ++It)
			{
				if (*It != this && It->Type == Type && (It->State == EState::Wait || It->State == EState::Roam)
					&& FVector::DistSquared(It->GetActorLocation(), GetActorLocation()) < 1000.f * 1000.f)
				{
					It->LastHurtTime = Now;
					It->SetState(EState::Chase);
				}
			}
		}
	}
	if (Amount > 0.f && HitAnim && Now >= ActionUntil && FMath::FRand() < 0.5f)
	{
		PlayOnce(HitAnim, 0.7f);
	}
}

void APortalisMonster::SetLoot(TArray<FLootEntry>&& Items, int64 Copper)
{
	Loot = MoveTemp(Items);
	LootCopper = Copper;
	if (!HasLoot())
	{
		return;
	}
	// Leiche bleibt mit Beute 2 Minuten liegen; Rechtsklick/F öffnet das Beutefenster (PortalisWindows)
	StateUntil = GetWorld()->GetTimeSeconds() + 120.0;
	Unit->bHostile = false;
	Unit->bInteractable = true;
	if (!LootGlow)
	{
		LootGlow = NewObject<UPointLightComponent>(this);
		LootGlow->SetupAttachment(Capsule);
		LootGlow->SetIntensity(900.f);
		LootGlow->SetAttenuationRadius(220.f);
		LootGlow->SetLightColor(FLinearColor(1.f, 0.78f, 0.3f));
		LootGlow->SetCastShadows(false);
		LootGlow->RegisterComponent();
	}
	LootGlow->SetVisibility(true);
}

void APortalisMonster::LootChanged()
{
	Loot.RemoveAll([](const FLootEntry& E) { return E.Count <= 0; });
	if (Loot.Num() == 0 && LootCopper <= 0)
	{
		Unit->bInteractable = false;
		if (LootGlow) { LootGlow->SetVisibility(false); }
		StateUntil = FMath::Min(StateUntil, GetWorld()->GetTimeSeconds() + 8.0);   // leer: bald verschwinden
	}
}

void APortalisMonster::Respawn()
{
	Loot.Reset();
	LootCopper = 0;
	bTaggedByPlayer = false;
	Unit->bInteractable = false;
	Unit->bHostile = !Type->bFriendly;
	if (LootGlow) { LootGlow->SetVisibility(false); }
	SetActorLocation(HomeLocation);
	Unit->Health = Unit->MaxHealth;
	Unit->StunnedUntil = Unit->SlowedUntil = Unit->RootedUntil = Unit->AttackSlowUntil = 0.0;
	Capsule->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	ActionUntil = 0.0;
	CurrentLoop = nullptr;
	SetState(EState::Wait);
}

void APortalisMonster::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Now = GetWorld()->GetTimeSeconds();
	if (Parts.Num() > 0 && !bSleeping)
	{
		TickParts(DeltaSeconds, Now);   // E67: Teile bewegen (auch im Tod: zerfallen/umkippen)
		// Test -PortalisTierVergleich=teile: stillstehen und zur Kamera schauen (Bild V1_tiervergleich)
		static const bool bPose = FString(FCommandLine::Get()).Contains(TEXT("PortalisTierVergleich=teile"));
		if (bPose)
		{
			SetActorRotation(FRotator(0.f, -90.f, 0.f));
			return;
		}
	}
	APawn* Player = GetPlayerPawn();
	UPortalisCombatSubsystem* Combat = GetWorld()->GetSubsystem<UPortalisCombatSubsystem>();
	UPortalisUnitComponent* PlayerUnit = Combat ? Combat->GetPlayerUnit() : nullptr;
	const bool bPlayerAlive = Player && PlayerUnit && PlayerUnit->IsAlive();
	const float PlayerDist = Player ? FVector::Dist2D(Player->GetActorLocation(), GetActorLocation()) : 1e9f;
	// P2-46: große Gegner (Zollwächter, Felsriesen) kommen wegen ihrer breiten Kapsel nicht auf 2 m heran –
	// Reichweite wächst mit der Körperbreite, sonst schlagen sie nie zu
	const float Reach = FMath::Max(0.f, Capsule->GetScaledCapsuleRadius() - 40.f) + 60.f;

	if (State == EState::Dead)
	{
		if (Now > StateUntil)
		{
			Respawn();
		}
		return;
	}
	// Getroffener Schlag kommt mit kurzer Verzögerung an (passend zur Ausholbewegung)
	if (PendingHitAt > 0.0 && Now >= PendingHitAt)
	{
		PendingHitAt = 0.0;
		if (bPlayerAlive && PlayerDist < 320.f + Reach && !Unit->IsStunned())
		{
			PlayerUnit->ApplyMeleeDamage(FMath::FRandRange(Type->DamageMin, Type->DamageMax) * DamageMult, Unit);   // Blocken/Parieren/Dornen (P2-42)
		}
	}
	// Bildrate (Thomas 02.12.): weit weg (> 90 m) und nicht im Kampf → ruhen: keine Animation, kein Umherlaufen
	const bool bFar = PlayerDist > 9000.f && (State == EState::Wait || State == EState::Roam);
	if (bFar != bSleeping)
	{
		bSleeping = bFar;
		Driver->SetComponentTickEnabled(!bFar);
		if (Look)
		{
			TArray<USkeletalMeshComponent*> Meshes;
			Look->GetComponents(Meshes);
			for (USkeletalMeshComponent* M : Meshes) { M->SetComponentTickEnabled(!bFar); }
		}
	}
	if (bFar)
	{
		return;
	}
	if (Unit->IsStunned() || Now < ActionUntil)
	{
		return;
	}

	// Aggro: angreifende Arten bemerken den Spieler im Umkreis
	if ((State == EState::Wait || State == EState::Roam) && bPlayerAlive && Type->AggroRadius > 0.f && PlayerDist < Type->AggroRadius
		&& FVector::Dist2D(Player->GetActorLocation(), HomeLocation) < Roam + 1500.f)
	{
		SetState(EState::Chase);
	}
	// Leine: zu weit vom Lager oder Spieler tot → zurück
	if ((State == EState::Chase || State == EState::Attack)
		&& (!bPlayerAlive || FVector::Dist2D(GetActorLocation(), HomeLocation) > Roam + 2500.f || (Now - LastHurtTime > 12.0 && PlayerDist > 1500.f)))
	{
		SetState(EState::Return);
	}

	switch (State)
	{
	case EState::Wait:
		PlayLoop(IdleAnim);
		if (Now > StateUntil && CVarRoam.GetValueOnGameThread())
		{
			SetState(EState::Roam);
		}
		break;
	case EState::Roam:
		PlayLoop(WalkAnim);
		if (MoveTowards(RoamGoal, Type->WalkSpeed, DeltaSeconds, 50.f) || Now > StateUntil)
		{
			SetState(EState::Wait);
		}
		break;
	case EState::Chase:
		PlayLoop(RunAnim);
		if (MoveTowards(Player->GetActorLocation(), Type->RunSpeed, DeltaSeconds, 170.f + Reach))
		{
			SetState(EState::Attack);
		}
		break;
	case EState::Attack:
	{
		if (PlayerDist > 260.f + Reach)
		{
			SetState(EState::Chase);
			break;
		}
		PlayLoop(CombatIdleAnim ? CombatIdleAnim.Get() : IdleAnim.Get());   // Kampfhaltung (Wolf knurrt geduckt), sonst ruhig
		const FRotator Face(0.f, (Player->GetActorLocation() - GetActorLocation()).Rotation().Yaw, 0.f);
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), Face, DeltaSeconds, 10.f));
		if (Now >= NextAttack)
		{
			NextAttack = Now + Type->AttackInterval * (Now < Unit->AttackSlowUntil ? 1.25f : 1.f);   // Donnerstampfer: −20 % Angriffstempo
			if (AttackAnims.Num() > 0)
			{
				// Wechselnde Angriffe: zufällig, aber nicht zweimal hintereinander derselbe
				int32 Pick = FMath::RandRange(0, AttackAnims.Num() - 1);
				if (AttackAnims.Num() > 1 && Pick == LastAttack)
				{
					Pick = (Pick + 1) % AttackAnims.Num();
				}
				LastAttack = Pick;
				UAnimSequenceBase* Clip = AttackAnims[Pick];
				// Treffer bei ~45 % der Bewegung (Zuschnappen/Klinge trifft), gesperrt für die Länge der Bewegung
				const float Len = Clip->GetPlayLength();
				PlayOnce(Clip, Len > 0.f ? FMath::Clamp(Len, 0.6f, 2.4f) : 1.0f);
				PendingHitAt = Now + (Len > 0.f ? FMath::Clamp(Len * 0.45f, 0.2f, 1.2f) : 0.45f);
			}
			else
			{
				PlayOnce(AttackAnim, 1.0f);
				PendingHitAt = Now + 0.45;
			}
			Unit->LastCombatTime = Now;
		}
		break;
	}
	case EState::Flee:
	{
		// Scheues Tier: vom Spieler weg rennen; danach stehen bleiben oder (zu weit weg) heimkehren
		PlayLoop(RunAnim);
		FVector Away = Player ? (GetActorLocation() - Player->GetActorLocation()).GetSafeNormal2D() : FVector::ZeroVector;
		if (Away.IsNearlyZero())
		{
			Away = GetActorForwardVector().GetSafeNormal2D();
		}
		MoveTowards(GetActorLocation() + Away * 1000.f, Type->RunSpeed, DeltaSeconds, 10.f);
		if (Now > StateUntil)
		{
			SetState(FVector::Dist2D(GetActorLocation(), HomeLocation) > Roam + 2500.f ? EState::Return : EState::Wait);
		}
		break;
	}
	case EState::Return:
		PlayLoop(RunAnim);
		Unit->Health = Unit->MaxHealth;
		if (MoveTowards(HomeLocation, Type->RunSpeed * 1.2f, DeltaSeconds, 80.f))
		{
			SetState(EState::Wait);
		}
		break;
	default:
		break;
	}
}

#undef LOCTEXT_NAMESPACE
