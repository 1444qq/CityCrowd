#include "CrowdManager.h"

#include "MassCrowdSubsystem.h"
#include "Engine/World.h"

ACrowdManager::ACrowdManager()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = 0.1f;
}

void ACrowdManager::BeginPlay()
{
    Super::BeginPlay();
    if (bUseMassEntity)
    {
        InitializeMassEntitySystem();
    }
}

void ACrowdManager::InitializeCrowd(const FCrowdSystemParameters& Params)
{
    CrowdParams = Params;
    CurrentGameTime = FMath::Fmod(Params.CurrentTimeOfDay, 24.0f);
    GameTimeAccumulator = CurrentGameTime * 3600.0f;

    if (bUseMassEntity && !bMassEntityInitialized)
    {
        InitializeMassEntitySystem();
    }

    if (MassCrowdSubsystem)
    {
        MassCrowdSubsystem->SetMaxPoolCapacity(CrowdParams.MaxNPCCount + CrowdParams.MaxVehicleCount);
    }
}

void ACrowdManager::StartCrowdSimulation()
{
    bIsRunning = true;
}

void ACrowdManager::StopCrowdSimulation()
{
    bIsRunning = false;
    if (MassCrowdSubsystem)
    {
        MassCrowdSubsystem->DespawnAllEntities();
    }
    Stats.ActiveNPCs = 0;
    Stats.ActiveVehicles = 0;
}

void ACrowdManager::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (!bIsRunning)
    {
        return;
    }

    if (CrowdParams.bEnableDailyCycle)
    {
        UpdateDailyCycle(DeltaTime);
    }

    UpdateNPCPopulation(DeltaTime);
    UpdateVehiclePopulation(DeltaTime);
    UpdatePerformanceMonitor(DeltaTime);
    Stats.CurrentTimeOfDay = GetCurrentTimeOfDay();
}

void ACrowdManager::UpdateDailyCycle(float DeltaTime)
{
    if (CrowdParams.DayLengthSeconds <= KINDA_SMALL_NUMBER)
    {
        return;
    }

    GameTimeAccumulator += DeltaTime * 86400.0f / CrowdParams.DayLengthSeconds;
    CurrentGameTime = FMath::Fmod(GameTimeAccumulator / 3600.0f, 24.0f);
}

void ACrowdManager::UpdateNPCPopulation(float DeltaTime)
{
    if (!MassCrowdSubsystem)
    {
        return;
    }

    const float TargetRatio = GetActiveNPCRatio() * CurrentAdaptiveRatio;
    const int32 TargetCount = FMath::RoundToInt(CrowdParams.MaxNPCCount * TargetRatio);
    const FCrowdPerformanceStats PerfStats = MassCrowdSubsystem->GetPerformanceStats();
    const int32 Delta = TargetCount - PerfStats.ActiveNPCs;

    if (Delta > 0)
    {
        const int32 SpawnCount = FMath::Min(Delta, 10);
        for (int32 Index = 0; Index < SpawnCount; ++Index)
        {
            const FVector SpawnLocation = GetActorLocation() + FVector(
                FMath::FRandRange(-5000.0f, 5000.0f),
                FMath::FRandRange(-5000.0f, 5000.0f),
                100.0f);
            MassCrowdSubsystem->SpawnNPC(SpawnLocation, static_cast<uint8>(FMath::RandRange(0, 4)));
        }
    }
    else if (Delta < 0)
    {
        // 将离城市管理器最远的一批实体回收；不会影响当前相机附近实体。
        MassCrowdSubsystem->DespawnEntitiesInRadius(GetActorLocation(), 1000.0f);
    }
}

void ACrowdManager::UpdateVehiclePopulation(float DeltaTime)
{
    if (!MassCrowdSubsystem)
    {
        return;
    }

    const int32 TargetCount = FMath::RoundToInt(CrowdParams.MaxVehicleCount * GetActiveVehicleRatio() * CurrentAdaptiveRatio);
    const FCrowdPerformanceStats PerfStats = MassCrowdSubsystem->GetPerformanceStats();
    const int32 Delta = TargetCount - PerfStats.ActiveVehicles;

    if (Delta > 0)
    {
        const int32 SpawnCount = FMath::Min(Delta, 5);
        for (int32 Index = 0; Index < SpawnCount; ++Index)
        {
            const FVector SpawnLocation = GetActorLocation() + FVector(
                FMath::FRandRange(-8000.0f, 8000.0f),
                FMath::FRandRange(-8000.0f, 8000.0f),
                100.0f);
            const FVector Direction = FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f).Vector();
            MassCrowdSubsystem->SpawnVehicle(SpawnLocation, Direction);
        }
    }
}

void ACrowdManager::UpdatePerformanceMonitor(float DeltaTime)
{
    if (MassCrowdSubsystem)
    {
        const FCrowdPerformanceStats PerfStats = MassCrowdSubsystem->GetPerformanceStats();
        Stats.AverageFPS = PerfStats.AverageFPS;
        Stats.ActiveNPCs = PerfStats.ActiveNPCs;
        Stats.ActiveVehicles = PerfStats.ActiveVehicles;
        Stats.PoolUtilization = static_cast<float>(PerfStats.TotalActiveEntities) /
            static_cast<float>(FMath::Max(1, MassCrowdSubsystem->GetPoolCapacity()));
    }

    if (Stats.AverageFPS > 0.0f && Stats.AverageFPS < TargetFrameRate * 0.7f)
    {
        CurrentAdaptiveRatio = FMath::Max(0.3f, CurrentAdaptiveRatio - 0.01f);
    }
    else if (Stats.AverageFPS > TargetFrameRate * 1.1f)
    {
        CurrentAdaptiveRatio = FMath::Min(1.0f, CurrentAdaptiveRatio + 0.01f);
    }

    Stats.LOD0Count = FMath::RoundToInt(Stats.ActiveNPCs * 0.1f);
    Stats.LOD1Count = FMath::RoundToInt(Stats.ActiveNPCs * 0.3f);
    Stats.LOD2Count = FMath::Max(0, Stats.ActiveNPCs - Stats.LOD0Count - Stats.LOD1Count);
}

float ACrowdManager::GetActiveNPCRatio() const
{
    switch (GetCurrentTimeOfDay())
    {
    case ETimeOfDay::EarlyMorning: return 0.2f;
    case ETimeOfDay::MorningRush: return CrowdParams.MorningRushRatio;
    case ETimeOfDay::LateMorning: return 0.6f;
    case ETimeOfDay::Lunch: return 0.7f;
    case ETimeOfDay::Afternoon: return 0.5f;
    case ETimeOfDay::EveningRush: return CrowdParams.EveningRushRatio;
    case ETimeOfDay::Evening: return 0.4f;
    case ETimeOfDay::Night: return CrowdParams.NightRatio;
    default: return 0.5f;
    }
}

float ACrowdManager::GetActiveVehicleRatio() const
{
    switch (GetCurrentTimeOfDay())
    {
    case ETimeOfDay::EarlyMorning: return 0.1f;
    case ETimeOfDay::MorningRush: return 0.8f;
    case ETimeOfDay::LateMorning: return 0.5f;
    case ETimeOfDay::Lunch: return 0.4f;
    case ETimeOfDay::Afternoon: return 0.5f;
    case ETimeOfDay::EveningRush: return 0.8f;
    case ETimeOfDay::Evening: return 0.3f;
    case ETimeOfDay::Night: return 0.05f;
    default: return 0.4f;
    }
}

ETimeOfDay ACrowdManager::GetCurrentTimeOfDay() const
{
    if (CurrentGameTime >= 5.0f && CurrentGameTime < 8.0f) return ETimeOfDay::EarlyMorning;
    if (CurrentGameTime >= 8.0f && CurrentGameTime < 10.0f) return ETimeOfDay::MorningRush;
    if (CurrentGameTime >= 10.0f && CurrentGameTime < 12.0f) return ETimeOfDay::LateMorning;
    if (CurrentGameTime >= 12.0f && CurrentGameTime < 14.0f) return ETimeOfDay::Lunch;
    if (CurrentGameTime >= 14.0f && CurrentGameTime < 17.0f) return ETimeOfDay::Afternoon;
    if (CurrentGameTime >= 17.0f && CurrentGameTime < 19.0f) return ETimeOfDay::EveningRush;
    if (CurrentGameTime >= 19.0f && CurrentGameTime < 22.0f) return ETimeOfDay::Evening;
    return ETimeOfDay::Night;
}

void ACrowdManager::SetGameTime(float Time)
{
    CurrentGameTime = FMath::Fmod(FMath::Max(Time, 0.0f), 24.0f);
    GameTimeAccumulator = CurrentGameTime * 3600.0f;
}

bool ACrowdManager::IsMassEntityEnabled() const
{
    return bUseMassEntity && bMassEntityInitialized && IsValid(MassCrowdSubsystem);
}

int32 ACrowdManager::SpawnNPCsInRegion(const FVector& Center, float Radius, int32 Count, uint8 DistrictType)
{
    if (!MassCrowdSubsystem) return 0;

    int32 SpawnedCount = 0;
    for (int32 Index = 0; Index < Count; ++Index)
    {
        const FVector2D Offset = FMath::RandPointInCircle(FMath::Max(0.0f, Radius));
        const FVector Location = Center + FVector(Offset.X, Offset.Y, 100.0f);
        SpawnedCount += MassCrowdSubsystem->SpawnNPC(Location, static_cast<uint8>(FMath::RandRange(0, 4))) ? 1 : 0;
    }
    return SpawnedCount;
}

int32 ACrowdManager::SpawnVehiclesOnRoad(const TArray<FVector>& RoadPoints, int32 Count)
{
    if (!MassCrowdSubsystem || RoadPoints.IsEmpty()) return 0;

    int32 SpawnedCount = 0;
    for (int32 Index = 0; Index < Count; ++Index)
    {
        const int32 PointIndex = FMath::RandRange(0, RoadPoints.Num() - 1);
        const FVector Location = RoadPoints[PointIndex];
        const FVector Direction = PointIndex + 1 < RoadPoints.Num()
            ? (RoadPoints[PointIndex + 1] - Location).GetSafeNormal()
            : FVector::ForwardVector;
        SpawnedCount += MassCrowdSubsystem->SpawnVehicle(Location, Direction) ? 1 : 0;
    }
    return SpawnedCount;
}

void ACrowdManager::ClearRegion(const FVector& Center, float Radius)
{
    if (MassCrowdSubsystem)
    {
        MassCrowdSubsystem->DespawnEntitiesInRadius(Center, Radius);
    }
}

void ACrowdManager::GetEntityCountsPerLOD(int32& OutLOD0, int32& OutLOD1, int32& OutLOD2, int32& OutCulled) const
{
    OutLOD0 = Stats.LOD0Count;
    OutLOD1 = Stats.LOD1Count;
    OutLOD2 = Stats.LOD2Count;
    OutCulled = FMath::Max(0, Stats.ActiveNPCs - OutLOD0 - OutLOD1 - OutLOD2);
}

void ACrowdManager::SetTargetFPS(float TargetFPS)
{
    TargetFrameRate = FMath::Clamp(TargetFPS, 15.0f, 120.0f);
}

void ACrowdManager::InitializeMassEntitySystem()
{
    if (UWorld* World = GetWorld())
    {
        MassCrowdSubsystem = World->GetSubsystem<UMassCrowdSubsystem>();
        if (MassCrowdSubsystem)
        {
            MassCrowdSubsystem->SetCrowdManager(this);
            bMassEntityInitialized = true;
        }
    }
}
