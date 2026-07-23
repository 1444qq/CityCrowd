#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CrowdSystemParameters.h"
#include "CityGenerationParameters.h"
#include "DailyCycleSystem.generated.h"

/** NPC日常活动 */
USTRUCT(BlueprintType)
struct CROWDSYSTEM_API FDailyActivity
{
    GENERATED_BODY()

    /** 活动名称 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FString ActivityName;

    /** 开始时间（0-24） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float StartTime;

    /** 结束时间（0-24） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float EndTime;

    /** 活动状态 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    ENPCActivityState ActivityState;

    /** 目标区域类型 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    ECityDistrictType TargetDistrictType;

    /** 是否必须执行 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    bool bMandatory = true;
};

/** 职业日常安排 */
USTRUCT(BlueprintType)
struct CROWDSYSTEM_API FProfessionSchedule
{
    GENERATED_BODY()

    /** 职业 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    ENPCProfession Profession;

    /** 日常活动列表 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TArray<FDailyActivity> Activities;
};

/** 日常循环系统 - 管理NPC的日常作息 */
UCLASS(BlueprintType)
class CROWDSYSTEM_API ADailyCycleSystem : public AActor
{
    GENERATED_BODY()

public:
    ADailyCycleSystem();

    /** 获取指定职业的当前活动 */
    UFUNCTION(BlueprintCallable, Category = "Daily Cycle")
    FDailyActivity GetCurrentActivity(ENPCProfession Profession, float CurrentTime) const;

    /** 获取指定职业的日程 */
    UFUNCTION(BlueprintCallable, Category = "Daily Cycle")
    FProfessionSchedule GetSchedule(ENPCProfession Profession) const;

    /** 初始化默认日程 */
    UFUNCTION(BlueprintCallable, Category = "Daily Cycle")
    void InitializeDefaultSchedules();

    /** 自定义日程 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Daily Cycle")
    TArray<FProfessionSchedule> CustomSchedules;

protected:
    virtual void BeginPlay() override;

private:
    /** 创建上班族日程 */
    FProfessionSchedule CreateOfficeWorkerSchedule();

    /** 创建学生日程 */
    FProfessionSchedule CreateStudentSchedule();

    /** 创建游客日程 */
    FProfessionSchedule CreateTouristSchedule();

    /** 创建居民日程 */
    FProfessionSchedule CreateResidentSchedule();

    /** 所有职业日程 */
    UPROPERTY()
    TArray<FProfessionSchedule> AllSchedules;
};
