#include "CSArena.h"
#include "CSCombat.h"
#include "CSCombatants.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"

namespace
{
    const FLinearColor Surface(0.025f, 0.043f, 0.055f, 0.99f);
    const FLinearColor Card(0.075f, 0.112f, 0.14f, 0.98f);
    const FLinearColor Line(0.18f, 0.27f, 0.31f);
    const FLinearColor Text(0.91f, 0.96f, 0.98f);
    const FLinearColor Subtle(0.57f, 0.68f, 0.72f);
    const FLinearColor Signal(0.39f, 1.f, 0.83f);
    const FLinearColor Gold(1.f, 0.74f, 0.33f);
    const FLinearColor ButtonText(0.03f, 0.15f, 0.14f);
    constexpr float MenuWidth = 720.f;
    constexpr float MenuHeight = 495.f;

    struct FLoadoutLayout
    {
        explicit FLoadoutLayout(const FVector2D& Viewport)
        {
            Scale = FMath::Min(1.15, FMath::Min(Viewport.X / (MenuWidth + 48), Viewport.Y / (MenuHeight + 48)));
            Origin = (Viewport - FVector2D(MenuWidth, MenuHeight) * Scale) * 0.5;
        }

        FVector2D Position(float X, float Y) const { return Origin + FVector2D(X, Y) * Scale; }

        FBox2D Bounds(float X, float Y, float Width, float Height) const
        {
            return FBox2D(Position(X, Y), Position(X + Width, Y + Height));
        }

        FBox2D Upgrade(int32 Index) const { return Bounds(32, 103 + Index * 67, 656, 59); }
        FBox2D Zone(int32 Index) const { return Bounds(32 + Index * 166, 344, 158, 57); }
        FBox2D Deploy() const { return Bounds(444, 427, 244, 43); }

        FVector2D Origin;
        float Scale = 1.f;
    };

    const TCHAR* UpgradeLabel(int32 Index)
    {
        switch (Index)
        {
        case 0: return TEXT("AIM LOCK");
        case 1: return TEXT("ESP");
        default: return TEXT("RIFLE");
        }
    }
}

void ACSArenaHUD::DrawCustomization(const ACSPlayer& Player)
{
    const FLoadoutLayout Layout(FVector2D(Canvas->ClipX, Canvas->ClipY));
    auto Box = [this](const FBox2D& Area, const FLinearColor& Color)
    {
        const FVector2D Size = Area.GetSize();
        DrawRect(Color, Area.Min.X, Area.Min.Y, Size.X, Size.Y);
    };
    auto Label = [this, &Layout](const FString& Message, float X, float Y, const FLinearColor& Color, float Scale = 1.f)
    {
        const FVector2D P = Layout.Position(X, Y);
        DrawTextSmall(Message, P.X, P.Y, Color, Scale * Layout.Scale);
    };

    DrawRect(FLinearColor(0.013f, 0.024f, 0.03f, 0.74f), 0, 0, Canvas->ClipX, Canvas->ClipY);
    Box(Layout.Bounds(0, 0, MenuWidth, MenuHeight), Surface);
    Box(Layout.Bounds(0, 0, MenuWidth, 3), Signal);
    Label(TEXT("CROSS SIGNAL"), 32, 19, Signal, 1.f);
    Label(TEXT("CUSTOMIZE LOADOUT"), 32, 42, Text, 2.45f);
    const FString Credits = FString::Printf(TEXT("%02d UPGRADE %s"), Player.UpgradePoints,
        Player.UpgradePoints == 1 ? TEXT("CREDIT") : TEXT("CREDITS"));
    Label(Credits, 522, 23, Player.UpgradePoints > 0 ? Gold : Subtle, 1.12f);

    const int32 Tiers[] = {Player.AimTier, Player.SignalTier, Player.WeaponTier};
    for (int32 I = 0; I < UE_ARRAY_COUNT(Tiers); ++I)
    {
        const int32 Tier = Tiers[I];
        const float Y = 103 + I * 67;
        const bool bMax = Tier >= CSCombat::MaxTier;
        const bool bBuy = !bMax && Player.UpgradePoints > 0;
        Box(Layout.Upgrade(I), Card);
        Box(Layout.Bounds(32, Y, 3, 59), bBuy ? Signal : Line);
        Label(FString::Printf(TEXT("%d"), I + 1), 51, Y + 18, Signal, 1.55f);
        Label(FString::Printf(TEXT("%s   LV %d/%d"), UpgradeLabel(I), Tier + 1, CSCombat::MaxTier + 1),
            86, Y + 9, Text, 1.27f);

        FString Stats;
        if (I == 0) Stats = FString::Printf(TEXT("%.2fs lock   /   %.0fm acquisition"), Player.GetLockSeconds(Player.LockZone), CSCombat::LockRange(Tier) / 100.f);
        if (I == 1) Stats = FString::Printf(TEXT("Always on   /   %.0fm through cover"), CSCombat::PlayerEspRange(Tier) / 100.f);
        if (I == 2) Stats = FString::Printf(TEXT("%.0f base damage   /   %.1f shots per second"), CSCombat::WeaponDamage(Tier), 1.f / CSCombat::WeaponShotInterval(Tier));
        Label(Stats, 86, Y + 34, Subtle);

        const TCHAR* Action = bMax ? TEXT("MAX LEVEL") : bBuy ? TEXT("UPGRADE  /  1 CREDIT") : TEXT("NEED 1 CREDIT");
        Box(Layout.Bounds(507, Y + 14, 164, 31), bBuy ? Signal : Surface);
        Label(Action, 518, Y + 22, bBuy ? ButtonText : Subtle, 0.94f);
    }

    Label(TEXT("AIM POINT"), 32, 312, Text, 1.29f);
    Label(TEXT("Q cycles your unlocked points during a match"), 173, 317, Subtle, 0.92f);
    for (int32 I = 0; I <= CSCombat::MaxTier; ++I)
    {
        const ECSLockZone Zone = static_cast<ECSLockZone>(I);
        const bool bActive = Zone == Player.LockZone;
        const bool bUnlocked = Player.IsZoneUnlocked(Zone);
        const float X = 32 + I * 166;
        Box(Layout.Zone(I), bActive ? Signal : Card);
        Label(ACSPlayer::ZoneLabel(Zone), X + 12, 351, bActive ? ButtonText : bUnlocked ? Text : Subtle, 1.21f);
        const FString Status = bActive ? TEXT("SELECTED") : bUnlocked ? TEXT("AVAILABLE") : FString::Printf(TEXT("REQUIRES AIM LV %d"), I + 1);
        Label(Status, X + 12, 377, bActive ? ButtonText : Subtle, 0.83f);
    }

    Box(Layout.Bounds(32, 420, 656, 1), Line);
    Label(TEXT("Earn one credit every two kills."), 32, 437, Text);
    Label(TEXT("Loadout and credits save between runs."), 32, 456, Subtle, 0.93f);
    Box(Layout.Deploy(), Signal);
    Label(TEXT("ENTER   DEPLOY"), 467, 437, ButtonText, 1.43f);
}

void ACSArenaHUD::HandleCustomizationClick(ACSPlayer& Player)
{
    if (!PlayerOwner) return;

    float X = 0.f;
    float Y = 0.f;
    if (!PlayerOwner->GetMousePosition(X, Y)) return;
    int32 Width = 0;
    int32 Height = 0;
    PlayerOwner->GetViewportSize(Width, Height);
    const FLoadoutLayout Layout(FVector2D(Width, Height));
    const FVector2D Mouse(X, Y);
    if (Layout.Deploy().IsInside(Mouse))
    {
        Player.DeployOrCustomize();
        return;
    }

    for (int32 Index = 0; Index <= CSCombat::MaxTier; ++Index)
    {
        if (Index < 3 && Layout.Upgrade(Index).IsInside(Mouse))
        {
            Player.PurchaseUpgrade(static_cast<ECSUpgradeTrack>(Index));
            return;
        }
        if (Layout.Zone(Index).IsInside(Mouse))
        {
            Player.SelectLockZone(static_cast<ECSLockZone>(Index));
            return;
        }
    }
}

void ACSArenaHUD::DrawStreak(const ACSPlayer& Player, float CenterX, float Time)
{
    const float Remaining = Player.StreakBannerUntil - Time;
    if (Remaining <= 0.f) return;

    const float Age = CSCombat::StreakBannerSeconds - Remaining;
    const float Reveal = FMath::SmoothStep(0.f, 0.22f, Age);
    const float Fade = FMath::Clamp(Remaining / 0.33f, 0.f, 1.f);
    const float X = CenterX - 181.f;
    const float Y = 35.f - (1.f - Reveal) * 17.f;
    const FLinearColor Accent(Gold.R, Gold.G, Gold.B, Fade);
    DrawRect(FLinearColor(Surface.R, Surface.G, Surface.B, 0.97f * Fade), X, Y, 362.f, 73.f);
    DrawRect(Accent, X, Y, 362.f * Remaining / CSCombat::StreakBannerSeconds, 3.f);
    DrawRect(Accent, X + 12, Y + 16, 4.f, 41.f);
    DrawTextSmall(FString::Printf(TEXT("%d KILL STREAK"), Player.LastStreak), X + 26, Y + 9, Accent, 2.f);
    const TCHAR* Reward = Player.LastStreak == CSCombat::QuickReloadStreak
        ? TEXT("QUICK RELOAD EARNED") : TEXT("ESP RANGE BOOSTED FOR 8 SECONDS");
    DrawTextSmall(Reward, X + 27, Y + 45, FLinearColor(Text.R, Text.G, Text.B, Fade), 1.04f);
}
