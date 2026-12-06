#include "PortalisCombat.h"
#include "PortalisElementWeapon.h"
#include "PortalisCharacters.h"
#include "PortalisCharacterSelect.h"
#include "PortalisQuests.h"
#include "PortalisLog.h"
#include "PortalisOnline.h"
#include "PortalisUnit.h"
#include "PortalisMonster.h"
#include "PortalisSettingsMenu.h"
#include "PortalisHUD.h"
#include "PortalisInventory.h"
#include "PortalisWindows.h"

#include "DefaultMovementSet/InstantMovementEffects/BasicInstantMovementEffects.h"
#include "Brushes/SlateDynamicImageBrush.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Materials/MaterialInterface.h"
#include "EngineUtils.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "MoverComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/UObjectIterator.h"

#define LOCTEXT_NAMESPACE "PortalisCombat"

namespace
{
	TAutoConsoleVariable<FString> CVarWeaponRot(TEXT("portalis.WaffeDrehung"), TEXT("0,0,90"), TEXT("Test: Drehung des Schwerts in der Hand (Pitch,Yaw,Roll)"));
	// Außerhalb des Kampfes steckt das Schwert auf dem Rücken, damit es beim Laufen nicht durch die Beine geht.
	TAutoConsoleVariable<FString> CVarWeaponBack(TEXT("portalis.WaffeRuecken"), TEXT("-18 8 12 18"),
		TEXT("Griff des Schwerts auf dem Rücken: vor, rechts, hoch (cm, von der oberen Wirbelsäule aus, in Blickrichtung der Figur) und Neigung der Klinge in Grad"));
	TAutoConsoleVariable<float> CVarWeaponHolster(TEXT("portalis.WaffeWegstecken"), 4.f,
		TEXT("Sekunden nach dem letzten Schlag, bis das Schwert auf den Rücken kommt (0 = immer in der Hand)"));
	float GLastWeaponUse = -1000.f;

	/** Schwerthieb-Montage aus schwert_animationen_bauen.py (UE4-Hiebe auf das UEFN-Skelett umgerechnet). */
	FString SwordMontage(const TCHAR* Name)
	{
		return FString::Printf(TEXT("/Game/Portalis/Animationen/Schwert/AM_%s.AM_%s"), Name, Name);
	}

	/** Spielt an einem Körper dieser Figur gerade eine Montage? (P2-47: Geste nur, wenn die Fähigkeit selbst keine hat) */
	bool IsMontagePlaying(const AActor* Actor)
	{
		TArray<USkeletalMeshComponent*> Meshes;
		Actor->GetComponents(Meshes);
		for (USkeletalMeshComponent* M : Meshes)
		{
			if (UAnimInstance* Anim = M->GetAnimInstance(); Anim && Anim->IsAnyMontagePlaying())
			{
				return true;
			}
		}
		return false;
	}

	// Test: Schwerthieb an einer Stelle anhalten, um Haltung und Bewegung von der Seite zu prüfen (Tour 36_hieb_*)
	FAutoConsoleCommandWithWorldAndArgs CmdPose(TEXT("portalis.Hiebpose"),
		TEXT("portalis.Hiebpose <Hieb_Seite|Hieb_Hoch|…> <Anteil 0–1>: Hieb abspielen und an dieser Stelle anhalten; ohne Angabe weiterlaufen lassen"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
			const APawn* P = PC ? PC->GetPawn() : nullptr;
			if (!P)
			{
				return;
			}
			TArray<USkeletalMeshComponent*> Meshes;
			P->GetComponents(Meshes);
			UAnimMontage* M = Args.Num() > 0 ? LoadObject<UAnimMontage>(nullptr, *SwordMontage(*Args[0])) : nullptr;
			for (USkeletalMeshComponent* Mesh : Meshes)
			{
				UAnimInstance* A = Mesh->GetAnimInstance();
				if (!A)
				{
					continue;   // die Bewegung kommt von der (unsichtbaren) Steuerfigur, die sichtbare folgt ihr
				}
				if (!M)
				{
					A->Montage_Resume(nullptr);
					continue;
				}
				if (A->Montage_Play(M, 1.f) > 0.f)
				{
					A->Montage_SetPosition(M, M->GetPlayLength() * FMath::Clamp(Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.5f, 0.f, 0.99f));
					A->Montage_Pause(M);
					UE_LOG(LogPortalis, Display, TEXT("[Schwert] Pose %s bei %s an %s"), *Args[0], Args.Num() > 1 ? *Args[1] : TEXT("0.5"), *Mesh->GetName());
				}
			}
		}));

	FName WeaponHandSocket(const USkeletalMeshComponent* Body)
	{
		return Body->DoesSocketExist(TEXT("weapon_r")) ? FName(TEXT("weapon_r")) : FName(TEXT("hand_r"));
	}

	FName WeaponBackBone(const USkeletalMeshComponent* Body)
	{
		for (const TCHAR* Name : {TEXT("spine_05"), TEXT("spine_04"), TEXT("spine_03"), TEXT("spine_02")})
		{
			if (Body->DoesSocketExist(Name))
			{
				return Name;
			}
		}
		return NAME_None;
	}

	/** Schwert auf dem Rücken: senkrecht, Griff oben über der rechten Schulter, Klinge leicht schräg nach unten links,
	 *  flach am Rücken. Die Achsen des Modells (Klinge = längste Seite, flache Seite = dünnste) werden aus den Maßen ermittelt,
	 *  daher funktioniert das auch mit anderen Schwertmodellen. */
	void PlaceWeaponOnBack(UStaticMeshComponent* W, const USkeletalMeshComponent* Body, FName Bone)
	{
		const AActor* Owner = W->GetOwner();
		const UStaticMesh* Mesh = W->GetStaticMesh();
		if (!Owner || !Mesh)
		{
			return;
		}
		TArray<FString> V;   // Komma oder Leerzeichen (über -ExecCmds nur Leerzeichen, dort trennt das Komma Befehle)
		CVarWeaponBack.GetValueOnGameThread().Replace(TEXT(","), TEXT(" ")).ParseIntoArrayWS(V);
		float F[4] = {-18, 8, 12, 18};
		for (int32 i = 0; i < 4 && i < V.Num(); ++i)
		{
			F[i] = FCString::Atof(*V[i]);
		}
		const FVector Fwd = Owner->GetActorForwardVector(), Right = Owner->GetActorRightVector(), Up = Owner->GetActorUpVector();

		const FBox Box = Mesh->GetBoundingBox();
		const FVector Size = Box.GetSize(), Center = Box.GetCenter();
		int32 Long = 0, Thin = 0;
		for (int32 i = 1; i < 3; ++i)
		{
			Long = Size[i] > Size[Long] ? i : Long;
			Thin = Size[i] < Size[Thin] ? i : Thin;
		}
		if (Thin == Long)
		{
			Thin = (Long + 1) % 3;
		}
		// Die Klinge zeigt vom Drehpunkt (Griff) zur Mitte des Modells
		const float BladeSign = Center[Long] >= 0.f ? 1.f : -1.f;
		const float Tilt = FMath::DegreesToRadians(F[3]);
		const FVector BladeDir = (-Up * FMath::Cos(Tilt) - Right * FMath::Sin(Tilt)).GetSafeNormal();
		FVector Axis[3];
		Axis[Long] = BladeDir * BladeSign;
		Axis[Thin] = (Fwd - FVector::DotProduct(Fwd, BladeDir) * BladeDir).GetSafeNormal();
		const int32 Third = 3 - Long - Thin;
		Axis[Third] = FVector::CrossProduct(Axis[(Third + 1) % 3], Axis[(Third + 2) % 3]);
		const FRotator Rot = FMatrix(Axis[0], Axis[1], Axis[2], FVector::ZeroVector).Rotator();

		const FVector Anchor = Body->GetSocketLocation(Bone);
		W->SetWorldLocationAndRotation(Anchor + Fwd * F[0] + Right * F[1] + Up * F[2], Rot);
	}
	TAutoConsoleVariable<bool> CVarMonsters(TEXT("portalis.Monster"), true, TEXT("Monsterlager vor dem Dorf aufstellen"));

	FAutoConsoleCommandWithWorldAndArgs CmdCamp(
		TEXT("portalis.ZuMonstern"), TEXT("Zum Monsterlager 1–4 springen (Test)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UPortalisCombatSubsystem* S = World ? World->GetSubsystem<UPortalisCombatSubsystem>() : nullptr)
			{
				S->GoToCamp(Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 1, 4) - 1 : 0);
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs CmdXp(
		TEXT("portalis.EP"), TEXT("Test: Erfahrung gutschreiben"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UPortalisCombatSubsystem* S = World ? World->GetSubsystem<UPortalisCombatSubsystem>() : nullptr)
			{
				S->GrantXp(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 100);
			}
		}));

	TAutoConsoleVariable<bool> CVarDummies(TEXT("portalis.Uebungspuppen"), false, TEXT("Übungspuppen und Banditen vor dem Spieler aufstellen (Thomas 01.12.: nicht in der Stadt – nur für Tests und die Tour)"));
	const TCHAR* BarSection = TEXT("Portalis.Leiste");
	// Effekte schon beim Start laden, damit sie beim ersten Einsatz sofort fertig sind
	const TCHAR* PreloadEffects[] = {
		TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Slash.NS_Free_Magic_Slash"),
		TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1.NS_Free_Magic_Hit1"),
		TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit2.NS_Free_Magic_Hit2"),
		TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Attack_Line.NS_Free_Magic_Attack_Line"),
		TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Area2.NS_Free_Magic_Area2"),
		TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle1.NS_Free_Magic_Circle1"),
		TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Buff.NS_Free_Magic_Buff"),
	};
	constexpr double GlobalCooldown = 1.0;
	constexpr float ChargeSpeed = 2500.f;   // 25 m/s

	const FKey SlotKeys[UPortalisCombatSubsystem::NumSlots] = {
		EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five,
		EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine, EKeys::Zero};

	FAutoConsoleCommandWithWorldAndArgs CmdUse(
		TEXT("portalis.Taste"), TEXT("Aktionsleiste: Platz 1–10 benutzen"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UPortalisCombatSubsystem* S = World ? World->GetSubsystem<UPortalisCombatSubsystem>() : nullptr)
			{
				S->UseSlot(Args.Num() > 0 ? FCString::Atoi(*Args[0]) - 1 : 0);
			}
		}));

	FAutoConsoleCommandWithWorld CmdTab(
		TEXT("portalis.NaechsterGegner"), TEXT("Nächsten Gegner anvisieren (wie Tab)"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (UPortalisCombatSubsystem* S = World ? World->GetSubsystem<UPortalisCombatSubsystem>() : nullptr)
			{
				S->TargetNearestEnemy();
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs CmdTeleport(
		TEXT("portalis.Teleport"), TEXT("Test: Spieler an x y (Meter) setzen"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UPortalisCombatSubsystem* S = World ? World->GetSubsystem<UPortalisCombatSubsystem>() : nullptr;
			if (S && Args.Num() >= 2)
			{
				S->TeleportToMeters(FCString::Atof(*Args[0]), FCString::Atof(*Args[1]));
			}
		}));

	FAutoConsoleCommandWithWorld CmdTalk(
		TEXT("portalis.Ansprechen"), TEXT("Test: nächsten NPC ansprechen (wie Rechtsklick)"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (UPortalisCombatSubsystem* S = World ? World->GetSubsystem<UPortalisCombatSubsystem>() : nullptr)
			{
				S->TalkToNearest();
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs CmdWut(
		TEXT("portalis.Wut"), TEXT("Test: Wut des Spielers setzen (0-100)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UPortalisCombatSubsystem* S = World ? World->GetSubsystem<UPortalisCombatSubsystem>() : nullptr;
			if (UPortalisUnitComponent* P = S ? S->GetPlayerUnit() : nullptr)
			{
				P->Resource = FMath::Clamp(Args.Num() > 0 ? FCString::Atof(*Args[0]) : 100.f, 0.f, P->MaxResource);
			}
		}));

	double Now(const UObject* O) { return O->GetWorld() ? O->GetWorld()->GetTimeSeconds() : 0.0; }
}

bool UPortalisCombatSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && !PortalisCharacters::IsMenuWorld(World) && Super::ShouldCreateSubsystem(Outer);
}

TStatId UPortalisCombatSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UPortalisCombatSubsystem, STATGROUP_Tickables);
}

void UPortalisCombatSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ApplyPlayerFigure();
	// Mehrspieler (E69): lief für das Gebiet kein Zonenserver, sagen, dass man allein spielt
	const FText TravelNote = PortalisOnline::TakeTravelNote();
	if (!TravelNote.IsEmpty())
	{
		Banner(TravelNote);
	}
	LoadAbilities();
	LoadBar();
	LoadProgression();
	for (const TCHAR* Path : PreloadEffects)
	{
		if (UNiagaraSystem* Sys = LoadObject<UNiagaraSystem>(nullptr, Path))
		{
			Preloaded.Add(Sys);
		}
	}
}

// Spielfigur: nutzt die Figurenauswahl des Game Animation Sample (DDCvar.VisualOverride, Liste in GM_Sandbox).
// Einstellung in GameUserSettings.ini [Portalis.Spieler] Figur=…, Standard Echo (Heldin). Ändern: portalis.Figur <Name>
namespace
{
	const TCHAR* const FigureNames[] = {TEXT("Echo"), TEXT("Twinblast"), TEXT("Kellan"), TEXT("Manny"), TEXT("Quinn"), TEXT("UE4")};

	int32 FigureIndex(const FString& Name)
	{
		if (Name.Equals(TEXT("Ezhari"), ESearchCase::IgnoreCase))
		{
			return 4; // Feuergestalt: Grundkörper Quinn, Aussehen kommt aus PortalisFireForm.cpp
		}
		for (int32 i = 0; i < UE_ARRAY_COUNT(FigureNames); ++i)
		{
			if (Name.Equals(FigureNames[i], ESearchCase::IgnoreCase))
			{
				return i;
			}
		}
		return -1; // Puppe
	}

	void SetFigureCVar(int32 Index)
	{
		if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("DDCvar.VisualOverride")))
		{
			V->Set(Index, ECVF_SetByCode);
		}
	}

	FAutoConsoleCommand CmdFigur(TEXT("portalis.Figur"), TEXT("Spielfigur wählen: Echo, Ezhari (Feuervolk), Twinblast, Kellan, Manny, Quinn, UE4 oder Puppe (gilt ab dem nächsten Start sicher)"),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
		{
			const FString Name = Args.Num() > 0 ? Args[0] : TEXT("Echo");
			GConfig->SetString(*PortalisCharacters::Section(), TEXT("Figur"), *Name, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
			SetFigureCVar(FigureIndex(Name));
		}));
}

void UPortalisCombatSubsystem::ApplyPlayerFigure()
{
	// Figur des gewählten Charakters (Charakterauswahl); portalis.Figur kann sie je Charakter überschreiben
	FString Name = PortalisCharacters::Active().Figure;
	GConfig->GetString(*PortalisCharacters::Section(), TEXT("Figur"), Name, GGameUserSettingsIni);
	// Immer eine bekleidete Gestalt (Thomas, 05.12.: Rüstung sehen): die nackten Grundpuppen Quinn/Manny/UE4/Ezhari → Echo bzw. Twinblast.
	// Die Volkshaut kommt danach nur auf die nackte Haut (PortalisFireForm.cpp).
	const int32 Index = FigureIndex(Name);
	if (Index != 0 && Index != 1 && Index != 2)
	{
		Name = PortalisCharacters::Active().bFemale ? TEXT("Echo") : TEXT("Twinblast");
	}
	SetFigureCVar(FigureIndex(Name));
	bFireForm = true;   // Volksgestalt für alle Völker (PortalisFireForm.cpp): Haut, Leuchten, Größe aus der Charaktererstellung
	UE_LOG(LogPortalis, Display, TEXT("[Figur] %s (%d)"), *Name, FigureIndex(Name));
}

namespace
{
	/**
	 * Leiste je Skillung (SKILLUNGEN-FAEHIGKEITEN.md, E65; Thomas, 01.12.: „Skill-Icons für die verschiedenen Klassen einbauen –
	 * ich hatte als Heiler die DD-Sachen drin“): 1–4 Angriff/Heilung, 5–6 Abwehr, 7–8 Macht, 9 Werkzeug, 0 Volksfähigkeit.
	 */
	const TCHAR* SpecBar(FName Spec)
	{
		if (Spec == TEXT("tank")) { return TEXT("felsenhieb,schildschlag,donnerstampfer,rache,schildblock,letztes-bollwerk,steinhaut,schlachtruf,ansturm"); }
		if (Spec == TEXT("fernkampf")) { return TEXT("lichtschlag,splitterwort,lichtlanze,strahl-des-urteils,kristallbarriere,steinschwere,sternenzorn,fokus,lichtschritt"); }
		if (Spec == TEXT("heiler")) { return TEXT("linderndes-licht,rasches-licht,erneuerung,heilkreis,lichtschild,laeuterung,lichtflut,segen-des-steins,lichtschlag"); }
		return TEXT("felsenhieb,toedlicher-stoss,wirbelwind,hinrichten,klingenwall,zweiter-atem,schlachtrausch,kampfeswut,ansturm");
	}

	const TCHAR* PeopleSkill(FName People)
	{
		if (People == TEXT("ezhari")) { return TEXT("glut-der-ahnen"); }
		if (People == TEXT("rhimen")) { return TEXT("windsprung"); }
		if (People == TEXT("velthari")) { return TEXT("rankengriff"); }
		if (People == TEXT("nerai")) { return TEXT("gezeitenwelle"); }
		return TEXT("standhaft");
	}

	/** Neue Fähigkeiten ohne Datei in content-data/abilities (noch): Name und Wirkung aus SKILLUNGEN-FAEHIGKEITEN.md. */
	struct FNewAbility { const TCHAR* Id; const TCHAR* Name; const TCHAR* Effect; float Cooldown; };
	const FNewAbility NewAbilities[] = {
		{ TEXT("steinhaut"), TEXT("Steinhaut"), TEXT("10 s: −15 % erlittener Schaden, Schildschlag und Rache +30 % Schaden."), 60.f },
		{ TEXT("klingenwall"), TEXT("Klingenwall"), TEXT("6 s: 50 % Parieren, −20 % erlittener Schaden."), 90.f },
		{ TEXT("kampfeswut"), TEXT("Kampfeswut"), TEXT("Die nächsten 3 Angriffe sind sicher kritisch."), 45.f },
		{ TEXT("heilkreis"), TEXT("Heilkreis"), TEXT("Kreis 8 m am Boden, 8 s: jeder darin wird geheilt."), 10.f },
		{ TEXT("lichtflut"), TEXT("Lichtflut"), TEXT("15 s: Heilungen +25 %, Kosten −25 %."), 120.f },
		{ TEXT("kristallbarriere"), TEXT("Kristallbarriere"), TEXT("Fängt Schaden ab (nur selbst)."), 20.f },
		{ TEXT("fokus"), TEXT("Fokus"), TEXT("Nächster Zauber sofort und +30 %."), 45.f },
		{ TEXT("standhaft"), TEXT("Standhaft"), TEXT("Löst Betäubung und Verlangsamung, 4 s nicht umzuwerfen."), 120.f },
		{ TEXT("glut-der-ahnen"), TEXT("Glut der Ahnen"), TEXT("8 s glühende Haut: Nahkampf-Angreifer erleiden Feuerschaden."), 120.f },
		{ TEXT("windsprung"), TEXT("Windsprung"), TEXT("Sprung 12 m nach vorn, kein Fallschaden."), 120.f },
		{ TEXT("rankengriff"), TEXT("Rankengriff"), TEXT("Gegner in 6 m werden 2 s festgehalten."), 120.f },
		{ TEXT("gezeitenwelle"), TEXT("Gezeitenwelle"), TEXT("Welle stößt Gegner 5 m zurück und löscht Feuer."), 120.f },
	};
}

void UPortalisCombatSubsystem::LoadAbilities()
{
	// Alle Fähigkeiten der aktiven Skillung + Werkzeug + Volksfähigkeit (+ die alten Krieger-Fähigkeiten für gespeicherte Leisten)
	const FPortalisCharacterDef& Char = PortalisCharacters::Active();
	TArray<FString> Ids;
	FString(SpecBar(Char.ClassId)).ParseIntoArray(Ids, TEXT(","));
	Ids.Add(PeopleSkill(Char.PeopleId));
	for (const TCHAR* Old : { TEXT("felsenhieb"), TEXT("ansturm"), TEXT("erdstoss"), TEXT("lichtschlag"), TEXT("splitterwort"), TEXT("lichtlanze"), TEXT("strahl-des-urteils") })
	{
		Ids.AddUnique(Old);
	}
	const bool bFire = Char.ClassId == TEXT("fernkampf");
	const FString Dir = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../content-data/abilities"));
	for (const FString& Id : Ids)
	{
		FPortalisAbility A;
		A.Id = FName(*Id);
		A.Name = FText::FromString(Id);
		A.Glyph = TEXT("◆");
		FString Json;
		if (FFileHelper::LoadFileToString(Json, *(Dir / Id + TEXT(".json"))))
		{
			TSharedPtr<FJsonObject> Obj;
			if (FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Obj) && Obj.IsValid())
			{
				A.Name = FText::FromString(Obj->GetStringField(TEXT("name")));
				A.Description = FText::FromString(Obj->GetStringField(TEXT("description")));
				A.Effects = FText::FromString(Obj->GetStringField(TEXT("effects")));
				A.Cooldown = Obj->GetNumberField(TEXT("cooldown"));
				const TSharedPtr<FJsonObject>* Cost;
				if (Obj->TryGetObjectField(TEXT("cost"), Cost))
				{
					A.Cost = (*Cost)->GetNumberField(TEXT("amount"));
				}
			}
		}
		else
		{
			bool bFound = false;
			for (const FNewAbility& N : NewAbilities)
			{
				if (Id == N.Id)
				{
					A.Name = FText::FromString(N.Name);
					A.Effects = FText::FromString(N.Effect);
					A.Cooldown = N.Cooldown;
					bFound = true;
				}
			}
			if (!bFound)
			{
				UE_LOG(LogPortalis, Warning, TEXT("Fähigkeit %s: Datei fehlt in %s"), *Id, *Dir);
			}
		}
		// Symbolbild (tools/assets/faehigkeit_symbole_malen.py): Slate lädt die Datei beim ersten Zeichnen
		// (ein normaler FSlateImageBrush würde nur geladen, wenn er beim Start in einem Style registriert ist → sonst weiße Fläche)
		const FString IconPath = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Slate/Icons") / Id + TEXT(".png"));
		if (FPaths::FileExists(IconPath))
		{
			A.Icon = MakeShared<FSlateDynamicImageBrush>(FName(*IconPath), FVector2D(128.f, 128.f));
		}
		if (bFire && A.Id == TEXT("splitterwort"))
		{
			A.Name = NSLOCTEXT("PortalisCombat", "Glutwort", "Glutwort");   // Feuer-Fassung (KLASSEN.md)
		}
		Abilities.Add(A.Id, A);
	}
}

void UPortalisCombatSubsystem::LoadBar()
{
	// Leiste je Charakter UND Skillung (Leiste_<skillung>); beim Wechsel der Skillung kommt deren eigene Leiste
	const FPortalisCharacterDef& Char = PortalisCharacters::Active();
	const FString CharSection = PortalisCharacters::Section();
	const FString Key = TEXT("Leiste_") + Char.ClassId.ToString();
	FString Saved;
	TArray<FString> Ids;
	if (GConfig->GetString(*CharSection, *Key, Saved, GGameUserSettingsIni) && !Saved.IsEmpty())
	{
		Saved.ParseIntoArray(Ids, TEXT(","), false);
	}
	else
	{
		FString(SpecBar(Char.ClassId)).ParseIntoArray(Ids, TEXT(","), false);
		while (Ids.Num() < NumSlots - 1) { Ids.Add(FString()); }
		Ids.SetNum(NumSlots - 1);
		Ids.Add(PeopleSkill(Char.PeopleId));
		GConfig->SetString(*CharSection, *Key, *FString::Join(Ids, TEXT(",")), GGameUserSettingsIni);
	}
	for (int32 i = 0; i < NumSlots; ++i)
	{
		Bar[i] = i < Ids.Num() && !Ids[i].IsEmpty() ? FName(*Ids[i]) : NAME_None;
	}
}

void UPortalisCombatSubsystem::SwapSlots(int32 A, int32 B)
{
	// Thomas 06.12.: Fähigkeiten in der Leiste per Ziehen umsortieren – zwei Plätze tauschen und speichern
	if (A == B || A < 0 || B < 0 || A >= NumSlots || B >= NumSlots)
	{
		return;
	}
	Swap(Bar[A], Bar[B]);
	TArray<FString> Ids;
	for (int32 i = 0; i < NumSlots; ++i)
	{
		Ids.Add(Bar[i].IsNone() ? FString() : Bar[i].ToString());
	}
	const FPortalisCharacterDef& Char = PortalisCharacters::Active();
	GConfig->SetString(*PortalisCharacters::Section(), *(TEXT("Leiste_") + Char.ClassId.ToString()), *FString::Join(Ids, TEXT(",")), GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

FText UPortalisCombatSubsystem::GetSlotKeyLabel(int32 Slot)
{
	return FText::AsNumber((Slot + 1) % 10);
}

const FPortalisAbility* UPortalisCombatSubsystem::GetSlotAbility(int32 Slot) const
{
	return Slot >= 0 && Slot < NumSlots && !Bar[Slot].IsNone() ? Abilities.Find(Bar[Slot]) : nullptr;
}

float UPortalisCombatSubsystem::GetCooldownRemaining(int32 Slot) const
{
	const FPortalisAbility* A = GetSlotAbility(Slot);
	if (!A)
	{
		return 0.f;
	}
	const double* Ready = ReadyAt.Find(A->Id);
	const double T = Now(this);
	return FMath::Max(0.0, FMath::Max(Ready ? *Ready : 0.0, GlobalReadyAt) - T);
}

float UPortalisCombatSubsystem::GetCooldownFraction(int32 Slot) const
{
	const FPortalisAbility* A = GetSlotAbility(Slot);
	const float Remaining = GetCooldownRemaining(Slot);
	if (!A || Remaining <= 0.f)
	{
		return 0.f;
	}
	const double* Ready = ReadyAt.Find(A->Id);
	const bool bOwn = Ready && *Ready > GlobalReadyAt;
	return FMath::Clamp(Remaining / (bOwn ? FMath::Max(A->Cooldown, 0.01f) : GlobalCooldown), 0.f, 1.f);
}

bool UPortalisCombatSubsystem::IsSlotUsable(int32 Slot) const
{
	const FPortalisAbility* A = GetSlotAbility(Slot);
	const UPortalisUnitComponent* P = PlayerUnit.Get();
	return A && P && P->Resource >= A->Cost;
}

float UPortalisCombatSubsystem::GetErrorAlpha() const
{
	const double Age = Now(this) - ErrorTime;
	return Age < 1.5 ? 1.f : FMath::Clamp(1.f - float(Age - 1.5) / 0.6f, 0.f, 1.f);
}

void UPortalisCombatSubsystem::Error(const FText& Text)
{
	ErrorText = Text;
	ErrorTime = Now(this);
}

void UPortalisCombatSubsystem::SetTarget(UPortalisUnitComponent* NewTarget)
{
	if (NewTarget == PlayerUnit.Get())
	{
		NewTarget = nullptr; // sich selbst anvisieren kommt später (Heiler)
	}
	Target = NewTarget;
}

bool UPortalisCombatSubsystem::TargetNearestEnemy()
{
	const UPortalisUnitComponent* P = PlayerUnit.Get();
	const AActor* Me = P ? P->GetOwner() : nullptr;
	if (!Me)
	{
		return false;
	}
	// Wie WoW: Gegner vor der Kamera zuerst, bei erneutem Tab der nächste
	const FVector Forward = Me->GetActorForwardVector();
	TArray<TPair<float, UPortalisUnitComponent*>> Candidates;
	for (TObjectIterator<UPortalisUnitComponent> It; It; ++It)
	{
		UPortalisUnitComponent* U = *It;
		if (U->GetWorld() != GetWorld() || !U->bHostile || !U->IsAlive() || !U->GetOwner())
		{
			continue;
		}
		const FVector To = U->GetOwner()->GetActorLocation() - Me->GetActorLocation();
		const float Dist = To.Size();
		if (Dist > 4000.f)
		{
			continue;
		}
		const float Facing = FVector::DotProduct(To.GetSafeNormal2D(), Forward);
		Candidates.Add({Dist * (Facing > 0.3f ? 1.f : 3.f), U});
	}
	if (Candidates.IsEmpty())
	{
		Error(LOCTEXT("KeinGegner", "Kein Gegner in der Nähe"));
		return false;
	}
	Candidates.Sort([](const auto& A, const auto& B) { return A.Key < B.Key; });
	int32 Index = 0;
	for (int32 i = 0; i < Candidates.Num(); ++i)
	{
		if (Candidates[i].Value == Target.Get())
		{
			Index = (i + 1) % Candidates.Num();
			break;
		}
	}
	SetTarget(Candidates[Index].Value);
	return true;
}

void UPortalisCombatSubsystem::EnsurePlayerUnit(APawn* Pawn)
{
	if (PlayerUnit.IsValid() && PlayerUnit->GetOwner() == Pawn)
	{
		return;
	}
	bCaster = PortalisCharacters::Active().ClassId == TEXT("fernkampf") || PortalisCharacters::Active().ClassId == TEXT("heiler");   // Heiler: Mana
	UPortalisUnitComponent* U = UPortalisUnitComponent::Find(Pawn);
	if (!U)
	{
		U = NewObject<UPortalisUnitComponent>(Pawn, TEXT("PortalisEinheit"));
		const FPortalisCharacterDef& Char = PortalisCharacters::Active();
		U->DisplayName = Char.Name;
		U->Level = PlayerLevel;
		U->MaxHealth = U->Health = 100.f + 20.f * PlayerLevel;
		U->ResourceName = bCaster ? LOCTEXT("Mana", "Mana") : LOCTEXT("Wut", "Wut");
		U->ResourceColor = bCaster ? FLinearColor(0.15f, 0.35f, 0.9f) : U->ResourceColor;
		U->MaxResource = 100.f;
		U->Resource = bCaster ? 100.f : 0.f;
		U->bResourceRegenerates = bCaster;
		U->HeightCm = 180.f;
		U->RegisterComponent();
	}
	PlayerUnit = U;
	PlayerStart = Pawn->GetActorLocation();
	ApplyLevelStats();
	if (!bCaster)
	{
		EquipWeapon(Pawn);   // Glutrufer kämpfen ohne Schwert, mit Feuer aus den Händen
	}
}

void UPortalisCombatSubsystem::EquipWeapon(APawn* Pawn)
{
	if (Weapon.IsValid() && Weapon->GetOwner() == Pawn)
	{
		return;
	}
	UStaticMesh* Sword = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/FreeMeleeWeaps/Static_Meshes/SM_Sword.SM_Sword"));
	USkeletalMeshComponent* Body = nullptr;
	TArray<USkeletalMeshComponent*> Meshes;
	Pawn->GetComponents(Meshes);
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
	if (!Sword || !Body)
	{
		UE_LOG(LogPortalis, Warning, TEXT("Waffe: %s"), !Sword ? TEXT("SM_Sword fehlt") : TEXT("keine Hand gefunden"));
		return;
	}
	UStaticMeshComponent* W = NewObject<UStaticMeshComponent>(Pawn, TEXT("PortalisSchwert"));
	W->SetStaticMesh(Sword);
	W->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	W->SetupAttachment(Body, WeaponHandSocket(Body));
	W->RegisterComponent();
	Weapon = W;
	PortalisElementWeapon::Apply(W, PortalisCharacters::Active().PeopleId);   // Element-Aussehen je Volk (E71)
	UE_LOG(LogPortalis, Display, TEXT("Schwert an %s (%s)"), *Body->GetName(), *W->GetAttachSocketName().ToString());
}

float UPortalisCombatSubsystem::PlayMontage(AActor* Actor, const TCHAR* Path, float Rate)
{
	UAnimMontage* Montage = LoadObject<UAnimMontage>(nullptr, Path);
	if (!Actor || !Montage)
	{
		UE_LOG(LogPortalis, Warning, TEXT("Animation fehlt: %s"), Path);
		return 0.f;
	}
	TArray<USkeletalMeshComponent*> Meshes;
	Actor->GetComponents(Meshes);
	for (USkeletalMeshComponent* M : Meshes)
	{
		if (UAnimInstance* Anim = M->GetAnimInstance())
		{
			const float Len = Anim->Montage_Play(Montage, Rate);
			if (Len > 0.f)
			{
				return Len;
			}
		}
	}
	return 0.f;
}

void UPortalisCombatSubsystem::SpawnDummies(APawn* Pawn)
{
	bDummiesSpawned = true;
	if (!CVarDummies.GetValueOnGameThread() && !FParse::Param(FCommandLine::Get(), TEXT("PortalisTour")))
	{
		return;
	}
	// Drei Puppen nah (Felsenhieb, Erdstoß), eine weiter weg (Ansturm braucht 8–25 m)
	const FVector Base = Pawn->GetActorLocation();
	const FRotator Yaw(0.f, Pawn->GetActorRotation().Yaw, 0.f);
	const FVector Offsets[] = {FVector(330, -220, 0), FVector(360, 220, 0), FVector(320, 0, 0), FVector(1500, 300, 0)};
	for (const FVector& O : Offsets)
	{
		FVector L = Base + Yaw.RotateVector(O);
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByChannel(Hit, L + FVector(0, 0, 1500), L - FVector(0, 0, 3000), ECC_WorldStatic))
		{
			L = Hit.Location;
		}
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		// Mitte und ferne Stelle: Banditen (Menschen), die beiden seitlichen: Übungspuppen
		const bool bHuman = O.Y == 0.f || O.X > 1000.f;
		if (bHuman)
		{
			GetWorld()->SpawnActor<APortalisHumanEnemy>(L + FVector(0, 0, 92.f), FRotator(0.f, Yaw.Yaw + 180.f, 0.f), Params);
		}
		else
		{
			GetWorld()->SpawnActor<APortalisTrainingDummy>(L + FVector(0, 0, 80.f), FRotator(0.f, Yaw.Yaw + 180.f, 0.f), Params);
		}
	}
	UE_LOG(LogPortalis, Display, TEXT("Übungspuppen aufgestellt"));
}

void UPortalisCombatSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer || !World->HasBegunPlay())
	{
		return;
	}
	APlayerController* PC = World->GetFirstPlayerController();
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (!PC || !Pawn || !PC->IsLocalController())
	{
		return;
	}
	EnsurePlayerUnit(Pawn);
	UpdateFireForm(Pawn);
	// Blickziel nach dem Angriff wieder freigeben (beim Zaubern so lange der Zauber läuft)
	if (FaceLock.IsValid() && Now(this) > FaceLockUntil && !bCasting)
	{
		SetFaceLock(nullptr);
	}
	if (!World->GetMapName().Contains(TEXT("Falkenrast")))
	{
		// Übungspuppen und Monsterlager gibt es bisher nur in Falkenrast (Koordinaten des Dorfs)
		bDummiesSpawned = bMonstersSpawned = true;
	}
	if (!bDummiesSpawned)
	{
		SpawnDummies(Pawn);
	}
	if (!bMonstersSpawned)
	{
		SpawnMonsters();
	}
	UpdatePlayerLife(DeltaTime);
	UpdateHazards(Pawn, DeltaTime);
	if (Target.IsValid() && (!Target->IsAlive() || !Target->GetOwner()))
	{
		Target = nullptr;
	}
	UpdateCharge(DeltaTime);
	UpdateFireCombat(DeltaTime);
	UpdateHealing(DeltaTime);
	UpdateSpecCombat(DeltaTime);
	UpdateElementFx(DeltaTime);
	UpdateSelectionRing();
	if (UStaticMeshComponent* W = Weapon.Get())
	{
		// Ruhe: Klinge nach vorn (Haltung aus portalis.WaffeDrehung); beim Schlag in Stoßrichtung drehen
		TArray<FString> R;
		CVarWeaponRot.GetValueOnGameThread().Replace(TEXT(","), TEXT(" ")).ParseIntoArrayWS(R);   // Kommas oder Leerzeichen (ExecCmds trennt an Kommas)
		const FRotator Idle = R.Num() == 3 ? FRotator(FCString::Atof(*R[0]), FCString::Atof(*R[1]), FCString::Atof(*R[2])) : FRotator(0, 0, 90);
		USkeletalMeshComponent* Body = Cast<USkeletalMeshComponent>(W->GetAttachParent());
		const UAnimInstance* Anim = Body ? Body->GetAnimInstance() : nullptr;
		const bool bAttacking = Anim && Anim->IsAnyMontagePlaying();
		const float Now = World->GetTimeSeconds();
		if (bAttacking)
		{
			GLastWeaponUse = Now;
		}
		const float Holster = CVarWeaponHolster.GetValueOnGameThread();
		const FName BackBone = Body ? WeaponBackBone(Body) : NAME_None;
		const bool bOnBack = Body && !BackBone.IsNone() && Holster > 0.f && Now - GLastWeaponUse > Holster;
		if (Body)
		{
			const FName Want = bOnBack ? BackBone : WeaponHandSocket(Body);
			if (W->GetAttachSocketName() != Want)
			{
				W->AttachToComponent(Body, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Want);
				W->SetRelativeTransform(FTransform(Idle));
			}
		}
		if (bOnBack)
		{
			PlaceWeaponOnBack(W, Body, BackBone);   // jedes Bild neu, Werte live über portalis.WaffeRuecken änderbar
		}
		else
		{
			// Die Schwerthiebe führen die Klinge selbst – die Haltung in der Hand bleibt gleich (früher drehte sie beim Schlag
			// in eine Stellung, in der die Klinge im Körper verschwand, Thomas 01.12.)
			W->SetRelativeRotation(FMath::RInterpTo(W->GetRelativeRotation(), Idle, DeltaTime, 12.f));
		}
	}
	if (!bCursorsReady)
	{
		SetupCursors();
	}

	const UPortalisSettingsMenuSubsystem* Menu = World->GetSubsystem<UPortalisSettingsMenuSubsystem>();
	if ((Menu && Menu->IsOpen()) || UPortalisHUDSubsystem::IsEditing() || UPortalisCharacterSelectSubsystem::IsOpen())
	{
		return;
	}
	for (int32 i = 0; i < NumSlots; ++i)
	{
		if (PC->WasInputKeyJustPressed(SlotKeys[i]))
		{
			UseSlot(i);
		}
	}
	if (PC->WasInputKeyJustPressed(EKeys::Tab))
	{
		TargetNearestEnemy();
	}
	if (PC->WasInputKeyJustPressed(EKeys::M))
	{
		UPortalisHUDSubsystem::SetMapOpen(!UPortalisHUDSubsystem::IsMapOpen());
	}
	if (PC->WasInputKeyJustPressed(EKeys::B) || PC->WasInputKeyJustPressed(EKeys::I))
	{
		UPortalisInventorySubsystem::SetOpen(!UPortalisInventorySubsystem::IsOpen());
	}
	if (PC->WasInputKeyJustPressed(EKeys::C))
	{
		UPortalisWindowsSubsystem::SetCharacterOpen(!UPortalisWindowsSubsystem::IsCharacterOpen());
	}
	if (PC->WasInputKeyJustPressed(EKeys::J))
	{
		UPortalisWindowsSubsystem::SetGuideOpen(!UPortalisWindowsSubsystem::IsGuideOpen());
	}
	// P2-48 (Thomas 04.12.: „Reload, damit du weiterbauen kannst und das Spiel offen bleibt“):
	// F5 oder die Datei Saved/Neuladen.txt (legt die KI nach einer Änderung an) → Daten aus content-data neu
	// einlesen; steht „code“ in der Datei, baut Live Coding die geänderten C++-Teile ins laufende Spiel ein.
	{
		static double NextReloadCheck = 0.0;
		const FString Flag = FPaths::ProjectSavedDir() / TEXT("Neuladen.txt");
		bool bReload = PC->WasInputKeyJustPressed(EKeys::F5);
		FString What = bReload ? TEXT("daten code") : FString();
		if (Now(this) >= NextReloadCheck)
		{
			NextReloadCheck = Now(this) + 1.0;
			if (FPaths::FileExists(Flag))
			{
				FFileHelper::LoadFileToString(What, *Flag);
				IFileManager::Get().Delete(*Flag);
				bReload = true;
			}
		}
		if (bReload)
		{
			UGameInstance* GI = World->GetGameInstance();
			if (UPortalisQuestSubsystem* Q = GI ? GI->GetSubsystem<UPortalisQuestSubsystem>() : nullptr) { Q->ReloadContent(); }
			if (UPortalisInventorySubsystem* Inv = GI ? GI->GetSubsystem<UPortalisInventorySubsystem>() : nullptr) { Inv->ReloadContent(); }
			UE_LOG(LogPortalis, Display, TEXT("[Neuladen] Daten neu eingelesen (%s)"), *What.TrimStartAndEnd());
			if (What.Contains(TEXT("code")))
			{
				GEngine->Exec(World, TEXT("LiveCoding.Compile"));
				UE_LOG(LogPortalis, Display, TEXT("[Neuladen] Live Coding gestartet"));
			}
			Banner(LOCTEXT("Neugeladen", "Neu geladen"));
		}
	}
	// F (P2-38: Interagieren immer mit F): Beutefenster offen → alles nehmen; sonst nächste goldglänzende Leiche (4 m) öffnen
	if (PC->WasInputKeyJustPressed(EKeys::F))
	{
		if (UPortalisWindowsSubsystem* Win = World->GetSubsystem<UPortalisWindowsSubsystem>())
		{
			if (UPortalisWindowsSubsystem::IsLootOpen())
			{
				Win->TakeAllLoot();
			}
			else
			{
				APortalisMonster* Best = nullptr;
				float BestDist = 400.f;
				for (TActorIterator<APortalisMonster> It(World); It; ++It)
				{
					const float D = FVector::Dist2D(It->GetActorLocation(), Pawn->GetActorLocation());
					if (It->HasLoot() && D < BestDist) { BestDist = D; Best = *It; }
				}
				if (Best)
				{
					Win->OpenLoot(Best);
				}
			}
		}
	}
	HandleMouse(PC);
	UpdateCursor(PC);
}

void UPortalisCombatSubsystem::TalkToNearest()
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	APawn* Me = PC ? PC->GetPawn() : nullptr;
	UPortalisUnitComponent* Best = nullptr;
	float BestDist = 1e9f;
	for (TObjectIterator<UPortalisUnitComponent> It; It && Me; ++It)
	{
		if (It->GetWorld() == GetWorld() && It->bInteractable && It->GetOwner())
		{
			const float D = FVector::Dist(It->GetOwner()->GetActorLocation(), Me->GetActorLocation());
			if (D < BestDist) { BestDist = D; Best = *It; }
		}
	}
	if (Best)
	{
		SetTarget(Best);
		UPortalisUnitComponent::OnInteract.Broadcast(Best, Me);
	}
}

void UPortalisCombatSubsystem::SetupCursors()
{
	UGameViewportClient* VP = GetWorld()->GetGameViewport();
	if (!VP)
	{
		return;
	}
	bCursorsReady = true;
	// Eigene Mauszeiger (tools/assets/mauszeiger_zeichnen.py): Pfeil, Schwert über Gegnern, Sprechblase über NPCs
	const bool bOk = VP->SetHardwareCursor(EMouseCursor::Default, TEXT("Slate/Cursors/Zeiger"), FVector2D(0.03, 0.03))
		& VP->SetHardwareCursor(EMouseCursor::Crosshairs, TEXT("Slate/Cursors/Schwert"), FVector2D(0.03, 0.03))
		& VP->SetHardwareCursor(EMouseCursor::Hand, TEXT("Slate/Cursors/Sprechen"), FVector2D(0.03, 0.03));
	UE_LOG(LogPortalis, Display, TEXT("Mauszeiger %s"), bOk ? TEXT("geladen") : TEXT("FEHLEN"));
}

void UPortalisCombatSubsystem::UpdateSelectionRing()
{
	UPortalisUnitComponent* T = Target.Get();
	AActor* R = Ring.Get();
	if (!R)
	{
		UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
		UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Portalis/Materialien/M_Portalis_Auswahlring.M_Portalis_Auswahlring"));
		if (!Plane || !Mat)
		{
			return;
		}
		FActorSpawnParameters P;
		P.ObjectFlags |= RF_Transient;
		AStaticMeshActor* A = GetWorld()->SpawnActor<AStaticMeshActor>(FVector::ZeroVector, FRotator::ZeroRotator, P);
		UStaticMeshComponent* M = A->GetStaticMeshComponent();
		M->SetMobility(EComponentMobility::Movable);
		M->SetStaticMesh(Plane);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCastShadow(false);
		RingMaterial = UMaterialInstanceDynamic::Create(Mat, A);
		M->SetMaterial(0, RingMaterial);
		A->SetActorHiddenInGame(true);
		Ring = A;
		R = A;
	}
	if (!T || !T->GetOwner())
	{
		R->SetActorHiddenInGame(true);
		return;
	}
	const AActor* Owner = T->GetOwner();
	FVector Origin, Extent;
	Owner->GetActorBounds(true, Origin, Extent);
	const float Radius = FMath::Clamp(FMath::Max(Extent.X, Extent.Y) * 1.25f, 45.f, 400.f);
	const double Time = GetWorld()->GetTimeSeconds();
	R->SetActorLocationAndRotation(GroundBelow(Owner->GetActorLocation(), Owner) + FVector(0, 0, 4.f), FRotator(0.f, Time * 25.0, 0.f));
	R->SetActorScale3D(FVector(Radius / 44.f, Radius / 44.f, 1.f)); // Ring liegt bei 44 % der 100-cm-Fläche
	R->SetActorHiddenInGame(false);
	if (RingMaterial)
	{
		RingMaterial->SetVectorParameterValue(TEXT("Farbe"), T->bHostile ? FLinearColor(1.f, 0.12f, 0.05f) : FLinearColor(1.f, 0.78f, 0.2f));
		RingMaterial->SetScalarParameterValue(TEXT("Helligkeit"), 2.5f + 0.8f * FMath::Sin(Time * 3.0));
	}
}

void UPortalisCombatSubsystem::HandleMouse(APlayerController* PC)
{
	const bool bLeft = PC->IsInputKeyDown(EKeys::LeftMouseButton);
	const bool bRight = PC->IsInputKeyDown(EKeys::RightMouseButton);
	if ((bLeft && !bLeftWasDown) || (bRight && !bRightWasDown))
	{
		if (!bLeftWasDown && !bRightWasDown)
		{
			MouseDownTime = Now(this);
			MouseTravel = 0.f;
		}
	}
	if (bLeft || bRight)
	{
		float DX = 0.f, DY = 0.f;
		PC->GetInputMouseDelta(DX, DY);
		MouseTravel += FMath::Abs(DX) + FMath::Abs(DY);
	}
	const bool bLeftReleased = bLeftWasDown && !bLeft && !bRight;
	const bool bRightReleased = bRightWasDown && !bRight && !bLeft;
	if ((bLeftReleased || bRightReleased) && Now(this) - MouseDownTime < 0.35 && MouseTravel < 4.f)
	{
		FHitResult Hit;
		UPortalisUnitComponent* U = PC->GetHitResultUnderCursor(ECC_Visibility, false, Hit) ? UPortalisUnitComponent::Find(Hit.GetActor()) : nullptr;
		if (U && U != PlayerUnit.Get())
		{
			SetTarget(U);
			if (bRightReleased && U->bInteractable)
			{
				APawn* Me = PC->GetPawn();
				if (Me && U->GetOwner() && FVector::Dist(Me->GetActorLocation(), U->GetOwner()->GetActorLocation()) > 600.f)
				{
					Error(LOCTEXT("ZuWeitReden", "Zu weit entfernt – geh näher heran"));
				}
				else
				{
					UE_LOG(LogPortalis, Display, TEXT("Ansprechen: %s"), *U->DisplayName.ToString());
					UPortalisUnitComponent::OnInteract.Broadcast(U, Me);
				}
			}
		}
		else if (bLeftReleased)
		{
			SetTarget(nullptr); // Klick ins Leere wählt ab, wie in WoW
		}
	}
	bLeftWasDown = bLeft;
	bRightWasDown = bRight;
}

void UPortalisCombatSubsystem::UpdateCursor(APlayerController* PC)
{
	EMouseCursor::Type Cursor = EMouseCursor::Default;
	if (!bLeftWasDown && !bRightWasDown)
	{
		FHitResult Hit;
		if (PC->GetHitResultUnderCursor(ECC_Visibility, false, Hit))
		{
			if (const UPortalisUnitComponent* U = UPortalisUnitComponent::Find(Hit.GetActor()))
			{
				Cursor = U->bHostile ? EMouseCursor::Crosshairs : (U->bInteractable ? EMouseCursor::Hand : EMouseCursor::Default);
			}
		}
	}
	PC->CurrentMouseCursor = Cursor;
}

bool UPortalisCombatSubsystem::CheckTarget(float MinRange, float MaxRange)
{
	const UPortalisUnitComponent* T = Target.Get();
	const AActor* Me = PlayerUnit.IsValid() ? PlayerUnit->GetOwner() : nullptr;
	if (!T || !T->GetOwner() || !Me)
	{
		Error(LOCTEXT("KeinZiel", "Kein Ziel ausgewählt"));
		return false;
	}
	if (!T->bHostile || !T->IsAlive())
	{
		Error(LOCTEXT("Ungueltig", "Ungültiges Ziel"));
		return false;
	}
	const float Dist = FVector::Dist2D(T->GetOwner()->GetActorLocation(), Me->GetActorLocation());
	if (Dist > MaxRange)
	{
		Error(LOCTEXT("ZuWeit", "Zu weit entfernt"));
		return false;
	}
	if (Dist < MinRange)
	{
		Error(LOCTEXT("ZuNah", "Zu nah am Ziel"));
		return false;
	}
	return true;
}

float UPortalisCombatSubsystem::WeaponDamage() const
{
	return FMath::FRandRange(18.f, 24.f); // Übungsschwert; später aus der Ausrüstung
}

void UPortalisCombatSubsystem::SpawnEffect(const TCHAR* Path, const FVector& Location, const FRotator& Rotation, float Scale)
{
	if (UNiagaraSystem* System = LoadObject<UNiagaraSystem>(nullptr, Path))
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), System, Location, Rotation, FVector(Scale));
	}
	else
	{
		UE_LOG(LogPortalis, Warning, TEXT("Effekt fehlt: %s"), Path);
	}
}

void UPortalisCombatSubsystem::SpawnEarthEffect(const TCHAR* Path, const FVector& Location, const FRotator& Rotation, float Scale)
{
	UNiagaraSystem* System = LoadObject<UNiagaraSystem>(nullptr, Path);
	if (!System)
	{
		UE_LOG(LogPortalis, Warning, TEXT("Effekt fehlt: %s"), Path);
		return;
	}
	UNiagaraComponent* C = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), System, Location, Rotation, FVector(Scale), true, false);
	if (!C)
	{
		return;
	}
	// Erdfarben: Staub braungrau, Funken ocker, feste Teile steinbraun
	TArray<FNiagaraVariable> Params;
	System->GetExposedParameters().GetUserParameters(Params);
	for (const FNiagaraVariable& V : Params)
	{
		FString Name = V.GetName().ToString();
		Name.RemoveFromStart(TEXT("User."));
		if (!Name.StartsWith(TEXT("Color")))
		{
			continue;
		}
		FLinearColor Col(1.6f, 1.0f, 0.45f);                                                 // Funken, Strahlen: Ocker
		if (Name.Contains(TEXT("Smoke"))) { Col = FLinearColor(0.3f, 0.23f, 0.15f, 0.85f); }  // Staub
		else if (Name.Contains(TEXT("Mesh")) || Name.Contains(TEXT("Circle")) || Name.Contains(TEXT("Wave"))) { Col = FLinearColor(0.55f, 0.38f, 0.2f); }
		else if (Name.Contains(TEXT("Flash"))) { Col = FLinearColor(1.2f, 0.85f, 0.5f); }
		if (V.GetType() == FNiagaraTypeDefinition::GetColorDef())
		{
			C->SetVariableLinearColor(FName(*Name), Col);
		}
		else if (V.GetType() == FNiagaraTypeDefinition::GetVec3Def())
		{
			C->SetVariableVec3(FName(*Name), FVector(Col.R, Col.G, Col.B));
		}
		else if (V.GetType() == FNiagaraTypeDefinition::GetVec4Def())
		{
			C->SetVariableVec4(FName(*Name), FVector4(Col.R, Col.G, Col.B, Col.A));
		}
	}
	C->Activate(true);
}

FVector UPortalisCombatSubsystem::GroundBelow(const FVector& Location, const AActor* Ignore) const
{
	FHitResult Hit;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(PortalisGround), false, Ignore);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Location + FVector(0, 0, 100), Location - FVector(0, 0, 500), ECC_WorldStatic, Q))
	{
		return Hit.Location;
	}
	return Location - FVector(0, 0, 90);
}

void UPortalisCombatSubsystem::SpawnDebris(const FVector& Center, int32 Count, float Radius, float Strength)
{
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!Cube)
	{
		return;
	}
	for (int32 i = 0; i < Count; ++i)
	{
		const float Angle = (i + FMath::FRand() * 0.6f) / Count * 2.f * PI;
		const FVector Dir(FMath::Cos(Angle), FMath::Sin(Angle), 0.f);
		const FVector L = Center + Dir * Radius * FMath::FRandRange(0.5f, 1.f) + FVector(0, 0, 15);
		FActorSpawnParameters P;
		P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AStaticMeshActor* A = GetWorld()->SpawnActor<AStaticMeshActor>(L, FRotator(FMath::FRand() * 360.f, FMath::FRand() * 360.f, 0.f), P);
		if (!A)
		{
			continue;
		}
		UStaticMeshComponent* M = A->GetStaticMeshComponent();
		M->SetMobility(EComponentMobility::Movable);
		M->SetStaticMesh(Cube);
		const float S = FMath::FRandRange(0.06f, 0.16f);
		M->SetWorldScale3D(FVector(S, S * FMath::FRandRange(0.7f, 1.3f), S * FMath::FRandRange(0.6f, 1.1f)));
		M->SetCollisionProfileName(TEXT("PhysicsActor"));
		M->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		M->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		M->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		if (UMaterialInstanceDynamic* Mat = M->CreateDynamicMaterialInstance(0))
		{
			const float G = FMath::FRandRange(0.06f, 0.14f);
			Mat->SetVectorParameterValue(TEXT("Color"), FLinearColor(G * 1.3f, G * 1.05f, G * 0.8f));
		}
		M->SetSimulatePhysics(true);
		M->AddImpulse((Dir * 0.35f + FVector(0, 0, 1.f)) * Strength * FMath::FRandRange(0.7f, 1.2f), NAME_None, true);
		M->AddAngularImpulseInDegrees(FVector(FMath::FRandRange(-600.f, 600.f), FMath::FRandRange(-600.f, 600.f), 0.f), NAME_None, true);
		A->SetLifeSpan(FMath::FRandRange(1.6f, 2.4f));
	}
}

void UPortalisCombatSubsystem::UseSlot(int32 Slot)
{
	const FPortalisAbility* A = GetSlotAbility(Slot);
	UPortalisUnitComponent* P = PlayerUnit.Get();
	if (!A || !P)
	{
		return;
	}
	if (bCharging || bPlayerDead)
	{
		return;
	}
	if (GetCooldownRemaining(Slot) > 0.f)
	{
		Error(LOCTEXT("NichtBereit", "Die Fähigkeit ist noch nicht bereit"));
		return;
	}
	if (P->Resource < A->Cost)
	{
		Error(FText::Format(LOCTEXT("ZuWenig", "Nicht genug {0}"), P->ResourceName));
		return;
	}

	if (bCasting)
	{
		Error(LOCTEXT("WirktSchon", "Du wirkst bereits einen Zauber"));
		return;
	}
	// Thomas 04.12.: „der Char soll sich auch Richtung Mob drehen und nicht schräg angreifen“ –
	// jede Fähigkeit gegen einen Gegner dreht die Figur zuerst zum Ziel (Heilungen auf Freunde nicht)
	if (Target.IsValid() && Target->bHostile && Target->IsAlive() && Target->GetOwner() != P->GetOwner())
	{
		FaceTarget();
	}
	// P2-47 (Thomas: „die Animationen von manchen Zaubern fehlen“): Wurde die Fähigkeit wirklich ausgelöst
	// (Abklingzeit gesetzt oder Wirken begonnen) und spielt die Figur danach keine eigene Bewegung,
	// bekommt sie eine Geste – so bleibt kein Zauber ohne Animation.
	const double GcdBefore = GlobalReadyAt;
	const double CdBefore = ReadyAt.FindRef(A->Id);
	const bool bCastBefore = bCasting;
	auto EnsureGesture = [&](bool bHeal)
	{
		const bool bFired = GlobalReadyAt != GcdBefore || ReadyAt.FindRef(A->Id) != CdBefore || (bCasting && !bCastBefore);
		AActor* Me = P->GetOwner();
		if (!bFired || !Me || IsMontagePlaying(Me))
		{
			return;
		}
		// Heilung und Zauber: Hände nach vorn (wie die Glutrufer-Zauber); Kampf-Stärkungen: Waffe hochreißen
		// Magier (Mana) wirken mit den Händen, auch ihre Schutzzauber
		bHeal = bHeal || P->ResourceName.ToString().StartsWith(TEXT("Mana"));
		const float Len = bHeal
			?PlayMontage(Me, TEXT("/Game/Characters/UEFN_Mannequin/Animations/Interactions/Shoves/AM_M_relaxed_ragdoll_shove_stand_F_A.AM_M_relaxed_ragdoll_shove_stand_F_A"), 1.3f)
			: PlayMontage(Me, *SwordMontage(TEXT("Hieb_Hoch")), 1.0f);
		if (bHeal && Len > 1.2f)
		{
			// Die Stoß-Bewegung hat ein langes Ausrollen – nach dem Vorstrecken der Hände sanft beenden
			FTimerHandle H;
			TWeakObjectPtr<AActor> WeakMe(Me);
			Me->GetWorldTimerManager().SetTimer(H, [WeakMe]()
			{
				if (AActor* M = WeakMe.Get())
				{
					TArray<USkeletalMeshComponent*> Meshes;
					M->GetComponents(Meshes);
					for (USkeletalMeshComponent* Mesh : Meshes)
					{
						if (UAnimInstance* Anim = Mesh->GetAnimInstance())
						{
							// nur die Geste beenden, nicht einen neuen Schlag, der inzwischen läuft
							Anim->Montage_Stop(0.35f, LoadObject<UAnimMontage>(nullptr, TEXT("/Game/Characters/UEFN_Mannequin/Animations/Interactions/Shoves/AM_M_relaxed_ragdoll_shove_stand_F_A.AM_M_relaxed_ragdoll_shove_stand_F_A")));
						}
					}
				}
			}, 1.0f, false);
		}
		UE_LOG(LogPortalis, Display, TEXT("[Animation] %s: Geste %s (%.2f s)"), *A->Id.ToString(), bHeal ? TEXT("Zauber") : TEXT("Waffe hoch"), bHeal ? FMath::Min(Len, 1.35f) : Len);
	};
	if (UseFireAbility(*A))
	{
		EnsureGesture(true);
		return;   // Glutrufer-Fähigkeiten (PortalisFireCombat.cpp) rechnen Kosten und Abklingzeit selbst
	}
	if (UseHealAbility(*A, nullptr))
	{
		EnsureGesture(true);
		return;   // Heilzauber (PortalisHealing.cpp)
	}
	if (UseSpecAbility(*A))
	{
		EnsureGesture(false);
		return;   // Tank, Nahkampf, Magier-Abwehr/-Macht, Volksfähigkeiten (PortalisSpecCombat.cpp, P2-42)
	}
	bool bDone = false;
	if (A->Id == TEXT("felsenhieb") && CheckTarget(0.f, 400.f))
	{
		FaceTarget();
		DoFelsenhieb();
		bDone = true;
	}
	else if (A->Id == TEXT("ansturm") && CheckTarget(800.f, 2500.f))
	{
		if (HasChargePath(P->GetOwner(), Target->GetOwner()))
		{
			DoAnsturm();
			bDone = true;
		}
		else
		{
			Error(LOCTEXT("KeinWeg", "Kein freier Weg zum Ziel"));
		}
	}
	else if (A->Id == TEXT("erdstoss"))
	{
		FaceTarget();
		DoErdstoss();
		bDone = true;
	}
	else if (A->Id != TEXT("felsenhieb") && A->Id != TEXT("ansturm"))
	{
		// Symbol und Name sind da, die Wirkung kommt mit den Skillungen (P2-20)
		Error(FText::Format(LOCTEXT("NochInArbeit", "„{0}“ ist noch in Arbeit"), A->Name));
	}
	if (bDone)
	{
		P->Resource -= A->Cost;
		const double T = Now(this);
		GlobalReadyAt = T + GlobalCooldown;
		ReadyAt.Add(A->Id, T + A->Cooldown);
		UE_LOG(LogPortalis, Display, TEXT("Fähigkeit: %s"), *A->Name.ToString());
	}
}

// Ansturm nur, wenn man wirklich hinlaufen könnte: kein Hindernis (Wand, Haus, Zaun, Baum) auf der Strecke,
// keine Stufe höher als ~60 cm, kein Abgrund. Wie in WoW: sonst Fehlermeldung statt durch alles hindurch.
bool UPortalisCombatSubsystem::HasChargePath(const AActor* Me, const AActor* Goal) const
{
	if (!Me || !Goal)
	{
		return false;
	}
	FCollisionQueryParams Q(SCENE_QUERY_STAT(PortalisChargePath), false, Me);
	Q.AddIgnoredActor(Goal);
	for (TObjectIterator<UPortalisUnitComponent> It; It; ++It)
	{
		if (It->GetWorld() == GetWorld() && It->GetOwner())
		{
			Q.AddIgnoredActor(It->GetOwner()); // andere Figuren blockieren nicht
		}
	}
	const FVector From = Me->GetActorLocation();
	const FVector To = Goal->GetActorLocation();
	// 1. Körper-Sweep auf Hüft-/Brusthöhe (Boden selbst zählt nicht)
	const FCollisionShape Body = FCollisionShape::MakeCapsule(30.f, 45.f);
	const FVector Lift(0, 0, 40);
	FHitResult Hit;
	if (GetWorld()->SweepSingleByChannel(Hit, From + Lift, FVector(To.X, To.Y, From.Z) + Lift, FQuat::Identity, ECC_Pawn, Body, Q)
		&& GetWorld()->SweepSingleByChannel(Hit, From + Lift, To + Lift, FQuat::Identity, ECC_Pawn, Body, Q))
	{
		UE_LOG(LogPortalis, Display, TEXT("[Ansturm] blockiert durch %s"), *GetNameSafe(Hit.GetActor()));
		return false;
	}
	// 2. Boden entlang der Strecke abtasten: keine großen Stufen, keine Löcher
	const int32 Steps = FMath::Max(2, FMath::CeilToInt(FVector::Dist2D(From, To) / 75.f));
	float LastZ = From.Z - 90.f;
	for (int32 i = 1; i <= Steps; ++i)
	{
		const FVector P = FMath::Lerp(From, To, float(i) / Steps);
		FHitResult G;
		if (!GetWorld()->LineTraceSingleByChannel(G, FVector(P.X, P.Y, LastZ + 150.f), FVector(P.X, P.Y, LastZ - 250.f), ECC_WorldStatic, Q))
		{
			UE_LOG(LogPortalis, Display, TEXT("[Ansturm] kein Boden bei Schritt %d"), i);
			return false;
		}
		if (FMath::Abs(G.Location.Z - LastZ) > 60.f)
		{
			UE_LOG(LogPortalis, Display, TEXT("[Ansturm] Stufe %.0f cm bei Schritt %d"), G.Location.Z - LastZ, i);
			return false;
		}
		LastZ = G.Location.Z;
	}
	return true;
}

void UPortalisCombatSubsystem::SetFaceLock(AActor* Goal)
{
	FaceLock = Goal;
	AActor* Me = PlayerUnit.IsValid() ? PlayerUnit->GetOwner() : nullptr;
	if (!Me)
	{
		return;
	}
	if (FObjectProperty* Prop = FindFProperty<FObjectProperty>(Me->GetClass(), TEXT("TargetedActor")))
	{
		Prop->SetObjectPropertyValue_InContainer(Me, Goal);
	}
}

// Beim Angreifen zum Ziel drehen (nur waagerecht)
void UPortalisCombatSubsystem::FaceTarget()
{
	UPortalisUnitComponent* T = Target.Get();
	AActor* Me = PlayerUnit.IsValid() ? PlayerUnit->GetOwner() : nullptr;
	if (!T || !T->GetOwner() || !Me || T->GetOwner() == Me)
	{
		return;
	}
	const FVector Dir = (T->GetOwner()->GetActorLocation() - Me->GetActorLocation()).GetSafeNormal2D();
	if (Dir.IsNearlyZero())
	{
		return;
	}
	const FRotator Facing(0.f, Dir.Rotation().Yaw, 0.f);
	// Auch die Steuer-Richtung mitdrehen – sonst dreht die Figur nach einer Sekunde wieder dorthin zurück,
	// wohin sie vorher lief (Thomas 04.12.: „schräg angreifen“). Die Kamera bleibt, wo sie ist.
	if (APawn* MyPawn = Cast<APawn>(Me))
	{
		if (AController* C = MyPawn->GetController())
		{
			C->SetControlRotation(FRotator(C->GetControlRotation().Pitch, Facing.Yaw, 0.f));
		}
	}
	SetFaceLock(T->GetOwner());
	FaceLockUntil = Now(this) + 1.5;
	if (UMoverComponent* Mover = Me->FindComponentByClass<UMoverComponent>())
	{
		TSharedPtr<FTeleportEffect> Turn = MakeShared<FTeleportEffect>();
		Turn->TargetLocation = Me->GetActorLocation();
		Turn->bUseActorRotation = false;
		Turn->TargetRotation = Facing;
		Mover->QueueInstantMovementEffect(Turn);
	}
	else
	{
		Me->SetActorRotation(Facing);
	}
}

void UPortalisCombatSubsystem::DoFelsenhieb()
{
	UPortalisUnitComponent* T = Target.Get();
	AActor* Me = PlayerUnit->GetOwner();
	// Echte Schwerthiebe (Thomas 01.12.: „nicht mit Fäusten“) – drei Hiebe im Wechsel; ohne das Fab-Paket die alte Bewegung
	static int32 Combo = 0;
	const TCHAR* Hiebe[] = { TEXT("Hieb_Seite"), TEXT("Hieb_Hoch"), TEXT("Hieb_Mitte") };
	if (PlayMontage(Me, *SwordMontage(Hiebe[Combo++ % 3]), 1.25f) <= 0.f)
	{
		PlayMontage(Me, TEXT("/Game/Characters/UEFN_Mannequin/Animations/Interactions/Takedowns/AM_M_relaxed_takedown_stand_F_A.AM_M_relaxed_takedown_stand_F_A"), 1.3f);
	}
	const bool bCrit = ConsumeSureCrit() || FMath::FRand() < 0.1f;   // Kampfeswut (P2-42)
	T->ApplyDamage((WeaponDamage() + 3.f) * OutgoingDamageMult() * (bCrit ? 2.f : 1.f), bCrit);
	PlayerUnit->AddResource(10.f);
	const FVector From = Me->GetActorLocation();
	const FVector To = T->GetOwner()->GetActorLocation();
	const FRotator Facing = (To - From).GetSafeNormal2D().Rotation();
	// Erd-Stil (E50): Hieb mit Ocker-Funken und Staub, Steinsplitter am Ziel
	SpawnEarthEffect(TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Slash.NS_Free_Magic_Slash"), FMath::Lerp(From, To, 0.55f) + FVector(0, 0, 30), Facing, 0.35f);
	SpawnEarthEffect(TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1.NS_Free_Magic_Hit1"), To + FVector(0, 0, 40), Facing, 0.5f);
	SpawnDebris(GroundBelow(To, T->GetOwner()), 5, 45.f, 380.f);
}

void UPortalisCombatSubsystem::DoAnsturm()
{
	bCharging = true;
	ChargeTarget = Target;
	const float Dist = FVector::Dist(PlayerUnit->GetOwner()->GetActorLocation(), Target->GetOwner()->GetActorLocation());
	ChargeEnd = Now(this) + Dist / ChargeSpeed + 0.4;
	AActor* Me = PlayerUnit->GetOwner();
	const FRotator Facing = (Target->GetOwner()->GetActorLocation() - Me->GetActorLocation()).GetSafeNormal2D().Rotation();
	SpawnEarthEffect(TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Attack_Line.NS_Free_Magic_Attack_Line"), GroundBelow(Me->GetActorLocation(), Me) + FVector(0, 0, 20), Facing, 0.8f);
	PlayerUnit->AddResource(0.f);
}

void UPortalisCombatSubsystem::UpdateCharge(float DeltaTime)
{
	if (!bCharging)
	{
		return;
	}
	UPortalisUnitComponent* T = ChargeTarget.Get();
	AActor* Me = PlayerUnit.IsValid() ? PlayerUnit->GetOwner() : nullptr;
	if (!T || !T->GetOwner() || !Me || Now(this) > ChargeEnd)
	{
		bCharging = false;
		return;
	}
	const FVector Pos = Me->GetActorLocation();
	const FVector Goal = T->GetOwner()->GetActorLocation();
	FVector Dir = Goal - Pos;
	Dir.Z = 0.f;
	const float Remaining = Dir.Size() - 150.f; // vor dem Ziel anhalten
	if (Remaining <= 0.f)
	{
		bCharging = false;
		T->StunnedUntil = Now(this) + 1.0;
		T->ApplyDamage(0.f);
		PlayerUnit->AddResource(15.f);
		if (PlayMontage(Me, *SwordMontage(TEXT("Hieb_Schlag")), 1.2f) <= 0.f)   // Ansturm endet mit einem Hieb von oben
		{
			PlayMontage(Me, TEXT("/Game/Characters/UEFN_Mannequin/Animations/Interactions/Tackle/AM_M_relaxed_ragdoll_tackle_run_F_Rfoot_A.AM_M_relaxed_ragdoll_tackle_run_F_Rfoot_A"), 1.2f);
		}
		SpawnEarthEffect(TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit2.NS_Free_Magic_Hit2"), Goal + FVector(0, 0, 30), FRotator::ZeroRotator, 0.7f);
		SpawnDebris(GroundBelow(Goal, T->GetOwner()), 8, 90.f, 420.f); // Bodenriss am Ziel
		return;
	}
	const float Step = FMath::Min(Remaining, ChargeSpeed * DeltaTime);
	FVector Next = Pos + Dir.GetSafeNormal() * Step;
	// Bodenhöhe halten (Abstand Figurmitte–Boden wie am Startpunkt)
	FHitResult Ground;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(PortalisCharge), false, Me);
	Q.AddIgnoredActor(T->GetOwner());
	FHitResult Here;
	float HalfHeight = 90.f;
	if (GetWorld()->LineTraceSingleByChannel(Here, Pos, Pos - FVector(0, 0, 400), ECC_WorldStatic, Q))
	{
		HalfHeight = Pos.Z - Here.Location.Z;
	}
	if (GetWorld()->LineTraceSingleByChannel(Ground, Next + FVector(0, 0, 200), Next - FVector(0, 0, 600), ECC_WorldStatic, Q))
	{
		Next.Z = Ground.Location.Z + HalfHeight;
	}
	// Ziel ist hinter ein Hindernis gelaufen: Ansturm endet an der Stelle
	FHitResult Block;
	if (GetWorld()->SweepSingleByChannel(Block, Pos + FVector(0, 0, 40), Next + FVector(0, 0, 40), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(30.f, 45.f), Q))
	{
		bCharging = false;
		return;
	}
	const FRotator Facing = Dir.Rotation();
	if (UMoverComponent* Mover = Me->FindComponentByClass<UMoverComponent>())
	{
		TSharedPtr<FTeleportEffect> Teleport = MakeShared<FTeleportEffect>();
		Teleport->TargetLocation = Next;
		Teleport->bUseActorRotation = false;
		Teleport->TargetRotation = Facing;
		Mover->QueueInstantMovementEffect(Teleport);
	}
	else
	{
		Me->SetActorLocationAndRotation(Next, Facing, true);
	}
}

void UPortalisCombatSubsystem::DoErdstoss()
{
	AActor* Me = PlayerUnit->GetOwner();
	const FVector Center = Me->GetActorLocation();
	if (PlayMontage(Me, *SwordMontage(TEXT("Hieb_Senkrecht")), 1.1f) <= 0.f)   // Erdstoß: Schwert senkrecht in den Boden
	{
		PlayMontage(Me, TEXT("/Game/Characters/UEFN_Mannequin/Animations/Interactions/Shoves/AM_M_relaxed_ragdoll_shove_stand_F_A.AM_M_relaxed_ragdoll_shove_stand_F_A"), 1.4f);
	}
	int32 Hits = 0;
	for (TObjectIterator<UPortalisUnitComponent> It; It && Hits < 8; ++It)
	{
		UPortalisUnitComponent* U = *It;
		if (U->GetWorld() != GetWorld() || !U->bHostile || !U->IsAlive() || !U->GetOwner())
		{
			continue;
		}
		if (FVector::Dist2D(U->GetOwner()->GetActorLocation(), Center) <= 600.f)
		{
			const bool bCrit = FMath::FRand() < 0.1f;
			U->ApplyDamage(WeaponDamage() * 0.6f * (bCrit ? 2.f : 1.f), bCrit);
			U->SlowedUntil = Now(this) + 4.0;
			++Hits;
		}
	}
	FHitResult Ground;
	FVector Feet = Center - FVector(0, 0, 90);
	FCollisionQueryParams Q(SCENE_QUERY_STAT(PortalisErdstoss), false, Me);
	if (GetWorld()->LineTraceSingleByChannel(Ground, Center, Center - FVector(0, 0, 400), ECC_WorldStatic, Q))
	{
		Feet = Ground.Location + FVector(0, 0, 5);
	}
	// Erd-Stil (E50): Ring aus Erde hebt sich, Staubwelle, Brocken fliegen
	SpawnEarthEffect(TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Area2.NS_Free_Magic_Area2"), Feet, FRotator::ZeroRotator, 1.f);
	SpawnEarthEffect(TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle1.NS_Free_Magic_Circle1"), Feet, FRotator::ZeroRotator, 1.2f);
	SpawnDebris(Feet, 14, 450.f, 520.f);
	if (Hits == 0)
	{
		PlayerUnit->LastCombatTime = Now(this);
	}
}

// ---------------------------------------------------------------------------------------------
// Erfahrung, Stufen, Tod und Wiederbelebung, Monsterlager

void UPortalisCombatSubsystem::LoadProgression()
{
	const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../content-data/progression/erfahrung.json"));
	FString Json;
	TSharedPtr<FJsonObject> Obj;
	if (FFileHelper::LoadFileToString(Json, *File) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Obj) && Obj.IsValid())
	{
		for (const TSharedPtr<FJsonValue>& V : Obj->GetArrayField(TEXT("xpToNext")))
		{
			XpToNext.Add(V->AsNumber());
		}
	}
	if (XpToNext.IsEmpty())
	{
		XpToNext = {400, 1200, 2300, 3700, 5250};
		UE_LOG(LogPortalis, Warning, TEXT("erfahrung.json fehlt – Ersatzwerte"));
	}
	const FString CharSection = PortalisCharacters::Section();
	GConfig->GetInt(*CharSection, TEXT("Stufe"), PlayerLevel, GGameUserSettingsIni);
	GConfig->GetInt(*CharSection, TEXT("EP"), PlayerXp, GGameUserSettingsIni);
	PlayerLevel = FMath::Clamp(PlayerLevel, 1, XpToNext.Num() + 1);
}

void UPortalisCombatSubsystem::SaveProgression()
{
	const FString CharSection = PortalisCharacters::Section();
	GConfig->SetInt(*CharSection, TEXT("Stufe"), PlayerLevel, GGameUserSettingsIni);
	GConfig->SetInt(*CharSection, TEXT("EP"), PlayerXp, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

int32 UPortalisCombatSubsystem::GetXpToNext() const
{
	return PlayerLevel - 1 < XpToNext.Num() ? XpToNext[PlayerLevel - 1] : 0;
}

void UPortalisCombatSubsystem::ApplyLevelStats()
{
	if (UPortalisUnitComponent* P = PlayerUnit.Get())
	{
		P->Level = PlayerLevel;
		P->MaxHealth = 100.f + 20.f * PlayerLevel;
		P->Health = FMath::Min(P->Health, P->MaxHealth);
	}
}

void UPortalisCombatSubsystem::Banner(const FText& Text)
{
	BannerText = Text;
	BannerTime = Now(this);
}

float UPortalisCombatSubsystem::GetBannerAlpha() const
{
	const double Age = Now(this) - BannerTime;
	return Age < 3.0 ? FMath::Clamp(float(Age) * 4.f, 0.f, 1.f) : FMath::Clamp(1.f - float(Age - 3.0), 0.f, 1.f);
}

void UPortalisCombatSubsystem::GrantXp(int32 Amount)
{
	UPortalisUnitComponent* P = PlayerUnit.Get();
	if (!P || Amount <= 0)
	{
		return;
	}
	PlayerXp += Amount;
	if (UPortalisHUDSubsystem* Hud = GetWorld()->GetSubsystem<UPortalisHUDSubsystem>())
	{
		Hud->AddFloatingText(P, FString::Printf(TEXT("+%d EP"), Amount), FLinearColor(0.75f, 0.45f, 1.f));
	}
	bool bLevelUp = false;
	while (GetXpToNext() > 0 && PlayerXp >= GetXpToNext())
	{
		PlayerXp -= GetXpToNext();
		++PlayerLevel;
		bLevelUp = true;
	}
	if (GetXpToNext() == 0)
	{
		PlayerXp = 0; // Höchststufe
	}
	if (bLevelUp)
	{
		ApplyLevelStats();
		P->Health = P->MaxHealth;
		P->Resource = 0.f;
		Banner(FText::Format(LOCTEXT("Aufstieg", "Stufe {0} erreicht!"), PlayerLevel));
		const FVector Feet = GroundBelow(P->GetOwner()->GetActorLocation(), P->GetOwner());
		SpawnEarthEffect(TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Buff.NS_Free_Magic_Buff"), Feet, FRotator::ZeroRotator, 1.f);
		SpawnEarthEffect(TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Circle1.NS_Free_Magic_Circle1"), Feet + FVector(0, 0, 3), FRotator::ZeroRotator, 1.f);
		UE_LOG(LogPortalis, Display, TEXT("Stufenaufstieg: %d"), PlayerLevel);
	}
	SaveProgression();
}

void UPortalisCombatSubsystem::OnMonsterKilled(APortalisMonster* Monster)
{
	const FPortalisMonsterType* T = Monster ? Monster->GetType() : nullptr;
	if (!T)
	{
		return;
	}
	if (Target.Get() == Monster->Unit)
	{
		Target = nullptr;
	}
	if (UPortalisQuestSubsystem* Q = GetWorld()->GetGameInstance()->GetSubsystem<UPortalisQuestSubsystem>()) { Q->OnKill(T->Id); }   // Questziel „toeten“ (P2-19, PC 2)
	// Wie WoW: höhere Gegner geben mehr, viel niedrigere (5+ Stufen) nichts
	const int32 Diff = T->Level - PlayerLevel;
	const float Factor = Diff <= -5 ? 0.f : FMath::Clamp(1.f + 0.1f * Diff, 0.2f, 1.4f);
	GrantXp(FMath::RoundToInt(T->Xp * Factor));

	// Beute (content-data/creatures/<art>.json → loot) bleibt am Gegner liegen – aufheben per Rechtsklick oder F
	// (Thomas 04.12.: „nicht automatisch“). Nur wer den Gegner markiert hat (zuerst angegriffen), bekommt Beute.
	UPortalisInventorySubsystem* Inv = GetWorld()->GetGameInstance() ? GetWorld()->GetGameInstance()->GetSubsystem<UPortalisInventorySubsystem>() : nullptr;
	if (Inv && PlayerUnit.IsValid() && Monster->bTaggedByPlayer)
	{
		TArray<FPortalisItemStack> Rolled;
		Inv->RollLootList(T->Id, Rolled);
		TArray<APortalisMonster::FLootEntry> Items;
		for (const FPortalisItemStack& S : Rolled)
		{
			Items.Add({ S.Id, S.Count });
			UE_LOG(LogPortalis, Display, TEXT("[Beute] %s: %s × %d liegt bereit"), *T->Id.ToString(), *S.Id.ToString(), S.Count);
		}
		// Kupfer (Prototyp, bis content-data/creatures Geldbeträge hat): Stufe × 2 … 5
		const int64 Copper = FMath::RandRange(FMath::Max(1, T->Level) * 2, FMath::Max(1, T->Level) * 5);
		Monster->SetLoot(MoveTemp(Items), Copper);
	}
}

void UPortalisCombatSubsystem::UpdatePlayerLife(float DeltaTime)
{
	UPortalisUnitComponent* P = PlayerUnit.Get();
	APawn* Pawn = P ? Cast<APawn>(P->GetOwner()) : nullptr;
	if (!P || !Pawn)
	{
		return;
	}
	const double T = Now(this);
	if (!bPlayerDead && !P->IsAlive())
	{
		bPlayerDead = true;
		ReviveAt = T + 5.0;
		Target = nullptr;
		Banner(LOCTEXT("Tot", "Du bist gestorben – Wiederbelebung im Dorf …"));
		UE_LOG(LogPortalis, Display, TEXT("Spieler gestorben"));
	}
	if (bPlayerDead)
	{
		if (T >= ReviveAt)
		{
			bPlayerDead = false;
			P->Health = P->MaxHealth;
			P->Resource = 0.f;
			TeleportPlayer(PlayerStart);
		}
		return;
	}
	// Außerhalb des Kampfes erholt man sich zügig (4 % je Sekunde); Waldkind (Naturvolk, passiv, P2-42): 50 % schneller
	if (!P->IsInCombat() && P->Health < P->MaxHealth)
	{
		const float Rate = PortalisCharacters::Active().PeopleId == TEXT("velthari") ? 0.06f : 0.04f;
		P->Health = FMath::Min(P->MaxHealth, P->Health + P->MaxHealth * Rate * DeltaTime);
	}
}

void UPortalisCombatSubsystem::TeleportToMeters(float X, float Y)
{
	FHitResult Hit;
	FVector L(X * 100.f, Y * 100.f, 0.f);
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, L + FVector(0, 0, 60000), L - FVector(0, 0, 60000), ECC_WorldStatic);
	if (bHit)
	{
		L = Hit.Location;
	}
	UE_LOG(LogPortalis, Display, TEXT("[Teleport] nach (%.0f, %.0f) m, Boden %s bei %.0f cm (%s)"), X, Y, bHit ? TEXT("gefunden") : TEXT("nicht gefunden"), L.Z,
		bHit && Hit.GetActor() ? *Hit.GetActor()->GetActorNameOrLabel() : TEXT("-"));
	TeleportPlayer(L + FVector(0, 0, 100.f));
}

void UPortalisCombatSubsystem::TeleportPlayer(const FVector& Location)
{
	AActor* Me = PlayerUnit.IsValid() ? PlayerUnit->GetOwner() : nullptr;
	if (!Me)
	{
		return;
	}
	if (UMoverComponent* Mover = Me->FindComponentByClass<UMoverComponent>())
	{
		TSharedPtr<FTeleportEffect> Teleport = MakeShared<FTeleportEffect>();
		Teleport->TargetLocation = Location;
		Teleport->bUseActorRotation = true;
		Mover->QueueInstantMovementEffect(Teleport);
	}
	else
	{
		Me->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
	}
}

FVector UPortalisCombatSubsystem::CampLocation(int32 Index) const
{
	// Lager rund ums Dorf: Mitte 250 m von der Dorfmitte (Dorfrand ≈ 107 m → mind. 140 m Abstand, P2-5),
	// Richtungen weg vom Fluss (Osten) und vom See (Südwesten)
	const FVector2D Center(2330.0, 2830.0);
	const float Angles[] = {100.f, 160.f, 220.f, 280.f};
	const float Rad = FMath::DegreesToRadians(Angles[Index % 4]);
	const FVector XY(Center.X + FMath::Cos(Rad) * 25000.0, Center.Y + FMath::Sin(Rad) * 25000.0, 0.0);
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, XY + FVector(0, 0, 50000), XY - FVector(0, 0, 50000), ECC_WorldStatic))
	{
		return Hit.Location;
	}
	return XY;
}

void UPortalisCombatSubsystem::SpawnMonsters()
{
	bMonstersSpawned = true;
	if (!CVarMonsters.GetValueOnGameThread())
	{
		return;
	}
	struct FCamp { const TCHAR* Types[3]; };
	const FCamp Camps[] = {
		// Erste Gegner vor dem Dorf: junge Tiere (St. 1–2) statt der Menschenlager Strauchdieb/Wildererin –
		// einzige Menschen-Bande in Falkenrast bleibt der Wegelagerer (PortalisZoneSpawns). Die Arten strauchdieb/wildererin
		// bleiben in PortalisMonster für Tests (portalis.Beute, Tour) bestehen.
		{{TEXT("jungwolf"), TEXT("jungwolf"), nullptr}},                     // zu zweit
		{{TEXT("frischling"), TEXT("frischling"), TEXT("jungfuchs")}},
		{{TEXT("felsling"), TEXT("felsling"), nullptr}},
		{{TEXT("soeldner"), TEXT("soeldner"), TEXT("soeldner")}},            // Platzhalter für ein Wolfsrudel
	};
	int32 Count = 0;
	for (int32 c = 0; c < 4; ++c)
	{
		const FVector Home = CampLocation(c);
		for (int32 i = 0; i < 3; ++i)
		{
			if (!Camps[c].Types[i])
			{
				continue;
			}
			const FVector Offset(FMath::FRandRange(-600.f, 600.f), FMath::FRandRange(-600.f, 600.f), 0.f);
			FHitResult Hit;
			FVector L = Home + Offset;
			if (GetWorld()->LineTraceSingleByChannel(Hit, L + FVector(0, 0, 3000), L - FVector(0, 0, 3000), ECC_WorldStatic))
			{
				L = Hit.Location;
			}
			FActorSpawnParameters P;
			P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			P.bDeferConstruction = true;
			APortalisMonster* M = GetWorld()->SpawnActor<APortalisMonster>(L + FVector(0, 0, 95.f), FRotator(0.f, FMath::FRand() * 360.f, 0.f), P);
			if (M)
			{
				const FPortalisMonsterType* T = FPortalisMonsterType::Find(Camps[c].Types[i]);
				M->Setup(Camps[c].Types[i], Home + FVector(0, 0, 95.f), T ? T->Roam : 11000.f); // Streifradius je Art (100–130 m)
				M->FinishSpawning(FTransform(FRotator(0.f, FMath::FRand() * 360.f, 0.f), L + FVector(0, 0, 95.f)));
				++Count;
			}
		}
	}
	UE_LOG(LogPortalis, Display, TEXT("Monster aufgestellt: %d in 4 Lagern"), Count);
}

void UPortalisCombatSubsystem::GoToCamp(int32 Index)
{
	const FVector Camp = CampLocation(Index);
	const FVector2D Center(2330.0, 2830.0);
	// 25 m vor dem Lager, Richtung Dorf
	const FVector ToVillage = (FVector(Center.X, Center.Y, Camp.Z) - Camp).GetSafeNormal();
	FVector L = Camp + ToVillage * 2500.f;
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, L + FVector(0, 0, 5000), L - FVector(0, 0, 5000), ECC_WorldStatic))
	{
		L = Hit.Location;
	}
	TeleportPlayer(L + FVector(0, 0, 100.f));
}

#undef LOCTEXT_NAMESPACE
