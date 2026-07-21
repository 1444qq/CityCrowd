#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CrowdSystemParameters.h"
#include "CrowdManager.generated.h"

/** 人群统计 */
USTRUCT(BlueprintType)
struct CROWDSYSTEM_API FCrowdStats
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    int32 ActiveNPCs = 0;

    UPROPERTY(BlueprintReadOnly)
    int32 ActiveVehicles = 0;

    UPROPERTY(BlueprintReadOnly)
    int32 NPCsInView = 0;

    UPROPERTY(BlueprintReadOnly)
    int32 LOD0Count = 0;    // 近景 NPC

    UPROPERTY(BlueprintReadOnly)
    int32 LOD1Count = 0;    // 中景 NPC

    UPROPERTY(BlueprintReadOnly)
    int32 LOD2Count = 0;    // 远景 NPC

    UPROPERTY(BlueprintReadOnly)
    float AverageFPS = 0.0f;

    UPROPERTY(BlueprintReadOnly)
    ETimeOfDay CurrentTimeOfDay = ETimeOfDay::MorningRush;
};

/** 人群管理器 - 管理城市中所有NPC和车辆 */
UCLASS(BlueprintType)
class CROWDSYSTEM_API ACrowdManager : public AActor
{
    GENERATED_BODY()

public:
    ACrowdManager();

    virtual void Tick(float DeltaTime) override;

    /** 初始化人群系统 */
    UFUNCTION(BlueprintCallable, Category = "Crowd")
    void InitializeCrowd(const FCrowdSystemParameters& Params);

    /** 启动人群系统 */
    UFUNCTION(BlueprintCallable, Category = "Crowd")
    void StartCrowdSimulation();

    /** 停止人群系统 */
    UFUNCTION(BlueprintCallable, Category = "Crowd")
    void StopCrowdSimulation();

    /** 获取人群统计 */
    UFUNCTION(BlueprintCallable, Category = "Crowd")
    FCrowdStats GetCrowdStats() const { return Stats; }

    /** 获取当前时间段 */
    UFUNCTION(BlueprintCallable, Category = "Crowd")
    ETimeOfDay GetCurrentTimeOfDay() const;

    /** 获取当前游戏时间 */
    UFUNCTION(BlueprintCallable, Category = "Crowd")
    float GetCurrentGameTime() const { return CurrentGameTime; }

    /** 设置游戏时间 */
    UFUNCTION(BlueprintCallable, Category = "Crowd")
    void SetGameTime(float Time);

    /** 人群参数 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd")
    FCrowdSystemParameters CrowdParams;

protected:
    virtual void BeginPlay() override;

    /** 更新日常循环 */
    void UpdateDailyCycle(float DeltaTime);

    /** 更新NPC生成/销毁 */
    void UpdateNPCPopulation(float DeltaTime);

    /** 更新车辆生成/销毁 */
    void UpdateVehiclePopulation(float DeltaTime);

    /** 获取当前时间的NPC活跃比例 */
    float GetActiveNPCRatio() const;

    /** 获取当前时间的车辆活跃比例 */
    float GetActiveVehicleRatio() const;

    /** 当前游戏时间（0-24小时） */
    float CurrentGameTime = 8.0f;

    /** 游戏内累计时间 */
    float GameTimeAccumulator = 0.0f;

    /** 是否正在运行 */
    bool bIsRunning = false;

    /** 人群统计 */
    FCrowdStats Stats;
};
