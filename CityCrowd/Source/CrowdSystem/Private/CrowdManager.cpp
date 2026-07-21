#include "CrowdManager.h"
#include "MassCrowdSubsystem.h"
#include "MassEntityCrowdProcessor.h"
#include "CrowdNPC.h"
#include "CrowdVehicle.h"
#include "MassEntitySubsystem.h"
#include "Engine/World.h"
#include "Engine/Engine.h"

ACrowdManager::ACrowdManager()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f; // 每100ms更新一次
}

void ACrowdManager::BeginPlay()
{
	Super::BeginPlay();

	// 初始化Mass Entity系统
	if (bUseMassEntity)
	{
		InitializeMassEntitySystem();
	}
}

void ACrowdManager::InitializeCrowd(const FCrowdSystemParameters& Params)
{
	CrowdParams = Params;
	CurrentGameTime = Params.CurrentTimeOfDay;
	GameTimeAccumulator = 0.0f;

	// 配置Mass子系统
	if (MassCrowdSubsystem)
	{
		MassCrowdSubsystem->SetMaxPoolCapacity(Params.MaxNPCCount + Params.MaxVehicleCount);
	}

	UE_LOG(LogTemp, Log, TEXT("Crowd system initialized: Max NPCs=%d, Max Vehicles=%d, MassEntity=%s"),
		   CrowdParams.MaxNPCCount, CrowdParams.MaxVehicleCount,
		   bUseMassEntity ? TEXT("Enabled") : TEXT("Disabled"));
}

void ACrowdManager::StartCrowdSimulation()
{
	bIsRunning = true;
	UE_LOG(LogTemp, Log, TEXT("Crowd simulation started"));
}

void ACrowdManager::StopCrowdSimulation()
{
	bIsRunning = false;

	// 清理所有实体
	if (MassCrowdSubsystem)
	{
		MassCrowdSubsystem->DespawnAllEntities();
	}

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

	// 更新区域密度
	UpdateDistrictDensity(DeltaTime);

	// 更新NPC数量
	UpdateNPCPopulation(DeltaTime);

	// 更新车辆数量
	UpdateVehiclePopulation(DeltaTime);

	// 更新性能监控
	UpdatePerformanceMonitor(DeltaTime);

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
	float TimeMultiplier = 24.0f * 3600.0f / CrowdParams.DayLengthSeconds;
	GameTimeAccumulator += DeltaTime * TimeMultiplier;

	// 转换为0-24小时
	CurrentGameTime = FMath::Fmod(GameTimeAccumulator / 3600.0f, 24.0f);
}

void ACrowdManager::UpdateNPCPopulation(float DeltaTime)
{
	float ActiveRatio = GetActiveNPCRatio();

	// 性能自适应：低FPS时减少NPC
	if (bAdaptivePerformance)
	{
		float CurrentFPS = GetCurrentFPS();
		if (CurrentFPS < TargetFrameRate * 0.7f)
		{
			CurrentAdaptiveRatio = FMath::Max(CurrentAdaptiveRatio - 0.05f, AdaptiveMinRatio);
		}
		else if (CurrentFPS > TargetFrameRate * 1.1f)
		{
			CurrentAdaptiveRatio = FMath::Min(CurrentAdaptiveRatio + 0.02f, 1.0f);
		}
		ActiveRatio *= CurrentAdaptiveRatio;
	}

	int32 TargetNPCs = FMath::RoundToInt(CrowdParams.MaxNPCCount * ActiveRatio);

	// 平滑过渡
	float SmoothSpeed = 0.1f;
	int32 PreviousNPCs = Stats.ActiveNPCs;
	Stats.ActiveNPCs = FMath::RoundToInt(
		FMath::FInterpTo((float)Stats.ActiveNPCs, (float)TargetNPCs, DeltaTime, SmoothSpeed));

	// LOD估算
	Stats.LOD0Count = FMath::RoundToInt(Stats.ActiveNPCs * 0.1f);
	Stats.LOD1Count = FMath::RoundToInt(Stats.ActiveNPCs * 0.3f);
	Stats.LOD2Count = Stats.ActiveNPCs - Stats.LOD0Count - Stats.LOD1Count;

	// ---- Mass Entity 实际生成/销毁 ----
	if (bUseMassEntity && MassCrowdSubsystem)
	{
		int32 CurrentActive = MassCrowdSubsystem->GetTotalActiveEntityCount();
		int32 NPCDelta = Stats.ActiveNPCs - CurrentActive;

		if (NPCDelta > 0)
		{
			// 需要生成更多NPC
			int32 SpawnCount = FMath::Min(NPCDelta, 20); // 每帧最多生成20个
			for (int32 i = 0; i < SpawnCount; ++i)
			{
				FVector SpawnLocation;
				if (CachedSpawnLocations.Num() > 0)
				{
					SpawnLocation = CachedSpawnLocations[FMath::RandRange(0, CachedSpawnLocations.Num() - 1)];
					// 添加随机偏移
					SpawnLocation += FVector(
						FMath::RandRange(-200.0f, 200.0f),
						FMath::RandRange(-200.0f, 200.0f),
						0.0f
					);
				}
				else
				{
					// 无缓存位置时在世界原点附近生成
					SpawnLocation = FVector(
						FMath::RandRange(-5000.0f, 5000.0f),
						FMath::RandRange(-5000.0f, 5000.0f),
						0.0f
					);
				}

				uint8 Profession = (uint8)FMath::RandRange(0, 4); // 随机职业
				MassCrowdSubsystem->SpawnNPC(SpawnLocation, Profession);
			}
		}
		else if (NPCDelta < 0)
		{
			// 需要销毁一些NPC - 按距离相机远近销毁
			// 简化：随机销毁
			int32 DespawnCount = FMath::Min(FMath::Abs(NPCDelta), 10);
			for (int32 i = 0; i < DespawnCount; ++i)
			{
				FVector RandomCenter = GetActorLocation() + FVector(
					FMath::RandRange(-10000.0f, 10000.0f),
					FMath::RandRange(-10000.0f, 10000.0f),
					0.0f
				);
				MassCrowdSubsystem->DespawnEntitiesInRadius(RandomCenter, 500.0f);
			}
		}
	}
}

void ACrowdManager::UpdateVehiclePopulation(float DeltaTime)
{
	float ActiveRatio = GetActiveVehicleRatio();

	// 性能自适应
	if (bAdaptivePerformance)
	{
		ActiveRatio *= CurrentAdaptiveRatio;
	}

	int32 TargetVehicles = FMath::RoundToInt(CrowdParams.MaxVehicleCount * ActiveRatio);

	float SmoothSpeed = 0.1f;
	Stats.ActiveVehicles = FMath::RoundToInt(
		FMath::FInterpTo((float)Stats.ActiveVehicles, (float)TargetVehicles, DeltaTime, SmoothSpeed));

	// ---- Mass Entity 车辆生成 ----
	if (bUseMassEntity && MassCrowdSubsystem)
	{
		int32 CurrentVehicles = 0; // MassCrowdSubsystem中车辆数量的单独追踪

		int32 VehicleDelta = Stats.ActiveVehicles - CurrentVehicles;
		if (VehicleDelta > 0)
		{
			int32 SpawnCount = FMath::Min(VehicleDelta, 10);
			for (int32 i = 0; i < SpawnCount; ++i)
			{
				FVector SpawnLocation = GetActorLocation() + FVector(
					FMath::RandRange(-8000.0f, 8000.0f),
					FMath::RandRange(-8000.0f, 8000.0f),
					0.0f
				);
				FVector ForwardDir = FRotator(0.0f, FMath::RandRange(0.0f, 360.0f), 0.0f).Vector();
				MassCrowdSubsystem->SpawnVehicle(SpawnLocation, ForwardDir);
			}
		}
	}
}

void ACrowdManager::UpdateDistrictDensity(float DeltaTime)
{
	if (!MassCrowdSubsystem)
	{
		return;
	}

	// 获取区域密度信息
	TArray<FDistrictDensityInfo> DensityInfo;
	MassCrowdSubsystem->GetDistrictDensityInfo(DensityInfo);

	// 更新统计中的区域NPC计数
	for (const FDistrictDensityInfo& Info : DensityInfo)
	{
		switch (Info.DistrictType)
		{
		case 0: Stats.CommercialNPCs = Info.CurrentNPCCount; break;
		case 1: Stats.ResidentialNPCs = Info.CurrentNPCCount; break;
		case 2: Stats.IndustrialNPCs = Info.CurrentNPCCount; break;
		case 3: Stats.ParkNPCs = Info.CurrentNPCCount; break;
		}
	}

	// 更新池使用率
	if (MassCrowdSubsystem->GetPoolCapacity() > 0)
	{
		Stats.PoolUtilization = (float)MassCrowdSubsystem->GetTotalActiveEntityCount()
			/ (float)MassCrowdSubsystem->GetPoolCapacity();
	}
}

void ACrowdManager::UpdatePerformanceMonitor(float DeltaTime)
{
	// FPS采样
	FPSSampleTimer += DeltaTime;
	++FPSSampleCount;

	if (FPSSampleTimer >= 1.0f)
	{
		Stats.AverageFPS = (float)FPSSampleCount / FPSSampleTimer;
		FPSSampleTimer = 0.0f;
		FPSSampleCount = 0;
	}

	// 从Mass子系统获取性能统计
	if (MassCrowdSubsystem)
	{
		FCrowdPerformanceStats PerfStats = MassCrowdSubsystem->GetPerformanceStats();
		// 可以使用PerfStats做进一步分析
	}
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

// ---- Mass Entity 集成 ----

bool ACrowdManager::IsMassEntityEnabled() const
{
	return bUseMassEntity && bMassEntityInitialized && MassCrowdSubsystem != nullptr;
}

int32 ACrowdManager::SpawnNPCsInRegion(const FVector& Center, float Radius, int32 Count, uint8 DistrictType)
{
	if (!IsMassEntityEnabled())
	{
		return 0;
	}

	int32 SpawnedCount = 0;
	for (int32 i = 0; i < Count; ++i)
	{
		FVector SpawnLocation = Center + FVector(
			FMath::RandRange(-Radius, Radius),
			FMath::RandRange(-Radius, Radius),
			0.0f
		);

		uint8 Profession = (uint8)FMath::RandRange(0, 4);
		if (MassCrowdSubsystem->SpawnNPC(SpawnLocation, Profession))
		{
			++SpawnedCount;
		}
	}

	UE_LOG(LogTemp, Log, TEXT("CrowdManager: Spawned %d/%d NPCs in region at %s (Radius=%.0f, District=%d)"),
		   SpawnedCount, Count, *Center.ToString(), Radius, DistrictType);

	return SpawnedCount;
}

int32 ACrowdManager::SpawnVehiclesOnRoad(const TArray<FVector>& RoadPoints, int32 Count)
{
	if (!IsMassEntityEnabled() || RoadPoints.IsEmpty())
	{
		return 0;
	}

	int32 SpawnedCount = 0;
	for (int32 i = 0; i < Count; ++i)
	{
		// 在路径点附近随机生成
		int32 PointIndex = FMath::RandRange(0, RoadPoints.Num() - 1);
		FVector SpawnLocation = RoadPoints[PointIndex];

		// 计算前进方向
		FVector ForwardDir;
		if (PointIndex < RoadPoints.Num() - 1)
		{
			ForwardDir = (RoadPoints[PointIndex + 1] - RoadPoints[PointIndex]).GetSafeNormal();
		}
		else
		{
			ForwardDir = FRotator(0.0f, FMath::RandRange(0.0f, 360.0f), 0.0f).Vector();
		}

		if (MassCrowdSubsystem->SpawnVehicle(SpawnLocation, ForwardDir))
		{
			++SpawnedCount;
		}
	}

	UE_LOG(LogTemp, Log, TEXT("CrowdManager: Spawned %d/%d vehicles on road"), SpawnedCount, Count);

	return SpawnedCount;
}

void ACrowdManager::ClearRegion(const FVector& Center, float Radius)
{
	if (MassCrowdSubsystem)
	{
		int32 Cleared = MassCrowdSubsystem->DespawnEntitiesInRadius(Center, Radius);
		UE_LOG(LogTemp, Log, TEXT("CrowdManager: Cleared %d entities in region at %s (Radius=%.0f)"),
			   Cleared, *Center.ToString(), Radius);
	}
}

// ---- 性能监控 ----

float ACrowdManager::GetCurrentFPS() const
{
	return Stats.AverageFPS;
}

void ACrowdManager::GetEntityCountsPerLOD(int32& OutLOD0, int32& OutLOD1, int32& OutLOD2, int32& OutCulled) const
{
	OutLOD0 = Stats.LOD0Count;
	OutLOD1 = Stats.LOD1Count;
	OutLOD2 = Stats.LOD2Count;
	OutCulled = Stats.ActiveNPCs - OutLOD0 - OutLOD1 - OutLOD2;
}

void ACrowdManager::SetTargetFPS(float TargetFPS)
{
	TargetFrameRate = FMath::Clamp(TargetFPS, 15.0f, 120.0f);
}

// ---- 内部方法 ----

void ACrowdManager::InitializeMassEntitySystem()
{
	if (bMassEntityInitialized)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		UE_LOG(LogTemp, Error, TEXT("CrowdManager: Cannot initialize Mass Entity - no World"));
		return;
	}

	// 获取或创建MassCrowdSubsystem
	MassCrowdSubsystem = World->GetSubsystem<UMassCrowdSubsystem>();
	if (!MassCrowdSubsystem)
	{
		UE_LOG(LogTemp, Warning, TEXT("CrowdManager: MassCrowdSubsystem not found, creating..."));
		MassCrowdSubsystem = NewObject<UMassCrowdSubsystem>(World);
	}

	if (MassCrowdSubsystem)
	{
		MassCrowdSubsystem->SetCrowdManager(this);
		MassCrowdSubsystem->SetMaxPoolCapacity(CrowdParams.MaxNPCCount + CrowdParams.MaxVehicleCount);
		bMassEntityInitialized = true;

		UE_LOG(LogTemp, Log, TEXT("CrowdManager: Mass Entity system initialized successfully"));
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("CrowdManager: Failed to initialize Mass Entity system"));
		bUseMassEntity = false;
	}
}
