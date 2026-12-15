#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "CSArena.generated.h"

class ACSBot;
class ACSPlayer;
class UMaterialInterface;
class UStaticMesh;

UCLASS()
class ACSArenaMode final : public AGameModeBase
{
    GENERATED_BODY()

public:
    ACSArenaMode();
    void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
    void StartPlay() override;
    void BotDefeated(ACSBot* Bot);
    void BeginRun();
    int32 Wave = 1;
    TArray<TWeakObjectPtr<ACSBot>> Bots;

private:
    UPROPERTY()
    TObjectPtr<UStaticMesh> Cube;

    UPROPERTY()
    TObjectPtr<UMaterialInterface> BaseMaterial;

    TArray<FVector> BotSpawns;
    FTimerHandle WaveTimer;
    bool bSkipCustomization = false;
    bool bRunStarted = false;
    void BuildArena();
    void SpawnWave();
    void StartNextWave();
    void RunSmokeTest();
    void AddBlock(const FVector& Center, const FVector& Dimensions, const FLinearColor& Color, bool bSolid = true, UMaterialInterface* SurfaceMaterial = nullptr);
};

UCLASS()
class ACSArenaHUD final : public AHUD
{
    GENERATED_BODY()

public:
    void DrawHUD() override;
    void HandleCustomizationClick(ACSPlayer& Player);

private:
    void DrawEnemyIndicators();
    void DrawCustomization(const ACSPlayer& Player);
    void DrawStreak(const ACSPlayer& Player, float CenterX, float Time);
    void DrawTextSmall(const FString& Label, float X, float Y, const FLinearColor& Color, float Scale = 1.f);
};
