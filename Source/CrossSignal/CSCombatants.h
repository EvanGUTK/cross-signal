#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/SaveGame.h"
#include "CSCombatants.generated.h"

class ACSBot;
class UAnimSequence;
class UCameraComponent;
class UStaticMeshComponent;

enum class ECSLockZone : uint8
{
    Chest,
    Torso,
    Arm,
    Head
};

enum class ECSUpgradeTrack : uint8
{
    Aim,
    Esp,
    Rifle
};

UCLASS()
class UCSLoadoutSave final : public USaveGame
{
    GENERATED_BODY()

public:
    UPROPERTY(SaveGame)
    int32 AimTier = 0;

    UPROPERTY(SaveGame)
    int32 SignalTier = 0;

    UPROPERTY(SaveGame)
    int32 WeaponTier = 0;

    UPROPERTY(SaveGame)
    int32 UpgradePoints = 0;

    UPROPERTY(SaveGame)
    int32 KillsTowardCredit = 0;

    UPROPERTY(SaveGame)
    int32 SavedZone = 0;
};

UCLASS()
class ACSPlayer final : public ACharacter
{
    GENERATED_BODY()

public:
    ACSPlayer();
    void Tick(float DeltaSeconds) override;
    float TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer) override;

    int32 Health = 100;
    int32 Ammo = 18;
    int32 SignalTier = 0;
    int32 AimTier = 0;
    int32 UpgradePoints = 0;
    int32 Defeats = 0;
    int32 KillsTowardCredit = 0;
    int32 WeaponTier = 0;
    int32 LastStreak = 0;
    bool bCustomizationOpen = false;
    bool bQuickReloadReady = false;
    double EspBoostUntil = 0.0;
    double StreakBannerUntil = 0.0;
    ECSLockZone LockZone = ECSLockZone::Chest;
    float LockProgress = 0.f;
    double NextDodgeTime = 0.0;
    double ReloadEndTime = 0.0;
    double ShotFlashUntil = 0.0;
    double HitFlashUntil = 0.0;
    double DamageFlashUntil = 0.0;
    bool bAimHeld = false;
    TWeakObjectPtr<ACSBot> AimTarget;

    bool IsDodging() const;
    void AddDefeat();
    void OpenCustomization();
    void DeployOrCustomize();
    bool PurchaseUpgrade(ECSUpgradeTrack Track);
    bool SelectLockZone(ECSLockZone Zone);
    bool IsZoneUnlocked(ECSLockZone Zone) const;
    bool IsSteeringAim() const;
    bool CanFight() const { return Health > 0 && !bCustomizationOpen; }
    float GetEspRange() const;
    float GetLockSeconds(ECSLockZone Zone) const;
    static const TCHAR* ZoneLabel(ECSLockZone Zone);

protected:
    void BeginPlay() override;
    void SetupPlayerInputComponent(UInputComponent* Input) override;

private:
    friend class ACSArenaMode;
    UPROPERTY()
    TObjectPtr<UCameraComponent> Camera;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Weapon;

    bool bFireHeld = false;
    bool bProfileEnabled = true;
    double ManualAimUntil = 0.0;
    bool bSprinting = false;
    double NextShotTime = 0.0;
    double DodgeEndTime = 0.0;
    float DodgeLean = 0.f;
    float RecoilPitch = 0.f;
    FVector2D MoveInput = FVector2D::ZeroVector;

    void MoveForward(float Amount);
    void MoveRight(float Amount);
    void LookYaw(float Amount);
    void LookPitch(float Amount);
    void ReleaseLockForMouse(float Amount);
    void SprintStart();
    void SprintStop();
    void CrouchStart();
    void CrouchStop();
    void Dodge();
    void StartFire();
    void StopFire();
    void StartAim();
    void StopAim();
    void StartReload();
    void UpgradeLock();
    void UpgradeScan();
    void UpgradeRifle();
    void CycleLockZone();
    void StartJump();
    void SaveLoadout() const;
    void LoadLoadout();
    void ExitPlay();
    void UpdateLock(float DeltaSeconds);
    void Shoot();
};

UCLASS()
class ACSBot final : public ACharacter
{
    GENERATED_BODY()

public:
    ACSBot();
    void Tick(float DeltaSeconds) override;
    FVector TargetPoint() const;
    FVector AimPoint(ECSLockZone Zone) const;
    static ECSLockZone HitZone(const UPrimitiveComponent* Component);
    void Configure(int32 InTier, int32 Lane);
    float TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer) override;

    int32 Health = 100;
    bool bChargingShot = false;

protected:
    void BeginPlay() override;

private:
   UPROPERTY()
    TObjectPtr<UAnimSequence> IdleAnimation;

    UPROPERTY()
    TObjectPtr<UAnimSequence> RunAnimation;

    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> BotRifle;

    bool bRunAnimationPlaying = false;

    int32 Tier = 0;
    float PreferredSide = 1.f;
    double LockStarted = -1.0;
    double NextShotTime = 0.0;
    double SpawnShieldUntil = 0.0;
    double NextRouteTurn = 0.0;
    double ScanUntil = 0.0;
    double NextScanTime = 0.0;
    FVector KnownPosition = FVector::ZeroVector;
    bool bHasKnownPosition = false;
};
