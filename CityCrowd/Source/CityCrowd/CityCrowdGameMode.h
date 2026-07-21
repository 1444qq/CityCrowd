#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CityCrowdGameMode.generated.h"

class ACityGeneratorManager;
class ACrowdManager;
class ADailyCycleSystem;
class ANavMeshGenerator;

UCLASS()
class CITYCROWD_API ACityCrowdGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ACityCrowdGameMode();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

    /** 获取城市生成管理器 */
    UFUNCTION(BlueprintCallable, Category = "CityCrowd")
    ACityGeneratorManager* GetCityGenerator() const { return CityGenerator; }

    /** 获取人群管理器 */
    UFUNCTION(BlueprintCallable, Category = "CityCrowd")
    ACrowdManager* GetCrowdManager() const { return CrowdManager; }

    /** 获取日常循环系统 */
    UFUNCTION(BlueprintCallable, Category = "CityCrowd")
    ADailyCycleSystem* GetDailyCycle() const { return DailyCycle; }

    /** 是否自动启动城市生成 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CityCrowd")
    bool bAutoStartGeneration = true;

    /** 是否自动启动人群模拟 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CityCrowd")
    bool bAutoStartCrowd = true;

    /** 是否启用飞行模式（用于验收俯瞰） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CityCrowd")
    bool bStartInFlyMode = false;

    // 默认类设置
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Classes")
    TSubclassOf<APlayerController> PlayerControllerClass;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Classes")
    TSubclassOf<APawn> DefaultPawnClass;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Classes")
    TSubclassOf<AHUD> HUDClass;

protected:
    /** 初始化城市 */
    void InitializeCity();

    /** 城市生成完成后初始化人群 */
    UFUNCTION()
    void OnCityGenerationComplete(bool bSuccess);

    /** 更新HUD数据 */
    void UpdateHUD();

    /** 城市生成器 */
    UPROPERTY()
    ACityGeneratorManager* CityGenerator;

    /** 人群管理器 */
    UPROPERTY()
    ACrowdManager* CrowdManager;

    /** 日常循环系统 */
    UPROPERTY()
    ADailyCycleSystem* DailyCycle;

    /** 导航网格生成器 */
    UPROPERTY()
    ANavMeshGenerator* NavMeshGen;

    /** 游戏是否已初始化完成 */
    bool bGameInitialized = false;
};
