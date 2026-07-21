#include "CrowdManager.h"
#include "Engine/World.h"

ACrowdManager::ACrowdManager()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = 0.1f; // 每100ms更新一次
}

void ACrowdManager::BeginPlay()
{
    Super::BeginPlay();
}

void ACrowdManager::InitializeCrowd(const FCrowdSystemParameters& Params)
{
    CrowdParams = Params;
    CurrentGameTime = Params.CurrentTimeOfDay;
    GameTimeAccumulator = 0.0f;

    UE_LOG(LogTemp, Log, TEXT("Crowd system initialized: Max NPCs=%d, Max Vehicles=%d"),
           CrowdParams.MaxNPCCount, CrowdParams.MaxVehicleCount);
}

void ACrowdManager::StartCrowdSimulation()
{
    bIsRunning = true;
    UE_LOG(LogTemp, Log, TEXT("Crowd simulation started"));
}

void ACrowdManager::StopCrowdSimulation()
{
    bIsRunning = false;
    UE_LOG(LogTemp, Log, TEXT("Crowd simulation stopped"));
}

void ACrowdManager::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!bIsRunning)
    {
        return;
    }

    // 更新游戏时间
    if (CrowdParams.bEnableDailyCycle)
    {
        UpdateDailyCycle(DeltaTime);
    }

    // 更新NPC数量
    UpdateNPCPopulation(DeltaTime);

    // 更新车辆数量
    UpdateVehiclePopulation(DeltaTime);

    // 更新统计
    Stats.CurrentTimeOfDay = GetCurrentTimeOfDay();
}

void ACrowdManager::UpdateDailyCycle(float DeltaTime)
{
    if (CrowdParams.DayLengthSeconds <= 0.0f)
    {
        return;
    }

    // 加速时间流逝
    float TimeMultiplier = 24.0f * 3600.0f / CrowdParams.DayLengthSeconds; // 将真实秒映射到24小时
    GameTimeAccumulator += DeltaTime * TimeMultiplier;

    // 转换为0-24小时
    CurrentGameTime = FMath::Fmod(GameTimeAccumulator / 3600.0f, 24.0f);
}

void ACrowdManager::UpdateNPCPopulation(float DeltaTime)
{
    float ActiveRatio = GetActiveNPCRatio();
    int32 TargetNPCs = FMath::RoundToInt(CrowdParams.MaxNPCCount * ActiveRatio);

    // 平滑过渡
    float SmoothSpeed = 0.1f;
    Stats.ActiveNPCs = FMath::RoundToInt(
        FMath::FInterpTo((float)Stats.ActiveNPCs, (float)TargetNPCs, DeltaTime, SmoothSpeed));

    // LOD估算
    Stats.LOD0Count = FMath::RoundToInt(Stats.ActiveNPCs * 0.1f);   // 10% 近景
    Stats.LOD1Count = FMath::RoundToInt(Stats.ActiveNPCs * 0.3f);   // 30% 中景
    Stats.LOD2Count = Stats.ActiveNPCs - Stats.LOD0Count - Stats.LOD1Count; // 其余远景
}

void ACrowdManager::UpdateVehiclePopulation(float DeltaTime)
{
    float ActiveRatio = GetActiveVehicleRatio();
    int32 TargetVehicles = FMath::RoundToInt(CrowdParams.MaxVehicleCount * ActiveRatio);

    float SmoothSpeed = 0.1f;
    Stats.ActiveVehicles = FMath::RoundToInt(
        FMath::FInterpTo((float)Stats.ActiveVehicles, (float)TargetVehicles, DeltaTime, SmoothSpeed));
}

float ACrowdManager::GetActiveNPCRatio() const
{
    ETimeOfDay TimeOfDay = GetCurrentTimeOfDay();

    switch (TimeOfDay)
    {
    case ETimeOfDay::EarlyMorning:
        return 0.2f;
    case ETimeOfDay::MorningRush:
        return CrowdParams.MorningRushRatio;
    case ETimeOfDay::LateMorning:
        return 0.6f;
    case ETimeOfDay::Lunch:
        return 0.7f;
    case ETimeOfDay::Afternoon:
        return 0.5f;
    case ETimeOfDay::EveningRush:
        return CrowdParams.EveningRushRatio;
    case ETimeOfDay::Evening:
        return 0.4f;
    case ETimeOfDay::Night:
        return CrowdParams.NightRatio;
    default:
        return 0.5f;
    }
}

float ACrowdManager::GetActiveVehicleRatio() const
{
    ETimeOfDay TimeOfDay = GetCurrentTimeOfDay();

    switch (TimeOfDay)
    {
    case ETimeOfDay::EarlyMorning:
        return 0.1f;
    case ETimeOfDay::MorningRush:
        return 0.8f;
    case ETimeOfDay::LateMorning:
        return 0.5f;
    case ETimeOfDay::Lunch:
        return 0.4f;
    case ETimeOfDay::Afternoon:
        return 0.5f;
    case ETimeOfDay::EveningRush:
        return 0.8f;
    case ETimeOfDay::Evening:
        return 0.3f;
    case ETimeOfDay::Night:
        return 0.05f;
    default:
        return 0.4f;
    }
}

ETimeOfDay ACrowdManager::GetCurrentTimeOfDay() const
{
    if (CurrentGameTime >= 5.0f && CurrentGameTime < 8.0f)
        return ETimeOfDay::EarlyMorning;
    if (CurrentGameTime >= 8.0f && CurrentGameTime < 10.0f)
        return ETimeOfDay::MorningRush;
    if (CurrentGameTime >= 10.0f && CurrentGameTime < 12.0f)
        return ETimeOfDay::LateMorning;
    if (CurrentGameTime >= 12.0f && CurrentGameTime < 14.0f)
        return ETimeOfDay::Lunch;
    if (CurrentGameTime >= 14.0f && CurrentGameTime < 17.0f)
        return ETimeOfDay::Afternoon;
    if (CurrentGameTime >= 17.0f && CurrentGameTime < 19.0f)
        return ETimeOfDay::EveningRush;
    if (CurrentGameTime >= 19.0f && CurrentGameTime < 22.0f)
        return ETimeOfDay::Evening;
    return ETimeOfDay::Night;
}

void ACrowdManager::SetGameTime(float Time)
{
    CurrentGameTime = FMath::Clamp(Time, 0.0f, 24.0f);
    GameTimeAccumulator = CurrentGameTime * 3600.0f;
}
