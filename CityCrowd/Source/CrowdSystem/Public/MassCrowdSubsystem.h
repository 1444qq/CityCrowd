#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "MassCrowdSubsystem.generated.h"

class ACrowdManager;
class ACrowdNPC;
class ACrowdVehicle;

/** Mass 人群运行时统计。 */
USTRUCT(BlueprintType)
struct CROWDSYSTEM_API FCrowdPerformanceStats
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    float CurrentFPS = 0.0f;

    UPROPERTY(BlueprintReadOnly)
    float AverageFPS = 0.0f;

    UPROPERTY(BlueprintReadOnly)
    int32 ActiveNPCs = 0;

    UPROPERTY(BlueprintReadOnly)
    int32 ActiveVehicles = 0;

    UPROPERTY(BlueprintReadOnly)
    int32 TotalActiveEntities = 0;
};

/**
 * CityCrowd Mass 运行时子系统。
 *
 * - MassEntity 负责数据导向的实体处理（UMassEntityCrowdProcessor）。
 * - 本子系统负责将近景行人和车辆 Actor 池与城市逻辑对接。
 *
 * 该职责分离避免直接调用 MassCrowd 的私有/实验性模板 API，从而兼容 UE 5.8。
 */
UCLASS()
class CROWDSYSTEM_API UMassCrowdSubsystem : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;
    virtual bool IsTickable() const override { return !IsTemplate(); }

    UFUNCTION(BlueprintCallable, Category = "Crowd|Spawn")
    bool SpawnNPC(const FVector& Location, uint8 Profession = 0);

    UFUNCTION(BlueprintCallable, Category = "Crowd|Spawn")
    int32 SpawnNPCBatch(const TArray<FVector>& Locations, uint8 Profession = 0);

    UFUNCTION(BlueprintCallable, Category = "Crowd|Spawn")
    bool SpawnVehicle(const FVector& Location, const FVector& ForwardDirection);

    UFUNCTION(BlueprintCallable, Category = "Crowd|Spawn")
    int32 SpawnVehicleBatch(const TArray<FVector>& Locations);

    UFUNCTION(BlueprintCallable, Category = "Crowd|Despawn")
    int32 DespawnEntitiesInRadius(const FVector& Center, float Radius);

    UFUNCTION(BlueprintCallable, Category = "Crowd|Despawn")
    void DespawnAllEntities();

    UFUNCTION(BlueprintCallable, Category = "Crowd|Query")
    int32 GetEntityCountInRadius(const FVector& Center, float Radius) const;

    UFUNCTION(BlueprintCallable, Category = "Crowd|Query")
    int32 GetTotalActiveEntityCount() const;

    UFUNCTION(BlueprintCallable, Category = "Crowd|Query")
    FCrowdPerformanceStats GetPerformanceStats() const { return PerformanceStats; }

    void SetCrowdManager(ACrowdManager* InManager);

    UFUNCTION(BlueprintCallable, Category = "Crowd|Config")
    void SetMaxPoolCapacity(int32 InMaxPoolSize);

    UFUNCTION(BlueprintCallable, Category = "Crowd|Config")
    int32 GetPoolCapacity() const { return MaxPoolSize; }

    UFUNCTION(BlueprintCallable, Category = "Crowd|Config")
    bool IsMassEntityEnabled() const { return true; }

private:
    void PruneInvalidActors();
    void UpdatePerformanceStats(float DeltaTime);

    TWeakObjectPtr<ACrowdManager> CrowdManager;
    TArray<TWeakObjectPtr<ACrowdNPC>> ActiveNPCs;
    TArray<TWeakObjectPtr<ACrowdVehicle>> ActiveVehicles;

    int32 MaxPoolSize = 12000;
    FCrowdPerformanceStats PerformanceStats;
    float FPSAccumulatedTime = 0.0f;
    int32 FPSFrameCount = 0;
};
