#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "MassEntityTypes.h"
#include "MassCrowdSubsystem.generated.h"

struct FMassCrowdFragment;
class UMassEntityCrowdProcessor;
class ACrowdManager;
class ACrowdNPC;
class ACrowdVehicle;
class UNavigationSystemV1;

/** 实体池条目 */
USTRUCT()
struct CROWDSYSTEM_API FCrowdEntityPoolEntry
{
	GENERATED_BODY()

	/** Mass实体句柄 */
	UPROPERTY()
	FMassEntityHandle EntityHandle;

	/** 对应Actor（如果存在） */
	UPROPERTY()
	TWeakObjectPtr<AActor> LinkedActor;

	/** 实体类型：0=NPC, 1=Vehicle */
	UPROPERTY()
	uint8 EntityType = 0;

	/** 是否已分配 */
	UPROPERTY()
	bool bIsAllocated = false;

	/** 生成时间 */
	UPROPERTY()
	float SpawnTime = 0.0f;

	/** 上次活跃时间 */
	UPROPERTY()
	float LastActiveTime = 0.0f;
};

/** 区域密度信息 */
USTRUCT(BlueprintType)
struct CROWDSYSTEM_API FDistrictDensityInfo
{
	GENERATED_BODY()

	/** 区域类型 */
	UPROPERTY(BlueprintReadOnly)
	uint8 DistrictType = 0;

	/** 当前NPC数量 */
	UPROPERTY(BlueprintReadOnly)
	int32 CurrentNPCCount = 0;

	/** 目标NPC数量 */
	UPROPERTY(BlueprintReadOnly)
	int32 TargetNPCCount = 0;

	/** 密度倍数 */
	UPROPERTY(BlueprintReadOnly)
	float DensityMultiplier = 1.0f;
};

/** 性能统计数据 */
USTRUCT(BlueprintType)
struct CROWDSYSTEM_API FCrowdPerformanceStats
{
	GENERATED_BODY()

	/** 当前FPS */
	UPROPERTY(BlueprintReadOnly)
	float CurrentFPS = 0.0f;

	/** 平均FPS */
	UPROPERTY(BlueprintReadOnly)
	float AverageFPS = 0.0f;

	/** 最小FPS */
	UPROPERTY(BlueprintReadOnly)
	float MinFPS = 999.0f;

	/** 每LOD级别实体数 */
	UPROPERTY(BlueprintReadOnly)
	TMap<uint8, int32> EntitiesPerLOD;

	/** 处理器耗时（ms） */
	UPROPERTY(BlueprintReadOnly)
	float ProcessorTimeMs = 0.0f;

	/** 总实体数 */
	UPROPERTY(BlueprintReadOnly)
	int32 TotalEntities = 0;

	/** 活跃实体数 */
	UPROPERTY(BlueprintReadOnly)
	int32 ActiveEntities = 0;

	/** 池容量 */
	UPROPERTY(BlueprintReadOnly)
	int32 PoolCapacity = 0;
};

/**
 * Mass Crowd Subsystem
 * 世界子系统，管理Mass Entity的生成、销毁和实体池
 */
UCLASS()
class CROWDSYSTEM_API UMassCrowdSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	// ---- Spawn / Despawn API ----

	/** 在指定位置生成一个NPC */
	UFUNCTION(BlueprintCallable, Category = "Crowd|Spawn")
	bool SpawnNPC(const FVector& Location, uint8 Profession = 0);

	/** 在指定位置批量生成NPC */
	UFUNCTION(BlueprintCallable, Category = "Crowd|Spawn")
	int32 SpawnNPCBatch(const TArray<FVector>& Locations, uint8 Profession = 0);

	/** 在指定位置生成一个车辆 */
	UFUNCTION(BlueprintCallable, Category = "Crowd|Spawn")
	bool SpawnVehicle(const FVector& Location, const FVector& ForwardDirection);

	/** 在指定位置批量生成车辆 */
	UFUNCTION(BlueprintCallable, Category = "Crowd|Spawn")
	int32 SpawnVehicleBatch(const TArray<FVector>& Locations);

	/** 销毁指定实体 */
	UFUNCTION(BlueprintCallable, Category = "Crowd|Despawn")
	bool DespawnEntity(FMassEntityHandle EntityHandle);

	/** 销毁指定区域内的所有实体 */
	UFUNCTION(BlueprintCallable, Category = "Crowd|Despawn")
	int32 DespawnEntitiesInRadius(const FVector& Center, float Radius);

	/** 销毁所有实体 */
	UFUNCTION(BlueprintCallable, Category = "Crowd|Despawn")
	void DespawnAllEntities();

	// ---- 查询 API ----

	/** 获取指定区域内的实体数量 */
	UFUNCTION(BlueprintCallable, Category = "Crowd|Query")
	int32 GetEntityCountInRadius(const FVector& Center, float Radius) const;

	/** 获取总活跃实体数 */
	UFUNCTION(BlueprintCallable, Category = "Crowd|Query")
	int32 GetTotalActiveEntityCount() const;

	/** 获取区域密度信息 */
	UFUNCTION(BlueprintCallable, Category = "Crowd|Query")
	void GetDistrictDensityInfo(TArray<FDistrictDensityInfo>& OutInfo) const;

	/** 获取性能统计 */
	UFUNCTION(BlueprintCallable, Category = "Crowd|Query")
	FCrowdPerformanceStats GetPerformanceStats() const;

	// ---- 配置 ----

	/** 设置人群管理器 */
	void SetCrowdManager(ACrowdManager* InManager);

	/** 设置最大池容量 */
	UFUNCTION(BlueprintCallable, Category = "Crowd|Config")
	void SetMaxPoolCapacity(int32 MaxCapacity);

	/** 获取池容量 */
	UFUNCTION(BlueprintCallable, Category = "Crowd|Config")
	int32 GetPoolCapacity() const { return MaxPoolSize; }

	/** 是否启用了Mass Entity */
	UFUNCTION(BlueprintCallable, Category = "Crowd|Config")
	bool IsMassEntityEnabled() const { return bMassEntityEnabled; }

protected:
	/** 从池中获取或创建新实体 */
	FMassEntityHandle AcquireEntityFromPool(uint8 EntityType);

	/** 将实体归还到池中 */
	void ReleaseEntityToPool(FMassEntityHandle EntityHandle);

	/** 创建实体池 */
	void InitializeEntityPool();

	/** 更新区域密度 */
	void UpdateDistrictDensities(float DeltaTime);

	/** 更新性能统计 */
	void UpdatePerformanceStats(float DeltaTime);

	/** 回收闲置实体 */
	void RecycleIdleEntities(float DeltaTime);

private:
	/** 实体池 */
	UPROPERTY()
	TArray<FCrowdEntityPoolEntry> EntityPool;

	/** 最大池大小 */
	UPROPERTY()
	int32 MaxPoolSize = 10000;

	/** 是否已初始化池 */
	bool bPoolInitialized = false;

	/** 是否启用Mass Entity */
	bool bMassEntityEnabled = true;

	/** 人群管理器引用 */
	TWeakObjectPtr<ACrowdManager> CrowdManagerRef;

	/** Mass处理器引用 */
	TWeakObjectPtr<UMassEntityCrowdProcessor> MassProcessor;

	/** 导航系统引用 */
	TWeakObjectPtr<UNavigationSystemV1> NavigationSystem;

	/** 区域密度信息 */
	UPROPERTY()
	TArray<FDistrictDensityInfo> DistrictDensities;

	/** 性能统计 */
	FCrowdPerformanceStats PerfStats;

	/** 闲置实体超时（秒） */
	float IdleEntityTimeout = 30.0f;

	/** FPS采样间隔 */
	float FPSSampleInterval = 1.0f;

	/** FPS采样累计时间 */
	float FPSSampleAccumulator = 0.0f;

	/** FPS采样计数 */
	int32 FPSSampleCount = 0;

	/** FPS累计值 */
	float FPSSum = 0.0f;

	/** 上一帧时间 */
	float LastFrameTime = 0.0f;

	/** 实体生成冷却时间 */
	float SpawnCooldown = 0.0f;

	/** 每帧最大生成数 */
	int32 MaxSpawnsPerFrame = 50;
};
