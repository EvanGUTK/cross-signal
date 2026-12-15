#include "CSCombatants.h"
#include "CSArena.h"
#include "CSCombat.h"
#include "Engine/DamageEvents.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

namespace
{
    constexpr float WalkSpeed = 490.f;
    constexpr float SprintSpeed = 760.f;
    constexpr float DodgeSpeed = 830.f;
    constexpr int32 EnemyDamage = 7;
    constexpr float EnemyWalkSpeed = 250.f;
    constexpr float EnemyWarningTime = 0.70f;
    constexpr float EnemyOpeningDelay = 1.75f;
    constexpr float EnemyLaneDelay = 0.30f;
    constexpr float EnemyShotInterval = 1.25f;
    constexpr float EnemyScanInterval = 2.45f;
    constexpr float AimConeCosine = 0.94f;
    constexpr float ManualAimHoldoff = 0.18f;
    constexpr float ManualLookThreshold = 0.01f;
    const FName ChestBone(TEXT("spine_03"));
    const FName TorsoBone(TEXT("spine_01"));
    const FName ArmBone(TEXT("upperarm_r"));
    const FName HeadBone(TEXT("head"));
    const FName HeadHitTag(TEXT("CrossSignalHead"));
    const FName ArmHitTag(TEXT("CrossSignalArm"));
    const FVector WeaponReady(34, 16, -22);
    constexpr float WeaponScale = 0.64f;
    constexpr float WeaponYaw = -90.f;

    bool FirstHit(const AActor& Shooter, const FVector& From, const FVector& To, FHitResult& Hit)
    {
        FCollisionQueryParams Params(SCENE_QUERY_STAT(CrossSignalShot), false, &Shooter);
        return Shooter.GetWorld()->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Params);
    }

    bool HasClearShot(const AActor& Shooter, const AActor& Target, const FVector& From, const FVector& To)
    {
        FHitResult Hit;
        return FirstHit(Shooter, From, To, Hit) && Hit.GetActor() == &Target;
    }

    void SetPrimitive(UStaticMeshComponent& Component, const TCHAR* Asset)
    {
        Component.SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Asset));
        Component.SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
}

ACSPlayer::ACSPlayer()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
    GetCharacterMovement()->MaxWalkSpeedCrouched = 270.f;
    GetCharacterMovement()->JumpZVelocity = 420.f;
    GetCharacterMovement()->AirControl = 0.38f;
    GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
    Camera->SetupAttachment(GetCapsuleComponent());
    Camera->SetRelativeLocation(FVector(0, 0, 61));
    Camera->bUsePawnControlRotation = true;
    Camera->SetFieldOfView(92.f);
    Weapon = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Rifle"));
    Weapon->SetupAttachment(Camera);
    Weapon->SetRelativeLocation(WeaponReady);
    Weapon->SetRelativeScale3D(FVector(WeaponScale));
    Weapon->SetRelativeRotation(FRotator(0, WeaponYaw, 0));
    Weapon->SetCastShadow(false);
    SetPrimitive(*Weapon, TEXT("/Game/Weapons/Rifle/Meshes/SM_Rifle.SM_Rifle"));
}

void ACSPlayer::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis(TEXT("MoveForward"), this, &ACSPlayer::MoveForward);
    Input->BindAxis(TEXT("MoveRight"), this, &ACSPlayer::MoveRight);
    Input->BindAxis(TEXT("LookYaw"), this, &ACSPlayer::LookYaw);
    Input->BindAxis(TEXT("LookPitch"), this, &ACSPlayer::LookPitch);
    Input->BindAction(TEXT("Jump"), IE_Pressed, this, &ACSPlayer::StartJump);
    Input->BindAction(TEXT("Jump"), IE_Released, this, &ACharacter::StopJumping);
    Input->BindAction(TEXT("Sprint"), IE_Pressed, this, &ACSPlayer::SprintStart);
    Input->BindAction(TEXT("Sprint"), IE_Released, this, &ACSPlayer::SprintStop);
    Input->BindAction(TEXT("Crouch"), IE_Pressed, this, &ACSPlayer::CrouchStart);
    Input->BindAction(TEXT("Crouch"), IE_Released, this, &ACSPlayer::CrouchStop);
    Input->BindAction(TEXT("Dodge"), IE_Pressed, this, &ACSPlayer::Dodge);
    Input->BindAction(TEXT("Fire"), IE_Pressed, this, &ACSPlayer::StartFire);
    Input->BindAction(TEXT("Fire"), IE_Released, this, &ACSPlayer::StopFire);
    Input->BindAction(TEXT("AimLock"), IE_Pressed, this, &ACSPlayer::StartAim);
    Input->BindAction(TEXT("AimLock"), IE_Released, this, &ACSPlayer::StopAim);
    Input->BindAction(TEXT("Reload"), IE_Pressed, this, &ACSPlayer::StartReload);
    Input->BindAction(TEXT("UpgradeLock"), IE_Pressed, this, &ACSPlayer::UpgradeLock);
    Input->BindAction(TEXT("UpgradeScan"), IE_Pressed, this, &ACSPlayer::UpgradeScan);
    Input->BindAction(TEXT("UpgradeRifle"), IE_Pressed, this, &ACSPlayer::UpgradeRifle);
    Input->BindAction(TEXT("SelectLockZone"), IE_Pressed, this, &ACSPlayer::CycleLockZone);
    Input->BindAction(TEXT("Restart"), IE_Pressed, this, &ACSPlayer::DeployOrCustomize);
    Input->BindAction(TEXT("Exit"), IE_Pressed, this, &ACSPlayer::ExitPlay);
}

void ACSPlayer::MoveForward(float Amount)
{
    MoveInput.X = Amount;
    if (CanFight() && !IsDodging())
    {
        AddMovementInput(GetActorForwardVector(), Amount);
    }
}

void ACSPlayer::MoveRight(float Amount)
{
    MoveInput.Y = Amount;
    if (CanFight() && !IsDodging())
    {
        AddMovementInput(GetActorRightVector(), Amount);
    }
}

void ACSPlayer::LookYaw(float Amount)
{
    if (!CanFight()) return;
    ReleaseLockForMouse(Amount);
    AddControllerYawInput(Amount);
}
void ACSPlayer::LookPitch(float Amount)
{
    if (!CanFight()) return;
    ReleaseLockForMouse(Amount);
    AddControllerPitchInput(Amount);
}

void ACSPlayer::ReleaseLockForMouse(float Amount)
{
    if (!bAimHeld || FMath::Abs(Amount) < ManualLookThreshold) return;
    ManualAimUntil = GetWorld()->GetTimeSeconds() + ManualAimHoldoff;
    AimTarget.Reset();
    LockProgress = 0.f;
}

bool ACSPlayer::IsSteeringAim() const
{
    return bAimHeld && GetWorld()->GetTimeSeconds() < ManualAimUntil;
}
void ACSPlayer::SprintStart() { if (CanFight()) bSprinting = true; }
void ACSPlayer::SprintStop() { bSprinting = false; }
void ACSPlayer::CrouchStart() { if (CanFight()) Crouch(); }
void ACSPlayer::CrouchStop() { UnCrouch(); }
void ACSPlayer::StartJump()
{
    if (CanFight()) Jump();
}

void ACSPlayer::StartFire()
{
    if (bCustomizationOpen)
    {
        if (APlayerController* PC = Cast<APlayerController>(Controller))
        {
            if (ACSArenaHUD* Hud = Cast<ACSArenaHUD>(PC->GetHUD())) Hud->HandleCustomizationClick(*this);
        }
        return;
    }

    if (CanFight())
    {
        bFireHeld = true;
        Shoot();
    }
}
void ACSPlayer::StopFire() { bFireHeld = false; }
void ACSPlayer::StartAim() { if (CanFight()) bAimHeld = true; }

void ACSPlayer::StopAim()
{
    bAimHeld = false;
    AimTarget.Reset();
    LockProgress = 0.f;
}

bool ACSPlayer::IsDodging() const
{
    return GetWorld() && GetWorld()->GetTimeSeconds() < DodgeEndTime;
}

void ACSPlayer::Dodge()
{
    const double Now = GetWorld()->GetTimeSeconds();
    if (!CanFight() || Now < NextDodgeTime || !GetCharacterMovement()->IsMovingOnGround())
    {
        return;
    }

    const FVector Direction = GetActorForwardVector() * MoveInput.X + GetActorRightVector() * MoveInput.Y;
    const FVector DodgeVelocity = Direction.GetSafeNormal() == FVector::ZeroVector
        ? GetActorForwardVector() * DodgeSpeed : Direction.GetSafeNormal() * DodgeSpeed;
    GetCharacterMovement()->Velocity = DodgeVelocity;
    DodgeLean = FMath::Sign(MoveInput.Y) * 19.f;
    DodgeEndTime = Now + CSCombat::DodgeDuration;
    NextDodgeTime = Now + CSCombat::DodgeCooldown;
    AimTarget.Reset();
    LockProgress = 0.f;
}

void ACSPlayer::StartReload()
{
    if (CanFight() && Ammo < CSCombat::MagazineSize && ReloadEndTime == 0.0 && !IsDodging())
    {
        ReloadEndTime = GetWorld()->GetTimeSeconds() + (bQuickReloadReady ? CSCombat::QuickReloadSeconds : CSCombat::ReloadTime);
        bQuickReloadReady = false;
    }
}

void ACSPlayer::ExitPlay()
{
    if (GetWorld()->WorldType == EWorldType::PIE) return;
    UKismetSystemLibrary::QuitGame(this, Cast<APlayerController>(Controller), EQuitPreference::Quit, false);
}

void ACSPlayer::UpdateLock(float DeltaSeconds)
{
    const ACSArenaMode* Arena = GetWorld()->GetAuthGameMode<ACSArenaMode>();
    if (!Arena || !bAimHeld || IsDodging() || IsSteeringAim() || !Controller)
    {
        AimTarget.Reset();
        LockProgress = 0.f;
        return;
    }

    const FVector Eye = Camera->GetComponentLocation();
    const FVector Forward = Camera->GetForwardVector();
    const float RangeSquared = FMath::Square(CSCombat::LockRange(AimTier));
    ACSBot* Candidate = nullptr;
    float BestAlignment = AimConeCosine;
    for (const TWeakObjectPtr<ACSBot>& Entry : Arena->Bots)
    {
        ACSBot* Bot = Entry.Get();
        if (!Bot || Bot->Health <= 0) continue;
        const FVector Offset = Bot->AimPoint(LockZone) - Eye;
        const float Alignment = FVector::DotProduct(Offset.GetSafeNormal(), Forward);
        if (Offset.SizeSquared() > RangeSquared || Alignment <= BestAlignment) continue;
        if (HasClearShot(*this, *Bot, Eye, Bot->AimPoint(LockZone)))
        {
            Candidate = Bot;
            BestAlignment = Alignment;
        }
    }

    if (Candidate != AimTarget.Get())
    {
        AimTarget = Candidate;
        LockProgress = 0.f;
    }
    if (!Candidate) return;

    LockProgress = FMath::Min(1.f, LockProgress + DeltaSeconds / GetLockSeconds(LockZone));
    if (LockProgress >= 1.f)
    {
        const FRotator Direction = (Candidate->AimPoint(LockZone) - Eye).Rotation();
        Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(), Direction, DeltaSeconds, 16.f));
    }
}

void ACSPlayer::Shoot()
{
    const double Now = GetWorld()->GetTimeSeconds();
    if (!CanFight() || IsDodging() || ReloadEndTime > 0.0 || Now < NextShotTime) return;
    if (Ammo == 0)
    {
        StartReload();
        return;
    }

    --Ammo;
    NextShotTime = Now + CSCombat::WeaponShotInterval(WeaponTier);
    ShotFlashUntil = Now + 0.09;
    RecoilPitch += 3.f;
    const FVector Eye = Camera->GetComponentLocation();
    const ACSBot* Target = AimTarget.Get();
    const FVector Direction = Target && LockProgress >= 1.f
        ? (Target->AimPoint(LockZone) - Eye).GetSafeNormal() : Camera->GetForwardVector();
    FHitResult Hit;
    const bool bHit = FirstHit(*this, Eye, Eye + Direction * CSCombat::ShotRange, Hit);
    const FVector End = bHit ? Hit.ImpactPoint : Eye + Direction * 3500.f;
    DrawDebugLine(GetWorld(), Weapon->GetComponentLocation() + Direction * 58.f, End, FColor(110, 250, 232), false, 0.07f, 0, 1.3f);
    if (ACSBot* Bot = Cast<ACSBot>(Hit.GetActor()))
    {
        const ECSLockZone Zone = ACSBot::HitZone(Hit.GetComponent());
        const float Multiplier = Zone == ECSLockZone::Head ? 1.55f : Zone == ECSLockZone::Arm ? 0.78f : 1.f;
        if (Bot->TakeDamage(CSCombat::WeaponDamage(WeaponTier) * Multiplier, FDamageEvent(), Controller, this) > 0.f)
        {
            HitFlashUntil = Now + 0.17;
        }
    }
}

void ACSPlayer::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!CanFight()) return;

    const double Now = GetWorld()->GetTimeSeconds();
    const bool bDodge = IsDodging();
    GetCharacterMovement()->GroundFriction = bDodge ? 1.f : 8.f;
    GetCharacterMovement()->BrakingDecelerationWalking = bDodge ? 110.f : 2048.f;
    GetCharacterMovement()->MaxWalkSpeed = bDodge ? DodgeSpeed : bSprinting && !bAimHeld ? SprintSpeed : WalkSpeed;
    if (ReloadEndTime > 0.0 && Now >= ReloadEndTime)
    {
        ReloadEndTime = 0.0;
        Ammo = CSCombat::MagazineSize;
    }

    UpdateLock(DeltaSeconds);
    if (bFireHeld) Shoot();
    const float AimFov = AimTarget.IsValid() ? 81.f : 86.f;
    Camera->SetFieldOfView(FMath::FInterpTo(Camera->FieldOfView, bAimHeld ? AimFov : 92.f, DeltaSeconds, 11.f));
    const float EyeHeight = bDodge ? 25.f : bIsCrouched ? 30.f : 61.f;
    const float NewZ = FMath::FInterpTo(Camera->GetRelativeLocation().Z, EyeHeight, DeltaSeconds, 16.f);
    Camera->SetRelativeLocation(FVector(0, 0, NewZ));
    RecoilPitch = FMath::FInterpTo(RecoilPitch, 0.f, DeltaSeconds, 16.f);
    const float Lean = FMath::FInterpTo(Weapon->GetRelativeRotation().Roll, bDodge ? DodgeLean : 0.f, DeltaSeconds, 12.f);
    Weapon->SetRelativeRotation(FRotator(-RecoilPitch, WeaponYaw, Lean));
    const float SpeedRatio = FMath::Clamp(GetVelocity().Size2D() / SprintSpeed, 0.f, 1.f);
    const float Bob = FMath::Sin(Now * 12.0) * SpeedRatio * 1.5f;
    const FVector Position = WeaponReady + FVector(-RecoilPitch, bAimHeld ? -5.f : 0.f, ReloadEndTime > 0.0 ? -14.f : Bob);
    Weapon->SetRelativeLocation(FMath::VInterpTo(Weapon->GetRelativeLocation(), Position, DeltaSeconds, 13.f));
}

float ACSPlayer::TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer)
{
    if (!CanFight() || IsDodging()) return 0.f;
    const int32 Applied = FMath::Clamp(FMath::RoundToInt(Damage), 0, Health);
    Health -= Applied;
    DamageFlashUntil = GetWorld()->GetTimeSeconds() + 0.22;
    if (Health == 0)
    {
        bFireHeld = false;
        StopAim();
        GetCharacterMovement()->DisableMovement();
        Weapon->SetVisibility(false);
    }
    return Applied;
}

ACSBot::ACSBot()
{
    PrimaryActorTick.bCanEverTick = true;
    AutoPossessAI = EAutoPossessAI::Disabled;
    bUseControllerRotationYaw = false;
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    GetCharacterMovement()->MaxWalkSpeed = EnemyWalkSpeed;
    GetCharacterMovement()->bRunPhysicsWithNoController = true;

    USkeletalMeshComponent* BotMesh = GetMesh();
    BotMesh->SetSkeletalMeshAsset(LoadObject<USkeletalMesh>(
        nullptr, TEXT("/Game/Mannequin/Character/Mesh/SK_Mannequin.SK_Mannequin")));
    BotMesh->SetRelativeLocation(FVector(0, 0, -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
    BotMesh->SetRelativeRotation(FRotator(0, -90, 0));
    BotMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (BotMesh->GetSkeletalMeshAsset())
    {
        GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
        BotMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        auto AddHitSphere = [this, BotMesh](const FName Name, const FName Bone, float Radius, const FName Tag = NAME_None)
        {
            USphereComponent* Sphere = CreateDefaultSubobject<USphereComponent>(Name);
            Sphere->SetupAttachment(BotMesh, Bone);
            Sphere->InitSphereRadius(Radius);
            Sphere->SetCollisionObjectType(ECC_Pawn);
            Sphere->SetCollisionResponseToAllChannels(ECR_Ignore);
            Sphere->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
            Sphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            if (!Tag.IsNone()) Sphere->ComponentTags.Add(Tag);
        };

        AddHitSphere(TEXT("ChestHit"), ChestBone, 18.f);
        AddHitSphere(TEXT("TorsoHit"), TorsoBone, 20.f);
        AddHitSphere(TEXT("HeadHit"), HeadBone, 12.f, HeadHitTag);
        AddHitSphere(TEXT("RightArmHit"), ArmBone, 11.f, ArmHitTag);
        AddHitSphere(TEXT("LeftArmHit"), TEXT("upperarm_l"), 11.f, ArmHitTag);
        AddHitSphere(TEXT("RightLegHit"), TEXT("thigh_r"), 16.f);
        AddHitSphere(TEXT("LeftLegHit"), TEXT("thigh_l"), 16.f);
    }

    BotRifle = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BotRifle"));
    BotRifle->SetupAttachment(BotMesh, TEXT("hand_r"));
    BotRifle->SetRelativeLocation(FVector(2, 0, -3));
    BotRifle->SetRelativeRotation(FRotator(0, 90, 80));
    BotRifle->SetRelativeScale3D(FVector(0.73));
    SetPrimitive(*BotRifle, TEXT("/Game/Weapons/Rifle/Meshes/SM_Rifle.SM_Rifle"));
    IdleAnimation = LoadObject<UAnimSequence>(
        nullptr, TEXT("/Game/Mannequin/Animations/ThirdPersonIdle.ThirdPersonIdle"));
    RunAnimation = LoadObject<UAnimSequence>(
        nullptr, TEXT("/Game/Mannequin/Animations/ThirdPersonRun.ThirdPersonRun"));
}

void ACSBot::BeginPlay()
{
    Super::BeginPlay();
    if (IdleAnimation) GetMesh()->PlayAnimation(IdleAnimation, true);
    SpawnShieldUntil = GetWorld()->GetTimeSeconds() + 0.60;
    NextShotTime = GetWorld()->GetTimeSeconds() + EnemyOpeningDelay;
}

FVector ACSBot::TargetPoint() const { return GetActorLocation() + FVector(0, 0, 25); }

FVector ACSBot::AimPoint(ECSLockZone Zone) const
{
    FName Bone = ChestBone;
    switch (Zone)
    {
    case ECSLockZone::Torso: Bone = TorsoBone; break;
    case ECSLockZone::Arm: Bone = ArmBone; break;
    case ECSLockZone::Head: Bone = HeadBone; break;
    default: break;
    }

    const USkeletalMeshComponent* Body = GetMesh();
    return Body->GetBoneIndex(Bone) != INDEX_NONE ? Body->GetBoneLocation(Bone) : TargetPoint();
}

ECSLockZone ACSBot::HitZone(const UPrimitiveComponent* Component)
{
    if (Component && Component->ComponentHasTag(HeadHitTag)) return ECSLockZone::Head;
    if (Component && Component->ComponentHasTag(ArmHitTag)) return ECSLockZone::Arm;
    return ECSLockZone::Torso;
}

void ACSBot::Configure(int32 InTier, int32 Lane)
{
    Tier = InTier;
    PreferredSide = Lane % 2 == 0 ? 1.f : -1.f;
    NextScanTime = GetWorld()->GetTimeSeconds() + Lane * 0.32;
    NextShotTime += Lane * EnemyLaneDelay;
}

void ACSBot::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const float Speed = GetVelocity().Size2D();
    const bool bMoving = Speed > 35.f;
    if (bMoving != bRunAnimationPlaying)
    {
        bRunAnimationPlaying = bMoving;
        if (UAnimSequence* Animation = bMoving ? RunAnimation.Get() : IdleAnimation.Get())
        {
            GetMesh()->PlayAnimation(Animation, true);
        }
    }
    if (bMoving) GetMesh()->SetPlayRate(FMath::Clamp(Speed / 400.f, 0.60f, 1.12f));

    ACSPlayer* Player = Cast<ACSPlayer>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (!Player || !Player->CanFight())
    {
        bChargingShot = false;
        return;
    }

    const double Now = GetWorld()->GetTimeSeconds();
    const FVector Eye = TargetPoint();
    const FVector PlayerPoint = Player->GetActorLocation() + FVector(0, 0, Player->bIsCrouched ? 12 : 27);
    const FVector ToPlayer = PlayerPoint - Eye;
    const bool bCanSee = HasClearShot(*this, *Player, Eye, PlayerPoint);
    if (Now >= NextScanTime)
    {
        ScanUntil = Now + CSCombat::ScanSeconds(Tier);
        NextScanTime = Now + EnemyScanInterval;
    }
    if (bCanSee || (Now < ScanUntil && ToPlayer.SizeSquared() <= FMath::Square(CSCombat::ScanRange(Tier))))
    {
        KnownPosition = PlayerPoint;
        bHasKnownPosition = true;
    }

    if (bHasKnownPosition)
    {
        const FVector Direction = (KnownPosition - Eye).GetSafeNormal2D();
        const FVector Side = FVector::CrossProduct(FVector::UpVector, Direction);
        if (Now >= NextRouteTurn)
        {
            NextRouteTurn = Now + (bCanSee ? 1.65 : 2.4);
            if (bCanSee) PreferredSide *= -1.f;
        }
        const float Range = (KnownPosition - Eye).Size2D();
        const float Advance = Range > 720.f ? 0.85f : Range < 420.f ? -0.75f : 0.08f;
        FVector Move = (Direction * Advance + Side * PreferredSide * (bCanSee ? 0.48f : 0.85f)).GetSafeNormal();
        FHitResult Obstacle;
        if (FirstHit(*this, Eye, Eye + Move * 125.f, Obstacle))
        {
            Move = FVector::VectorPlaneProject(Move, Obstacle.ImpactNormal).GetSafeNormal();
            if (Move.IsNearlyZero()) Move = Side * PreferredSide;
        }
        AddMovementInput(Move, 1.f, true);
        if (!Direction.IsNearlyZero())
        {
            SetActorRotation(FMath::RInterpTo(GetActorRotation(), Direction.Rotation(), DeltaSeconds, 10.f));
        }
    }

    if (!bCanSee || ToPlayer.SizeSquared() > FMath::Square(CSCombat::LockRange(Tier)) || Player->IsDodging() || Now < NextShotTime)
    {
        LockStarted = -1.0;
        bChargingShot = false;
        return;
    }
    if (LockStarted < 0.0) LockStarted = Now;
    bChargingShot = true;
    if (Now - LockStarted < CSCombat::LockSeconds(Tier) + EnemyWarningTime) return;

    const FVector Muzzle = BotRifle->GetComponentLocation() + GetActorForwardVector() * 34.f;
    DrawDebugPoint(GetWorld(), Muzzle, 10.f, FColor(255, 214, 121), false, 0.08f);
    DrawDebugLine(GetWorld(), Muzzle, PlayerPoint, FColor(255, 119, 66), false, 0.18f, 0, 2.7f);
    Player->TakeDamage(EnemyDamage, FDamageEvent(), nullptr, this);
    NextShotTime = Now + EnemyShotInterval;
    bChargingShot = false;
}

float ACSBot::TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer)
{
    if (Health <= 0 || GetWorld()->GetTimeSeconds() < SpawnShieldUntil) return 0.f;
    const int32 Applied = FMath::Clamp(FMath::RoundToInt(Damage), 0, Health);
    Health -= Applied;
    if (Health == 0)
    {
        if (ACSPlayer* Player = Cast<ACSPlayer>(Causer)) Player->AddDefeat();
        if (ACSArenaMode* Arena = GetWorld()->GetAuthGameMode<ACSArenaMode>()) Arena->BotDefeated(this);
        Destroy();
    }
    return Applied;
}
