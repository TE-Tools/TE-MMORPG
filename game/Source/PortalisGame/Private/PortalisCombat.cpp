#include "PortalisCombat.h"
#include "PortalisLog.h"
#include "PortalisUnit.h"
#include "PortalisSettingsMenu.h"
#include "PortalisHUD.h"

#include "DefaultMovementSet/InstantMovementEffects/BasicInstantMovementEffects.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "MoverComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/UObjectIterator.h"

#define LOCTEXT_NAMESPACE "PortalisCombat"

namespace
{
	TAutoConsoleVariable<bool> CVarDummies(TEXT("portalis.Uebungspuppen"), true, TEXT("Übungspuppen vor dem Spieler aufstellen"));
	const TCHAR* BarSection = TEXT("Portalis.Leiste");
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

	double Now(const UObject* O) { return O->GetWorld() ? O->GetWorld()->GetTimeSeconds() : 0.0; }
}

bool UPortalisCombatSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

TStatId UPortalisCombatSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UPortalisCombatSubsystem, STATGROUP_Tickables);
}

void UPortalisCombatSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadAbilities();
	LoadBar();
}

void UPortalisCombatSubsystem::LoadAbilities()
{
	struct FDefault { const TCHAR* Id; const TCHAR* Glyph; FLinearColor Color; };
	const FDefault Defaults[] = {
		{TEXT("felsenhieb"), TEXT("⛏"), FLinearColor(0.62f, 0.42f, 0.2f)},
		{TEXT("ansturm"), TEXT("»"), FLinearColor(0.75f, 0.5f, 0.18f)},
		{TEXT("erdstoss"), TEXT("◎"), FLinearColor(0.45f, 0.35f, 0.2f)},
	};
	const FString Dir = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../content-data/abilities"));
	for (const FDefault& D : Defaults)
	{
		FPortalisAbility A;
		A.Id = D.Id;
		A.Name = FText::FromString(D.Id);
		A.Glyph = D.Glyph;
		A.Color = D.Color;
		FString Json;
		if (FFileHelper::LoadFileToString(Json, *(Dir / FString(D.Id) + TEXT(".json"))))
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
			UE_LOG(LogPortalis, Warning, TEXT("Fähigkeit %s: Datei fehlt in %s"), D.Id, *Dir);
		}
		Abilities.Add(A.Id, A);
	}
}

void UPortalisCombatSubsystem::LoadBar()
{
	FString Saved;
	TArray<FString> Ids;
	if (GConfig->GetString(BarSection, TEXT("Leiste1"), Saved, GGameUserSettingsIni))
	{
		Saved.ParseIntoArray(Ids, TEXT(","), false);
	}
	else
	{
		Ids = {TEXT("felsenhieb"), TEXT("ansturm"), TEXT("erdstoss")};
		GConfig->SetString(BarSection, TEXT("Leiste1"), TEXT("felsenhieb,ansturm,erdstoss"), GGameUserSettingsIni);
	}
	for (int32 i = 0; i < NumSlots; ++i)
	{
		Bar[i] = i < Ids.Num() && !Ids[i].IsEmpty() ? FName(*Ids[i]) : NAME_None;
	}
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
	UPortalisUnitComponent* U = UPortalisUnitComponent::Find(Pawn);
	if (!U)
	{
		U = NewObject<UPortalisUnitComponent>(Pawn, TEXT("PortalisEinheit"));
		U->DisplayName = LOCTEXT("Spieler", "Krieger");
		U->Level = 1;
		U->MaxHealth = U->Health = 120.f;
		U->ResourceName = LOCTEXT("Wut", "Wut");
		U->MaxResource = 100.f;
		U->Resource = 0.f;
		U->HeightCm = 180.f;
		U->RegisterComponent();
	}
	PlayerUnit = U;
}

void UPortalisCombatSubsystem::SpawnDummies(APawn* Pawn)
{
	bDummiesSpawned = true;
	if (!CVarDummies.GetValueOnGameThread())
	{
		return;
	}
	// Drei Puppen nah (Felsenhieb, Erdstoß), eine weiter weg (Ansturm braucht 8–25 m)
	const FVector Base = Pawn->GetActorLocation();
	const FRotator Yaw(0.f, Pawn->GetActorRotation().Yaw, 0.f);
	const FVector Offsets[] = {FVector(330, -170, 0), FVector(360, 170, 0), FVector(300, 0, 0), FVector(1500, 300, 0)};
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
		GetWorld()->SpawnActor<APortalisTrainingDummy>(L + FVector(0, 0, 80.f), FRotator(0.f, Yaw.Yaw + 180.f, 0.f), Params);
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
	if (!bDummiesSpawned)
	{
		SpawnDummies(Pawn);
	}
	if (Target.IsValid() && (!Target->IsAlive() || !Target->GetOwner()))
	{
		Target = nullptr;
	}
	UpdateCharge(DeltaTime);

	const UPortalisSettingsMenuSubsystem* Menu = World->GetSubsystem<UPortalisSettingsMenuSubsystem>();
	if ((Menu && Menu->IsOpen()) || UPortalisHUDSubsystem::IsEditing())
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
	HandleMouse(PC);
	UpdateCursor(PC);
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
				UE_LOG(LogPortalis, Display, TEXT("Ansprechen: %s"), *U->DisplayName.ToString()); // Dialoge folgen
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

void UPortalisCombatSubsystem::UseSlot(int32 Slot)
{
	const FPortalisAbility* A = GetSlotAbility(Slot);
	UPortalisUnitComponent* P = PlayerUnit.Get();
	if (!A || !P)
	{
		return;
	}
	if (bCharging)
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

	bool bDone = false;
	if (A->Id == TEXT("felsenhieb") && CheckTarget(0.f, 400.f))
	{
		DoFelsenhieb();
		bDone = true;
	}
	else if (A->Id == TEXT("ansturm") && CheckTarget(800.f, 2500.f))
	{
		DoAnsturm();
		bDone = true;
	}
	else if (A->Id == TEXT("erdstoss"))
	{
		DoErdstoss();
		bDone = true;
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

void UPortalisCombatSubsystem::DoFelsenhieb()
{
	UPortalisUnitComponent* T = Target.Get();
	AActor* Me = PlayerUnit->GetOwner();
	const bool bCrit = FMath::FRand() < 0.1f;
	T->ApplyDamage((WeaponDamage() + 3.f) * (bCrit ? 2.f : 1.f), bCrit);
	PlayerUnit->AddResource(10.f);
	const FVector From = Me->GetActorLocation();
	const FVector To = T->GetOwner()->GetActorLocation();
	const FRotator Facing = (To - From).GetSafeNormal2D().Rotation();
	static const TCHAR* Slashes[] = {
		TEXT("/Game/Knife_light/VFX/NE_attack01.NE_attack01"), TEXT("/Game/Knife_light/VFX/NE_attack02.NE_attack02"),
		TEXT("/Game/Knife_light/VFX/NE_attack03.NE_attack03")};
	SpawnEffect(Slashes[FMath::RandRange(0, 2)], FMath::Lerp(From, To, 0.6f) + FVector(0, 0, 40), Facing, 0.8f);
	SpawnEffect(TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit1.NS_Free_Magic_Hit1"), To + FVector(0, 0, 50), Facing, 0.6f);
}

void UPortalisCombatSubsystem::DoAnsturm()
{
	bCharging = true;
	ChargeTarget = Target;
	const float Dist = FVector::Dist(PlayerUnit->GetOwner()->GetActorLocation(), Target->GetOwner()->GetActorLocation());
	ChargeEnd = Now(this) + Dist / ChargeSpeed + 0.4;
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
		SpawnEffect(TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Hit2.NS_Free_Magic_Hit2"), Goal + FVector(0, 0, 40), FRotator::ZeroRotator, 0.8f);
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
	SpawnEffect(TEXT("/Game/Demonslayer_Akaza/Niagaras/NS_Demonslayer_Akaza_Optimized.NS_Demonslayer_Akaza_Optimized"), Feet, FRotator::ZeroRotator, 0.6f);
	SpawnEffect(TEXT("/Game/Free_Magic/VFX_Niagara/NS_Free_Magic_Area1.NS_Free_Magic_Area1"), Feet, FRotator::ZeroRotator, 1.f);
	if (Hits == 0)
	{
		PlayerUnit->LastCombatTime = Now(this);
	}
}

#undef LOCTEXT_NAMESPACE
