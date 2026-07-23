#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CrowdSystemParameters.h"
#include "CrowdManager.generated.h"

class UMassCrowdSubsystem;

/** 人群统计 */
USTRUCT(BlueprintType)
struct CROWDSYSTEM_API FCrowdStats
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) int32 ActiveNPCs = 0;
    UPROPERTY(BlueprintReadOnly) int32 ActiveVehicles = 0;
    UPROPERTY(BlueprintReadOnly) int32 NPCsInView = 0;
    UPROPERTY(BlueprintReadOnly) int32 LOD0Count = 0;
    UPROPERTY(BlueprintReadOnly) int32 LOD1Count = 0;
    UPROPERTY(BlueprintReadOnly) int32 LOD2Count = 0;
    UPROPERTY(BlueprintReadOnly) float AverageFPS = 0.0f;
    UPROPERTY(BlueprintReadOnly) ETimeOfDay CurrentTimeOfDay = ETimeOfDay::MorningRush;
    UPROPERTY(BlueprintReadOnly) int32 CommercialNPCs = 0;
    UPROPERTY(BlueprintReadOnly) int32 ResidentialNPCs = 0;
    UPROPERTY(BlueprintReadOnly) int32 IndustrialNPCs = 0;
    UPROPERTY(BlueprintReadOnly) int32 ParkNPCs = 0;
    UPROPERTY(BlueprintReadOnly) float PoolUtilization = 0.0f;
};

/** 管理城市人群密度、时间表和 Mass 运行时桥接。 */
UCLASS(BlueprintType)
class CROWDSYSTEM_API ACrowdManager : public AActor
{
    GENERATED_BODY()

public:
    ACrowdManager();
    virtual void Tick(float DeltaTime) override;

    UFUNCTION(BlueprintCallable, Category = "Crowd")
    void InitializeCrowd(const FCrowdSystemParameters& Params);

    UFUNCTION(BlueprintCallable, Category = "Crowd")
    void StartCrowdSimulation();

    UFUNCTION(BlueprintCallable, Category = "Crowd")
    void StopCrowdSimulation();

    UFUNCTION(BlueprintCallable, Category = "Crowd")
    FCrowdStats GetCrowdStats() const { return Stats; }

    UFUNCTION(BlueprintCallable, Category = "Crowd")
    ETimeOfDay GetCurrentTimeOfDay() const;

    UFUNCTION(BlueprintCallable, Category = "Crowd")
    float GetCurrentGameTime() const { return CurrentGameTime; }

    UFUNCTION(BlueprintCallable, Category = "Crowd")
    void SetGameTime(float Time);

    UFUNCTION(BlueprintCallable, Category = "Crowd|Mass")
    UMassCrowdSubsystem* GetMassCrowdSubsystem() const { return MassCrowdSubsystem; }

    UFUNCTION(BlueprintCallable, Category = "Crowd|Mass")
    bool IsMassEntityEnabled() const;

    UFUNCTION(BlueprintCallable, Category = "Crowd|Spawn")
    int32 SpawnNPCsInRegion(const FVector& Center, float Radius, int32 Count, uint8 DistrictType = 0);

    UFUNCTION(BlueprintCallable, Category = "Crowd|Spawn")
    int32 SpawnVehiclesOnRoad(const TArray<FVector>& RoadPoints, int32 Count);

    UFUNCTION(BlueprintCallable, Category = "Crowd|Despawn")
    void ClearRegion(const FVector& Center, float Radius);

    UFUNCTION(BlueprintCallable, Category = "Crowd|Performance")
    float GetCurrentFPS() const { return Stats.AverageFPS; }

    UFUNCTION(BlueprintCallable, Category = "Crowd|Performance")
    void GetEntityCountsPerLOD(int32& OutLOD0, int32& OutLOD1, int32& OutLOD2, int32& OutCulled) const;

    UFUNCTION(BlueprintCallable, Category = "Crowd|Performance")
    void SetTargetFPS(float TargetFPS);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crowd")
    FCrowdSystemParameters CrowdParams;

protected:
    virtual void BeginPlay() override;

private:
    void InitializeMassEntitySystem();
    void UpdateDailyCycle(float DeltaTime);
    void UpdateNPCPopulation(float DeltaTime);
    void UpdateVehiclePopulation(float DeltaTime);
    void UpdatePerformanceMonitor(float DeltaTime);
    float GetActiveNPCRatio() const;
    float GetActiveVehicleRatio() const;

    float CurrentGameTime = 8.0f;
    float GameTimeAccumulator = 8.0f * 3600.0f;
    bool bIsRunning = false;
    bool bMassEntityInitialized = false;
    FCrowdStats Stats;

    UPROPERTY(Transient)
    TObjectPtr<UMassCrowdSubsystem> MassCrowdSubsystem;

    UPROPERTY(EditAnywhere, Category = "Crowd|Mass")
    bool bUseMassEntity = true;

    float TargetFrameRate = 30.0f;
    float CurrentAdaptiveRatio = 1.0f;
};
