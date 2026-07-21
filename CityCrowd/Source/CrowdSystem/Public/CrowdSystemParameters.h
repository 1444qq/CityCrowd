#pragma once

#include "CoreMinimal.h"
#include "CrowdSystemParameters.generated.h"

/** NPC 职业类型 */
UENUM(BlueprintType)
enum class ENPCProfession : uint8
{
    OfficeWorker  UMETA(DisplayName = "上班族"),
    ShopWorker    UMETA(DisplayName = "店员"),
    Student       UMETA(DisplayName = "学生"),
    Tourist       UMETA(DisplayName = "游客"),
    Resident      UMETA(DisplayName = "居民"),
    Driver        UMETA(DisplayName = "司机"),
    Police        UMETA(DisplayName = "警察"),
    Construction  UMETA(DisplayName = "建筑工人")
};

/** NPC 活动状态 */
UENUM(BlueprintType)
enum class ENPCActivityState : uint8
{
    Idle          UMETA(DisplayName = "空闲"),
    Walking       UMETA(DisplayName = "行走"),
    Waiting       UMETA(DisplayName = "等待"),
    Interacting   UMETA(DisplayName = "交互"),
    Commuting     UMETA(DisplayName = "通勤"),
    Working       UMETA(DisplayName = "工作"),
    Shopping      UMETA(DisplayName = "购物"),
    Resting       UMETA(DisplayName = "休息"),
    Socializing   UMETA(DisplayName = "社交")
};

/** 游戏内时间段 */
UENUM(BlueprintType)
enum class ETimeOfDay : uint8
{
    EarlyMorning  UMETA(DisplayName = "清晨 (05:00-08:00)"),
    MorningRush   UMETA(DisplayName = "早高峰 (08:00-10:00)"),
    LateMorning   UMETA(DisplayName = "上午 (10:00-12:00)"),
    Lunch         UMETA(DisplayName = "午餐 (12:00-14:00)"),
    Afternoon     UMETA(DisplayName = "下午 (14:00-17:00)"),
    EveningRush   UMETA(DisplayName = "晚高峰 (17:00-19:00)"),
    Evening       UMETA(DisplayName = "傍晚 (19:00-22:00)"),
    Night         UMETA(DisplayName = "夜晚 (22:00-05:00)")
};

/** 人群系统参数 */
USTRUCT(BlueprintType)
struct CROWDSYSTEM_API FCrowdSystemParameters
{
    GENERATED_BODY()

    /** 最大NPC数量 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Population")
    int32 MaxNPCCount = 10000;

    /** NPC生成密度（每平方公里） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Population")
    float NPCDensityPerSqKm = 2000.0f;

    /** 最大车辆数量 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Vehicles")
    int32 MaxVehicleCount = 2000;

    /** 行人速度（cm/s） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Movement")
    float PedestrianWalkSpeed = 140.0f;

    /** 跑步速度（cm/s） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Movement")
    float PedestrianRunSpeed = 400.0f;

    /** 车辆城市速度（km/h） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Vehicles")
    float VehicleCitySpeed = 50.0f;

    /** 车辆高速速度（km/h） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Vehicles")
    float VehicleHighwaySpeed = 90.0f;

    /** NPC视距（cm），超出此距离的NPC进入LOD */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|LOD")
    float NPCLODDistance = 5000.0f;

    /** 游戏内一天长度（真实秒数） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Time")
    float DayLengthSeconds = 1200.0f;

    /** 游戏内当前时间（0-24小时） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Time")
    float CurrentTimeOfDay = 8.0f;

    /** 是否启用日常循环 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Time")
    bool bEnableDailyCycle = true;

    /** 是否启用群体行为 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Group")
    bool bEnableGroupBehavior = true;

    /** 最大群体大小 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Group")
    int32 MaxGroupSize = 5;

    /** 早高峰NPC占比 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Schedule")
    float MorningRushRatio = 0.8f;

    /** 晚高峰NPC占比 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Schedule")
    float EveningRushRatio = 0.7f;

    /** 夜间NPC占比 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Schedule")
    float NightRatio = 0.15f;

    /** 商业区NPC密度倍数 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Density")
    float CommercialDensityMultiplier = 1.5f;

    /** 住宅区NPC密度倍数 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Density")
    float ResidentialDensityMultiplier = 1.0f;

    /** 工业区NPC密度倍数 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Density")
    float IndustrialDensityMultiplier = 0.5f;

    /** 公园NPC密度倍数 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd|Density")
    float ParkDensityMultiplier = 0.8f;
};
