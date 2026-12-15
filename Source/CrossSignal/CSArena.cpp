#include "CSArena.h"
#include "CSCombat.h"
#include "Engine/DamageEvents.h"
#include "CSCombatants.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Canvas.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/RectLight.h"
#include "Engine/TextRenderActor.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "TimerManager.h"

namespace
{
    const FLinearColor Ink(0.02f, 0.04f, 0.06f, 0.92f);
    const FLinearColor Pale(0.87f, 0.94f, 1.f);
    const FLinearColor Muted(0.51f, 0.67f, 0.74f);
    const FLinearColor Mint(0.39f, 1.f, 0.83f);
    const FLinearColor Ember(1.f, 0.42f, 0.28f);

    void AddScenery(UWorld& World, UStaticMesh& Asset, const FVector& Center, const FVector& Size)
    {
        const FBoxSphereBounds Bounds = Asset.GetBounds();
        if (Bounds.BoxExtent.GetMin() <= UE_SMALL_NUMBER) return;

        const bool bSwapXY = (Bounds.BoxExtent.X > Bounds.BoxExtent.Y) != (Size.X > Size.Y);
        const FRotator Rotation(0, bSwapXY ? 90.0 : 0.0, 0);
        const FVector LocalSize = bSwapXY ? FVector(Size.Y, Size.X, Size.Z) : Size;
        const FVector Scale = LocalSize / (Bounds.BoxExtent * 2.0);
        const FVector Location = Center - Rotation.RotateVector(Bounds.Origin * Scale);
        if (AStaticMeshActor* Display = World.SpawnActor<AStaticMeshActor>(Location, Rotation))
        {
            UStaticMeshComponent* Mesh = Display->GetStaticMeshComponent();
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetStaticMesh(&Asset);
            Mesh->SetCollisionProfileName(TEXT("NoCollision"));
            Display->SetActorScale3D(Scale);
        }
    }
}

ACSArenaMode::ACSArenaMode()
{
    DefaultPawnClass = ACSPlayer::StaticClass();
    HUDClass = ACSArenaHUD::StaticClass();
}

void ACSArenaMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
    Super::InitGame(MapName, Options, ErrorMessage);
    bSkipCustomization = UGameplayStatics::HasOption(Options, TEXT("Deploy"));
    BuildArena();
}

void ACSArenaMode::AddBlock(const FVector& Center, const FVector& Dimensions, const FLinearColor& Color, bool bSolid, UMaterialInterface* SurfaceMaterial)
{
    AStaticMeshActor* Actor = GetWorld()->SpawnActor<AStaticMeshActor>(Center, FRotator::ZeroRotator);
    if (!Actor) return;

    UStaticMeshComponent* Mesh = Actor->GetStaticMeshComponent();
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetStaticMesh(Cube);
    Mesh->SetCollisionProfileName(bSolid ? TEXT("BlockAll") : TEXT("NoCollision"));
    Mesh->SetCastShadow(bSolid);
    Actor->SetActorScale3D(Dimensions / 100.0);
    if (SurfaceMaterial)
    {
        Mesh->SetMaterial(0, SurfaceMaterial);
        return;
    }
    if (UMaterialInstanceDynamic* Surface = Mesh->CreateDynamicMaterialInstance(0, BaseMaterial))
    {
        Surface->SetVectorParameterValue(TEXT("Color"), Color);
    }
}

void ACSArenaMode::BuildArena()
{
    Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    BaseMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    UMaterialInterface* ConcreteFloor = LoadObject<UMaterialInterface>(
        nullptr, TEXT("/Game/Building/Materials/MI_StdOpaque_Concrete_Ground.MI_StdOpaque_Concrete_Ground"));
    UMaterialInterface* ConcreteWall = LoadObject<UMaterialInterface>(
        nullptr, TEXT("/Game/Building/Materials/MI_StdOpaque_Concrete.MI_StdOpaque_Concrete"));

    const FLinearColor Floor(0.12f, 0.16f, 0.17f);
    const FLinearColor Steel(0.10f, 0.16f, 0.18f);
    const FLinearColor Panel(0.21f, 0.28f, 0.29f);
    const FLinearColor Frost(0.78f, 0.93f, 1.00f);
    const FLinearColor Wall(0.23f, 0.31f, 0.38f);
    const FLinearColor Cover(0.36f, 0.49f, 0.56f);
    const FLinearColor Stripe(0.10f, 0.80f, 0.65f);
    const FLinearColor Danger(0.79f, 0.42f, 0.17f);

    AddBlock(FVector(0, 0, -26), FVector(3100, 2200, 50), Floor, true, ConcreteFloor);
    AddBlock(FVector(1550, 0, 175), FVector(55, 2200, 350), Wall, true, ConcreteWall);
    AddBlock(FVector(-1550, 0, 175), FVector(55, 2200, 350), Wall, true, ConcreteWall);
    AddBlock(FVector(0, 1100, 175), FVector(3100, 55, 350), Wall, true, ConcreteWall);
    AddBlock(FVector(0, -1100, 175), FVector(3100, 55, 350), Wall, true, ConcreteWall);

    const FVector CoverCenters[] = {
        FVector(0, 0, 117), FVector(-505, 540, 105), FVector(-420, -590, 105),
        FVector(420, 620, 105), FVector(550, -520, 110)
    };
    for (int32 I = 0; I < UE_ARRAY_COUNT(CoverCenters); ++I)
    {
        const FVector Center = CoverCenters[I];
        const double Width = I == 0 ? 480.0 : 300.0;
        AddBlock(Center, FVector(123, Width, Center.Z * 2.0), Cover);
        AddBlock(Center + FVector(0, 0, Center.Z - 11), FVector(128, Width + 4, 14), I == 0 ? Danger : Stripe, false);
        const int32 RibCount = I == 0 ? 9 : 5;
        for (int32 Rib = 0; Rib < RibCount; ++Rib)
        {
            const float Offset = Width * (float(Rib + 1) / (RibCount + 1) - 0.5f);
            AddBlock(Center + FVector(0, Offset, -6), FVector(132, 13, Center.Z * 2.0 - 39.0), Panel, false);
        }
        for (int32 Side : {-1, 1})
        {
            AddBlock(Center + FVector(0, Side * Width * 0.5, -8), FVector(134, 12, Center.Z * 2.0 - 13), Steel, false);
        }
    }
    AddBlock(FVector(-780, -220, 46), FVector(135, 82, 92), Cover);
    AddBlock(FVector(810, 255, 46), FVector(135, 82, 92), Cover);
    AddBlock(FVector(0, 880, 46), FVector(300, 110, 92), Cover);
    AddBlock(FVector(0, -880, 46), FVector(300, 110, 92), Cover);

    UStaticMesh* ContainerPanel = LoadObject<UStaticMesh>(nullptr,
        TEXT("/Game/TheSettlement/StaticMeshes/Container_02/SM_Exterior_Wall_05.SM_Exterior_Wall_05"), nullptr, LOAD_NoWarn);
    UStaticMesh* FloorGrate = LoadObject<UStaticMesh>(nullptr,
        TEXT("/Game/TheSettlement/StaticMeshes/SM_Floor_Grating_01.SM_Floor_Grating_01"), nullptr, LOAD_NoWarn);
    UStaticMesh* SafetyRail = LoadObject<UStaticMesh>(nullptr,
        TEXT("/Game/TheSettlement/StaticMeshes/Construction/Bridge_Module/SM_Bridge_SafetyRail_1_5m.SM_Bridge_SafetyRail_1_5m"), nullptr, LOAD_NoWarn);
    if (ContainerPanel)
    {
        for (const FVector& Center : CoverCenters)
        {
            const float Width = Center.X == 0 ? 470.f : 290.f;
            AddScenery(*GetWorld(), *ContainerPanel, Center + FVector(-67, 0, -7), FVector(7, Width, Center.Z * 2 - 31));
            AddScenery(*GetWorld(), *ContainerPanel, Center + FVector(67, 0, -7), FVector(7, Width, Center.Z * 2 - 31));
        }
    }
    for (int32 Bay = -2; Bay <= 2; ++Bay)
    {
        const float X = Bay * 605.f;
        for (int32 Side : {-1, 1})
        {
            if (FloorGrate) AddScenery(*GetWorld(), *FloorGrate, FVector(X, Side * 982.f, 3), FVector(560, 52, 7));
            if (SafetyRail) AddScenery(*GetWorld(), *SafetyRail, FVector(X, Side * 1010.f, 416), FVector(527, 21, 94));
        }
    }

    for (int32 Side : {-1, 1})
    {
        AddBlock(FVector(0, Side * 1035, 0), FVector(2920, 7, 3), Stripe, false);
        AddBlock(FVector(Side * 1460, 0, 0), FVector(7, 2070, 3), Stripe, false);
        AddBlock(FVector(0, Side * 1068, 255), FVector(2940, 5, 10), Stripe, false);
        for (int32 Lane = -2; Lane <= 2; ++Lane)
        {
            AddBlock(FVector(Side * 1270, Lane * 360, 0), FVector(135, 10, 3), Danger, false);
        }
    }

    AddBlock(FVector(0, 0, 566), FVector(3150, 2230, 22), Steel, false);
    for (int32 Side : {-1, 1})
    {
        AddBlock(FVector(0, Side * 1091, 445), FVector(3110, 32, 194), Panel, false);
        AddBlock(FVector(Side * 1531, 0, 445), FVector(32, 2190, 194), Steel, false);
        AddBlock(FVector(0, Side * 1054, 351), FVector(3100, 56, 19), Steel, false);
        for (int32 Bay = -3; Bay <= 3; ++Bay)
        {
            AddBlock(FVector(Bay * 445, Side * 1061, 275), FVector(47, 50, 550), Steel, false);
        }
    }

    for (int32 Bay = -2; Bay <= 2; ++Bay)
    {
        const float X = Bay * 605.f;
        AddBlock(FVector(X, 0, 517), FVector(43, 2180, 52), Steel, false);
        if (ARectLight* Bounce = GetWorld()->SpawnActor<ARectLight>(FVector(X, 0, 434), FRotator(90, 0, 0)))
        {
            URectLightComponent* Light = CastChecked<URectLightComponent>(Bounce->GetLightComponent());
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetSourceWidth(345.f);
            Light->SetSourceHeight(160.f);
            Light->SetIntensity(2100.f);
            Light->SetAttenuationRadius(555.f);
            Light->SetCastShadows(false);
            Light->SetLightColor(FLinearColor(0.67f, 0.82f, 0.94f));
        }
        for (int32 Side : {-1, 1})
        {
            const FVector Fixture(X, Side * 572.0, 488);
            AddBlock(Fixture, FVector(73, 310, 14), Steel, false);
            AddBlock(Fixture - FVector(0, 0, 9), FVector(23, 270, 6), Frost, false);
            if (ARectLight* Lamp = GetWorld()->SpawnActor<ARectLight>(Fixture - FVector(0, 0, 16), FRotator(-90, 0, 0)))
            {
                URectLightComponent* Light = CastChecked<URectLightComponent>(Lamp->GetLightComponent());
                Light->SetMobility(EComponentMobility::Movable);
                Light->SetSourceWidth(258.f);
                Light->SetSourceHeight(28.f);
                Light->SetIntensity(18300.f);
                Light->SetAttenuationRadius(1140.f);
                Light->SetCastShadows(false);
                Light->SetLightColor(Side < 0 ? FLinearColor(0.70f, 0.87f, 1.f) : FLinearColor(1.f, 0.82f, 0.64f));
            }
        }
    }
    if (ADirectionalLight* Fill = GetWorld()->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-48, -35, 0)))
    {
        UDirectionalLightComponent* Light = CastChecked<UDirectionalLightComponent>(Fill->GetLightComponent());
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetIntensity(1.90f);
        Light->SetLightColor(FLinearColor(0.73f, 0.84f, 1.f));
        Light->SetForwardShadingPriority(1);
        Light->SetLightSourceAngle(3.5f);
    }

    if (ATextRenderActor* Sign = GetWorld()->SpawnActor<ATextRenderActor>(FVector(1518, 0, 393), FRotator(0, 180, 0)))
    {
        UTextRenderComponent* Text = Sign->GetTextRender();
        Text->SetText(FText::FromString(TEXT("RECEIVING  /  01")));
        Text->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
        Text->SetWorldSize(56.f);
        Text->SetTextRenderColor(FColor(211, 228, 229));
    }
    GetWorld()->SpawnActor<APlayerStart>(FVector(-1180, 0, 100), FRotator::ZeroRotator);
    BotSpawns = {FVector(1070, -570, 104), FVector(1080, 95, 104), FVector(1050, 595, 104)};
}

void ACSArenaMode::StartPlay()
{
    Super::StartPlay();
    const bool bSmoke = FParse::Param(FCommandLine::Get(), TEXT("CrossSignalSmoke"));
    if (bSmoke || bSkipCustomization)
    {
        BeginRun();
    }
    else if (ACSPlayer* Player = Cast<ACSPlayer>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        Player->OpenCustomization();
    }

    if (bSmoke)
    {
        FTimerHandle SmokeTimer;
        GetWorldTimerManager().SetTimer(SmokeTimer, this, &ACSArenaMode::RunSmokeTest, 0.72f, false);
    }
}

void ACSArenaMode::BeginRun()
{
    if (bRunStarted) return;
    bRunStarted = true;
    SpawnWave();
}

void ACSArenaMode::SpawnWave()
{
    for (int32 I = 0; I < BotSpawns.Num(); ++I)
    {
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
        if (ACSBot* Bot = GetWorld()->SpawnActor<ACSBot>(BotSpawns[I], FRotator(0, 180, 0), Params))
        {
            Bot->Configure(FMath::Clamp(Wave - 1, 0, CSCombat::MaxTier), I);
            Bots.Add(Bot);
        }
    }
}

void ACSArenaMode::BotDefeated(ACSBot* Bot)
{
    Bots.RemoveAll([Bot](const TWeakObjectPtr<ACSBot>& Entry) { return Entry.Get() == Bot || !Entry.IsValid(); });
    if (Bots.IsEmpty()) GetWorldTimerManager().SetTimer(WaveTimer, this, &ACSArenaMode::StartNextWave, 2.f, false);
}

void ACSArenaMode::StartNextWave()
{
    const ACSPlayer* Player = Cast<ACSPlayer>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (!Player || Player->Health <= 0) return;
    ++Wave;
    SpawnWave();
}

void ACSArenaMode::RunSmokeTest()
{
    ACSPlayer* Player = Cast<ACSPlayer>(UGameplayStatics::GetPlayerPawn(this, 0));
    FHitResult CoverHit;
    const bool bCoverSurvives = GetWorld()->LineTraceSingleByChannel(
        CoverHit, FVector(-250, 0, 132), FVector(250, 0, 132), ECC_Visibility)
        && Cast<AStaticMeshActor>(CoverHit.GetActor()) != nullptr;
    FHitResult LaneHit;
    const bool bLaneClear = !GetWorld()->LineTraceSingleByChannel(
        LaneHit, FVector(-250, 320, 132), FVector(250, 320, 132), ECC_Visibility);
    const bool bSpawned = Player && Player->Health == CSCombat::MaxHealth && Bots.Num() == CSCombat::WaveSize;
    bool bProgression = false;
    bool bDefeatsOnce = false;
    bool bReload = false;
    if (bSpawned)
    {
        ACSBot* First = Bots[0].Get();
        ACSBot* Second = Bots[1].Get();
        First->TakeDamage(100, FDamageEvent(), nullptr, Player);
        First->TakeDamage(100, FDamageEvent(), nullptr, Player);
        Second->TakeDamage(100, FDamageEvent(), nullptr, Player);
        bDefeatsOnce = Player->Defeats == 2 && Bots.Num() == 1;
        const bool bMatchBlocksPurchase = !Player->PurchaseUpgrade(ECSUpgradeTrack::Aim);
        const bool bHeadLocked = !Player->SelectLockZone(ECSLockZone::Head);
        Player->OpenCustomization();
        bProgression = bMatchBlocksPurchase && bHeadLocked && Player->UpgradePoints == 1
            && Player->PurchaseUpgrade(ECSUpgradeTrack::Aim) && Player->IsZoneUnlocked(ECSLockZone::Torso)
            && Player->SelectLockZone(ECSLockZone::Torso) && Player->UpgradePoints == 0
            && !Player->PurchaseUpgrade(ECSUpgradeTrack::Esp);

        Player->AddDefeat();
        const bool bReloadStreak = Player->LastStreak == CSCombat::QuickReloadStreak && Player->bQuickReloadReady;
        Player->AddDefeat();
        bProgression = bProgression && bReloadStreak && Player->UpgradePoints == 1
            && Player->PurchaseUpgrade(ECSUpgradeTrack::Rifle) && Player->WeaponTier == 1
            && CSCombat::WeaponDamage(Player->WeaponTier) > CSCombat::WeaponDamage(0);

        Player->AddDefeat();
        const bool bEspStreak = Player->LastStreak == CSCombat::EspBoostStreak
            && Player->GetEspRange() > CSCombat::PlayerEspRange(Player->SignalTier);
        Player->AddDefeat();
        Player->AimTier = CSCombat::MaxTier;
        bProgression = bProgression && bEspStreak && !Player->PurchaseUpgrade(ECSUpgradeTrack::Aim)
            && Player->UpgradePoints == 1 && Player->SelectLockZone(ECSLockZone::Head)
            && Player->PurchaseUpgrade(ECSUpgradeTrack::Esp) && Player->SignalTier == 1 && Player->UpgradePoints == 0;
        Player->DeployOrCustomize();
        Player->StartAim();
        Player->AimTarget = Bots[0];
        Player->LockProgress = 1.f;
        Player->LookYaw(0.4f);
        const bool bMouseReleasesLock = Player->IsSteeringAim() && !Player->AimTarget.IsValid() && Player->LockProgress == 0.f;
        Player->StopAim();
        bProgression &= bMouseReleasesLock;
        UE_LOG(LogTemp, Display, TEXT("CROSSSIGNAL_MOUSE %s"), bMouseReleasesLock ? TEXT("PASS") : TEXT("FAIL"));
        bReload = Player->Ammo == CSCombat::MagazineSize && Player->ReloadEndTime == 0.0;
    }
    const UStaticMeshComponent* Rifle = Player ? Player->FindComponentByClass<UStaticMeshComponent>() : nullptr;
    const bool bRifle = Rifle && Rifle->GetStaticMesh() && Rifle->GetStaticMesh()->GetFName() == TEXT("SM_Rifle");
    ACSBot* RemainingBot = Bots.IsEmpty() ? nullptr : Bots[0].Get();
    const bool bBotMesh = RemainingBot && RemainingBot->GetMesh()->GetSkeletalMeshAsset() && RemainingBot->GetMesh()->IsPlaying();
    int32 FabPieces = 0;
    for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
    {
        const UStaticMesh* Asset = It->GetStaticMeshComponent()->GetStaticMesh();
        if (Asset && Asset->GetPackage()->GetName().StartsWith(TEXT("/Game/TheSettlement/"))) ++FabPieces;
    }
    const bool bHasFabPack = FPackageName::DoesPackageExist(
        TEXT("/Game/TheSettlement/StaticMeshes/Container_02/SM_Exterior_Wall_05"));
    const bool bExpectedScenery = FabPieces == (bHasFabPack ? 30 : 0);
    const bool bPass = bCoverSurvives && bLaneClear && bSpawned && bDefeatsOnce && bProgression && bReload
        && bRifle && bBotMesh && bExpectedScenery;
    UE_LOG(LogTemp, Display, TEXT("CROSSSIGNAL_SMOKE %s cover=%d lane=%d wave=%d defeat=%d upgrade=%d magazine=%d rifle=%d animated_bot=%d fab_meshes=%d"),
        bPass ? TEXT("PASS") : TEXT("FAIL"), bCoverSurvives, bLaneClear, bSpawned, bDefeatsOnce, bProgression, bReload, bRifle, bBotMesh, FabPieces);
    if (!bPass)
    {
        FPlatformMisc::RequestExitWithStatus(false, 1);
        return;
    }

    // Isolate one real bot in a clear lane so the warning and first hit can be timed.
    Player->SetActorLocation(FVector(-1030, -350, 96), false, nullptr, ETeleportType::TeleportPhysics);
    RemainingBot->SetActorLocation(FVector(-400, -350, 96), false, nullptr, ETeleportType::TeleportPhysics);
    Player->GetCharacterMovement()->DisableMovement();
    RemainingBot->GetCharacterMovement()->DisableMovement();

    FTimerHandle WarningTimer;
    GetWorldTimerManager().SetTimer(WarningTimer, FTimerDelegate::CreateWeakLambda(this,
        [this, TestPlayer = TWeakObjectPtr<ACSPlayer>(Player), TestBot = TWeakObjectPtr<ACSBot>(RemainingBot)]
        {
            const bool bWarnedBeforeDamage = TestPlayer.IsValid() && TestBot.IsValid()
                && TestPlayer->Health == CSCombat::MaxHealth && TestBot->bChargingShot;
            bool bZonesHit = TestPlayer.IsValid() && TestBot.IsValid();
            bool bHeadHit = false;
            if (bZonesHit)
            {
                const FVector View = TestPlayer->GetPawnViewLocation();
                FCollisionQueryParams Params(SCENE_QUERY_STAT(CrossSignalLockZone), false, TestPlayer.Get());
                for (ECSLockZone Zone : {ECSLockZone::Chest, ECSLockZone::Torso, ECSLockZone::Arm, ECSLockZone::Head})
                {
                    const FVector Point = TestBot->AimPoint(Zone);
                    FHitResult Hit;
                    const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, View, Point + (Point - View).GetSafeNormal() * 4.f,
                        ECC_Visibility, Params) && Hit.GetActor() == TestBot.Get();
                    bZonesHit &= bHit;
                    if (Zone == ECSLockZone::Head) bHeadHit = bHit && ACSBot::HitZone(Hit.GetComponent()) == ECSLockZone::Head;
                    UE_LOG(LogTemp, Display, TEXT("CROSSSIGNAL_TARGET %s hit=%d region=%s"), ACSPlayer::ZoneLabel(Zone), bHit, ACSPlayer::ZoneLabel(ACSBot::HitZone(Hit.GetComponent())));
                }
            }

            FTimerHandle FirstHitTimer;
            GetWorldTimerManager().SetTimer(FirstHitTimer, FTimerDelegate::CreateWeakLambda(this,
                [TestPlayer, bWarnedBeforeDamage, bZonesHit, bHeadHit]
                {
                    const int32 Damage = TestPlayer.IsValid() ? CSCombat::MaxHealth - TestPlayer->Health : -1;
                    const bool bBotCheck = bWarnedBeforeDamage && Damage == 7 && bZonesHit && bHeadHit;
                    UE_LOG(LogTemp, Display, TEXT("CROSSSIGNAL_BOT_CHECK %s warning_before_damage=%d first_hit_damage=%d aim_points=%d head_region=%d"),
                        bBotCheck ? TEXT("PASS") : TEXT("FAIL"), bWarnedBeforeDamage, Damage, bZonesHit, bHeadHit);
                    FPlatformMisc::RequestExitWithStatus(false, bBotCheck ? 0 : 1);
                }), 1.20f, false);
        }), 2.15f, false);
}

void ACSArenaHUD::DrawTextSmall(const FString& Label, float X, float Y, const FLinearColor& Color, float Scale)
{
    DrawText(Label, Color, X, Y, GEngine->GetSmallFont(), Scale, false);
}

void ACSArenaHUD::DrawEnemyIndicators()
{
    const ACSPlayer* Player = Cast<ACSPlayer>(GetOwningPawn());
    const ACSArenaMode* Arena = GetWorld()->GetAuthGameMode<ACSArenaMode>();
    if (!Player || !Arena || !PlayerOwner) return;

    const float RangeSquared = FMath::Square(Player->GetEspRange());
    for (const TWeakObjectPtr<ACSBot>& Entry : Arena->Bots)
    {
        const ACSBot* Bot = Entry.Get();
        if (!Bot || Bot->Health <= 0) continue;
        const bool bTarget = Player->AimTarget.Get() == Bot;
        const bool bRevealed = FVector::DistSquared(Player->GetActorLocation(), Bot->GetActorLocation()) < RangeSquared;
        if (!bTarget && !bRevealed && !Bot->bChargingShot) continue;

        FVector2D Top;
        FVector2D Bottom;
        if (!PlayerOwner->ProjectWorldLocationToScreen(Bot->GetActorLocation() + FVector(0, 0, 88), Top, false)
            || !PlayerOwner->ProjectWorldLocationToScreen(Bot->GetActorLocation() - FVector(0, 0, 80), Bottom, false))
        {
            continue;
        }
        const float Height = FMath::Max(24.f, static_cast<float>(Bottom.Y - Top.Y));
        const float Width = Height * 0.42f;
        const float Tick = FMath::Clamp(Height * 0.23f, 5.f, 19.f);
        const float Left = Top.X - Width * 0.5f;
        const float Right = Top.X + Width * 0.5f;
        const float Lower = Top.Y + Height;
        const FLinearColor Color = Bot->bChargingShot ? Ember : Mint;
        for (const int32 XSign : {-1, 1})
        {
            const float X = XSign == 1 ? Left : Right;
            for (const int32 YSign : {-1, 1})
            {
                const float Y = YSign == 1 ? Top.Y : Lower;
                DrawLine(X, Y, X + XSign * Tick, Y, Color, bTarget ? 2.6f : 1.5f);
                DrawLine(X, Y, X, Y + YSign * Tick, Color, bTarget ? 2.6f : 1.5f);
            }
        }
        if (bTarget)
        {
            DrawRect(Ink, Left, Top.Y - 9, Width, 4);
            DrawRect(Mint, Left, Top.Y - 9, Width * Player->LockProgress, 4);
        }
        if (Bot->bChargingShot) DrawTextSmall(TEXT("LOCK WARNING"), Left, Lower + 4, Ember, 0.78f);
    }
}

void ACSArenaHUD::DrawHUD()
{
    Super::DrawHUD();
    const ACSPlayer* Player = Cast<ACSPlayer>(GetOwningPawn());
    const ACSArenaMode* Arena = GetWorld()->GetAuthGameMode<ACSArenaMode>();
    if (!Canvas || !Player || !Arena) return;
    if (Player->bCustomizationOpen)
    {
        DrawCustomization(*Player);
        return;
    }

    const float W = Canvas->ClipX;
    const float H = Canvas->ClipY;
    const float Time = GetWorld()->GetTimeSeconds();
    const float CX = W * 0.5f;
    const float CY = H * 0.5f;
    const bool bLocked = Player->LockProgress >= 1.f;

    DrawRect(Ink, 25, 25, 220, 70);
    DrawRect(Mint, 25, 25, 3, 70);
    DrawTextSmall(TEXT("CROSS SIGNAL"), 38, 34, Mint, 1.28f);
    DrawTextSmall(FString::Printf(TEXT("WAVE %02d   /   %d SIGNALS LEFT"), Arena->Wave, Arena->Bots.Num()), 38, 59, Pale);

    const float KitX = W - 269;
    const int32 KillsLeft = CSCombat::DefeatsPerUpgrade - Player->KillsTowardCredit;
    const FString Points = Player->UpgradePoints > 0
        ? FString::Printf(TEXT("%d %s FOR NEXT LOADOUT"), Player->UpgradePoints,
            Player->UpgradePoints == 1 ? TEXT("CREDIT") : TEXT("CREDITS"))
        : FString::Printf(TEXT("%d %s TO NEXT CREDIT"), KillsLeft, KillsLeft == 1 ? TEXT("KILL") : TEXT("KILLS"));
    DrawRect(Ink, KitX - 12, 25, 256, 88);
    DrawRect(Mint, KitX - 12, 25, 3, 88);
    DrawTextSmall(FString::Printf(TEXT("%04d SCORE   /   %d KILLS"), Player->Defeats * 100, Player->Defeats), KitX, 34, Pale, 1.05f);
    DrawTextSmall(Points, KitX, 54, Player->UpgradePoints > 0 ? Mint : Muted);
    DrawTextSmall(FString::Printf(TEXT("AIM  %s   /   ESP  %.0fm"), ACSPlayer::ZoneLabel(Player->LockZone), Player->GetEspRange() / 100.f),
        KitX, 78, Mint);
    if (Player->Health > 0) DrawStreak(*Player, CX, Time);

    DrawRect(Ink, 25, H - 86, 183, 54);
    DrawTextSmall(FString::Printf(TEXT("%03d   HEALTH"), Player->Health), 38, H - 78, Pale, 1.2f);
    DrawRect(Player->Health < 32 ? Ember : Mint, 38, H - 50, 156 * Player->Health / CSCombat::MaxHealth, 4);

    DrawRect(Ink, W - 208, H - 86, 183, 54);
    DrawTextSmall(FString::Printf(TEXT("%02d / %02d    RIFLE"), Player->Ammo, CSCombat::MagazineSize), W - 194, H - 78, Pale, 1.2f);
    const FString Utility = Player->ReloadEndTime > 0.0 ? TEXT("RELOADING")
        : Time < Player->NextDodgeTime ? TEXT("DODGE RECOVERING") : Player->bQuickReloadReady ? TEXT("QUICK RELOAD READY") : TEXT("ALT  DODGE READY");
    DrawTextSmall(Utility, W - 194, H - 56, Mint, 0.85f);

    if (Player->Health <= 0)
    {
        DrawRect(Ink, CX - 180, CY - 43, 360, 86);
        DrawTextSmall(TEXT("SIGNAL LOST"), CX - 119, CY - 31, Ember, 2.f);
        DrawTextSmall(TEXT("ENTER   OPEN LOADOUT"), CX - 119, CY + 10, Pale, 1.15f);
        return;
    }

    DrawEnemyIndicators();
    const FLinearColor Reticle = bLocked ? Mint : Pale;
    const float Gap = Time < Player->ShotFlashUntil ? 8.f : 5.f;
    DrawLine(CX - Gap - 6, CY, CX - Gap, CY, Reticle, 1.5f);
    DrawLine(CX + Gap, CY, CX + Gap + 6, CY, Reticle, 1.5f);
    DrawLine(CX, CY - Gap - 6, CX, CY - Gap, Reticle, 1.5f);
    DrawLine(CX, CY + Gap, CX, CY + Gap + 6, Reticle, 1.5f);
    if (Time < Player->HitFlashUntil)
    {
        for (int32 X : {-1, 1})
            for (int32 Y : {-1, 1}) DrawLine(CX + X * 6, CY + Y * 6, CX + X * 13, CY + Y * 13, Mint, 2.1f);
    }
    if (Time < Player->DamageFlashUntil)
    {
        DrawLine(CX - 46, CY + 41, CX + 46, CY + 41, Ember, 2.7f);
    }
    if (Player->bAimHeld)
    {
        const FString LockStatus = Player->IsSteeringAim() ? TEXT("MANUAL AIM")
            : bLocked ? TEXT("LOCKED") : Player->AimTarget.IsValid() ? TEXT("ACQUIRING") : TEXT("CLEAR SHOT REQUIRED");
        DrawTextSmall(Player->AimTarget.IsValid() ? FString::Printf(TEXT("%s  %s"), *LockStatus, ACSPlayer::ZoneLabel(Player->LockZone)) : LockStatus,
            CX - 60, CY + 25, bLocked ? Mint : Pale);
    }
    if (W > 960.f)
    {
        DrawRect(Ink, CX - 306, H - 64, 612, 27);
        DrawTextSmall(TEXT("SHIFT Sprint   CTRL Crouch   RMB Aim Lock   Q Cycle Aim   LMB Fire   R Reload"), CX - 294, H - 58, Muted);
    }
}
