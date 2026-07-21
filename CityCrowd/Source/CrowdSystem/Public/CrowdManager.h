#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CrowdSystemParameters.h"
#include "CrowdManager.generated.h"

class UMassCrowdSubsystem;
class UMassEntityCrowdProcessor;
class ACrowdNPC;
class ACrowdVehicle;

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
	int32 LOD0Count = 0;	// 近景 NPC

	UPROPERTY(BlueprintReadOnly)
	int32 LOD1Count = 0;	// 中景 NPC

	UPROPERTY(BlueprintReadOnly)
	int32 LOD2Count = 0;	// 远景 NPC

	UPROPERTY(BlueprintReadOnly)
	float AverageFPS = 0.0f;

	UPROPERTY(BlueprintReadOnly)
	ETimeOfDay CurrentTimeOfDay = ETimeOfDay::MorningRush;

	/** 商业区NPC数 */
	UPROPERTY(BlueprintReadOnly)
	int32 CommercialNPCs = 0;

	/** 住宅区NPC数 */
	UPROPERTY(BlueprintReadOnly)
	int32 ResidentialNPCs = 0;

	/** 工业区NPC数 */
	UPROPERTY(BlueprintReadOnly)
	int32 IndustrialNPCs = 0;

	/** 公园NPC数 */
	UPROPERTY(BlueprintReadOnly)
	int32 ParkNPCs = 0;

	/** 池使用率 */
	UPROPERTY(BlueprintReadOnly)
	float PoolUtilization = 0.0f;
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

	// ---- Mass Entity 集成 ----

	/** 获取Mass Crowd子系统 */
	UFUNCTION(BlueprintCallable, Category = "Crowd|Mass")
	UMassCrowdSubsystem* GetMassCrowdSubsystem() const { return MassCrowdSubsystem; }

	/** 是否启用了Mass Entity */
	UFUNCTION(BlueprintCallable, Category = "Crowd|Mass")
	bool IsMassEntityEnabled() const;

	/** 在指定区域生成NPC */
	UFUNCTION(BlueprintCallable, Category = "Crowd|Spawn")
	int32 SpawnNPCsInRegion(const FVector& Center, float Radius, int32 Count, uint8 DistrictType = 0);

	/** 在道路上生成车辆 */
	UFUNCTION(BlueprintCallable, Category = "Crowd|Spawn")
	int32 SpawnVehiclesOnRoad(const TArray<FVector>& RoadPoints, int32 Count);

	/** 清理指定区域的实体 */
	UFUNCTION(BlueprintCallable, Category = "Crowd|Despawn")
	void ClearRegion(const FVector& Center, float Radius);

	// ---- 性能监控 ----

	/** 获取当前FPS */
	UFUNCTION(BlueprintCallable, Category = "Crowd|Performance")
	float GetCurrentFPS() const;

	/** 获取各LOD级别实体数 */
	UFUNCTION(BlueprintCallable, Category = "Crowd|Performance")
	void GetEntityCountsPerLOD(int32& OutLOD0, int32& OutLOD1, int32& OutLOD2, int32& OutCulled) const;

	/** 设置性能目标FPS */
	UFUNCTION(BlueprintCallable, Category = "Crowd|Performance")
	void SetTargetFPS(float TargetFPS);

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

	/** 更新区域密度 */
	void UpdateDistrictDensity(float DeltaTime);

	/** 更新性能统计 */
	void UpdatePerformanceMonitor(float DeltaTime);

	/** 初始化Mass Entity子系统 */
	void InitializeMassEntitySystem();

private:
	/** 当前游戏时间（0-24小时） */
	float CurrentGameTime = 8.0f;

	/** 游戏内累计时间 */
	float GameTimeAccumulator = 0.0f;

	/** 是否正在运行 */
	bool bIsRunning = false;

	/** 人群统计 */
	FCrowdStats Stats;

	// ---- Mass Entity 集成 ----

	/** Mass Crowd子系统引用 */
	UPROPERTY()
	TObjectPtr<UMassCrowdSubsystem> MassCrowdSubsystem;

	/** Mass Entity处理器 */
	UPROPERTY()
	TObjectPtr<UMassEntityCrowdProcessor> MassProcessor;

	/** 是否使用Mass Entity */
	UPROPERTY(EditAnywhere, Category = "Crowd|Mass")
	bool bUseMassEntity = true;

	/** 是否已初始化Mass系统 */
	bool bMassEntityInitialized = false;

	// ---- 性能监控 ----

	/** 目标FPS */
	float TargetFrameRate = 30.0f;

	/** FPS采样时间累计 */
	float FPSSampleTimer = 0.0f;

	/** FPS样本数 */
	int32 FPSSampleCount = 0;

	/** FPS累计值 */
	float FPSAccumulator = 0.0f;

	/** 性能自适应 - 低FPS时减少实体数 */
	bool bAdaptivePerformance = true;

	/** 性能自适应最小比例 */
	float AdaptiveMinRatio = 0.3f;

	/** 当前自适应比例 */
	float CurrentAdaptiveRatio = 1.0f;

	/** 生成位置缓存 */
	TArray<FVector> CachedSpawnLocations;
};
