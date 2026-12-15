#pragma once

#include "CoreMinimal.h"

namespace CSCombat
{
    constexpr int32 MaxHealth = 100;
    constexpr int32 MagazineSize = 18;
    constexpr int32 MaxTier = 3;
    constexpr int32 DefeatsPerUpgrade = 2;
    constexpr int32 WaveSize = 3;
    constexpr int32 QuickReloadStreak = 3;
    constexpr int32 EspBoostStreak = 5;
    constexpr float QuickReloadSeconds = 0.66f;
    constexpr float StreakEspBonus = 500.f;
    constexpr float StreakEspSeconds = 8.f;
    constexpr float StreakBannerSeconds = 3.1f;
    inline float WeaponShotInterval(int32 Tier) { return 0.14f - 0.012f * Tier; }
    inline float WeaponDamage(int32 Tier) { return 34.f + 4.f * Tier; }
    constexpr float ReloadTime = 1.15f;
    constexpr float DodgeDuration = 0.48f;
    constexpr float DodgeCooldown = 1.6f;
    constexpr float ShotRange = 6000.f;

    inline float LockSeconds(int32 Tier) { return 0.38f - 0.10f * Tier; }
    inline float LockRange(int32 Tier) { return 1900.f + 300.f * Tier; }
    inline float ScanRange(int32 Tier) { return 2200.f + 400.f * Tier; }
    inline float PlayerEspRange(int32 Tier) { return 2600.f + 400.f * Tier; }
    inline float ScanSeconds(int32 Tier) { return 0.95f + 0.35f * Tier; }
}
