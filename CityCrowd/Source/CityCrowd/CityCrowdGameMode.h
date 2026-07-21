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

    /** 是否自动启动城市生成 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CityCrowd")
    bool bAutoStartGeneration = true;

    /** 是否自动启动人群模拟 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CityCrowd")
    bool bAutoStartCrowd = true;

protected:
    /** 初始化城市 */
    void InitializeCity();

    /** 初始化人群 */
    void InitializeCrowd();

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
};
