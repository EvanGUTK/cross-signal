#include "CSCombatants.h"
#include "CSCombat.h"
#include "CSArena.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"

namespace
{
    const FString LoadoutSlot(TEXT("CrossSignalLoadout"));
}

void ACSPlayer::BeginPlay()
{
    Super::BeginPlay();
    bProfileEnabled = !FParse::Param(FCommandLine::Get(), TEXT("CrossSignalSmoke"));
    if (bProfileEnabled) LoadLoadout();
}

void ACSPlayer::LoadLoadout()
{
    if (!UGameplayStatics::DoesSaveGameExist(LoadoutSlot, 0)) return;

    const UCSLoadoutSave* Saved = Cast<UCSLoadoutSave>(UGameplayStatics::LoadGameFromSlot(LoadoutSlot, 0));
    if (!Saved)
    {
        UE_LOG(LogTemp, Warning, TEXT("Cross Signal could not load the local customization profile."));
        return;
    }
    AimTier = FMath::Clamp(Saved->AimTier, 0, CSCombat::MaxTier);
    SignalTier = FMath::Clamp(Saved->SignalTier, 0, CSCombat::MaxTier);
    WeaponTier = FMath::Clamp(Saved->WeaponTier, 0, CSCombat::MaxTier);
    UpgradePoints = FMath::Max(0, Saved->UpgradePoints);
    KillsTowardCredit = FMath::Clamp(Saved->KillsTowardCredit, 0, CSCombat::DefeatsPerUpgrade - 1);
    LockZone = static_cast<ECSLockZone>(FMath::Clamp(Saved->SavedZone, 0, AimTier));
}

void ACSPlayer::SaveLoadout() const
{
    if (!bProfileEnabled) return;

    UCSLoadoutSave* Saved = CastChecked<UCSLoadoutSave>(UGameplayStatics::CreateSaveGameObject(UCSLoadoutSave::StaticClass()));
    Saved->AimTier = AimTier;
    Saved->SignalTier = SignalTier;
    Saved->WeaponTier = WeaponTier;
    Saved->UpgradePoints = UpgradePoints;
    Saved->KillsTowardCredit = KillsTowardCredit;
    Saved->SavedZone = static_cast<int32>(LockZone);
    if (!UGameplayStatics::SaveGameToSlot(Saved, LoadoutSlot, 0))
    {
        UE_LOG(LogTemp, Warning, TEXT("Cross Signal could not save the local customization profile."));
    }
}

void ACSPlayer::OpenCustomization()
{
    bCustomizationOpen = true;
    bFireHeld = false;
    bSprinting = false;
    StopAim();
    if (APlayerController* PC = Cast<APlayerController>(Controller))
    {
        FInputModeGameAndUI Mode;
        Mode.SetHideCursorDuringCapture(false);
        PC->SetInputMode(Mode);
        PC->SetShowMouseCursor(true);
    }
}

void ACSPlayer::DeployOrCustomize()
{
    if (!bCustomizationOpen)
    {
        if (Health <= 0) OpenCustomization();
        return;
    }

    if (Health <= 0)
    {
        SaveLoadout();
        UGameplayStatics::OpenLevel(this, FName(TEXT("/Engine/Maps/Entry")), true, TEXT("Deploy"));
        return;
    }

    bCustomizationOpen = false;
    if (ACSArenaMode* Arena = GetWorld()->GetAuthGameMode<ACSArenaMode>()) Arena->BeginRun();
    if (APlayerController* PC = Cast<APlayerController>(Controller))
    {
        PC->SetShowMouseCursor(false);
        PC->SetInputMode(FInputModeGameOnly());
    }
}

bool ACSPlayer::PurchaseUpgrade(ECSUpgradeTrack Track)
{
    if (!bCustomizationOpen || UpgradePoints <= 0) return false;

    int32* Tier = nullptr;
    switch (Track)
    {
    case ECSUpgradeTrack::Aim: Tier = &AimTier; break;
    case ECSUpgradeTrack::Esp: Tier = &SignalTier; break;
    case ECSUpgradeTrack::Rifle: Tier = &WeaponTier; break;
    }
    if (!Tier || *Tier >= CSCombat::MaxTier) return false;

    ++*Tier;
    --UpgradePoints;
    SaveLoadout();
    return true;
}

void ACSPlayer::UpgradeLock() { PurchaseUpgrade(ECSUpgradeTrack::Aim); }
void ACSPlayer::UpgradeScan() { PurchaseUpgrade(ECSUpgradeTrack::Esp); }
void ACSPlayer::UpgradeRifle() { PurchaseUpgrade(ECSUpgradeTrack::Rifle); }

const TCHAR* ACSPlayer::ZoneLabel(ECSLockZone Zone)
{
    switch (Zone)
    {
    case ECSLockZone::Chest: return TEXT("CHEST");
    case ECSLockZone::Torso: return TEXT("TORSO");
    case ECSLockZone::Arm: return TEXT("ARM");
    case ECSLockZone::Head: return TEXT("HEAD");
    }
    return TEXT("CHEST");
}

bool ACSPlayer::IsZoneUnlocked(ECSLockZone Zone) const
{
    return static_cast<int32>(Zone) <= AimTier;
}

bool ACSPlayer::SelectLockZone(ECSLockZone Zone)
{
    if (!IsZoneUnlocked(Zone) || Zone == LockZone) return false;
    LockZone = Zone;
    AimTarget.Reset();
    LockProgress = 0.f;
    SaveLoadout();
    return true;
}

void ACSPlayer::CycleLockZone()
{
    const int32 NextZone = (static_cast<int32>(LockZone) + 1) % (AimTier + 1);
    SelectLockZone(static_cast<ECSLockZone>(NextZone));
}

float ACSPlayer::GetLockSeconds(ECSLockZone Zone) const
{
    const float Base = CSCombat::LockSeconds(AimTier);
    switch (Zone)
    {
    case ECSLockZone::Arm: return Base + 0.08f;
    case ECSLockZone::Head: return Base + 0.21f;
    default: return Base;
    }
}

float ACSPlayer::GetEspRange() const
{
    const bool bBoost = GetWorld()->GetTimeSeconds() < EspBoostUntil;
    return CSCombat::PlayerEspRange(SignalTier) + (bBoost ? CSCombat::StreakEspBonus : 0.f);
}

void ACSPlayer::AddDefeat()
{
    ++Defeats;
    if (++KillsTowardCredit >= CSCombat::DefeatsPerUpgrade)
    {
        KillsTowardCredit = 0;
        ++UpgradePoints;
    }

    const double Now = GetWorld()->GetTimeSeconds();
    if (Defeats == CSCombat::QuickReloadStreak)
    {
        bQuickReloadReady = true;
        LastStreak = Defeats;
        StreakBannerUntil = Now + CSCombat::StreakBannerSeconds;
    }
    if (Defeats == CSCombat::EspBoostStreak)
    {
        EspBoostUntil = Now + CSCombat::StreakEspSeconds;
        LastStreak = Defeats;
        StreakBannerUntil = Now + CSCombat::StreakBannerSeconds;
    }
    SaveLoadout();
}
