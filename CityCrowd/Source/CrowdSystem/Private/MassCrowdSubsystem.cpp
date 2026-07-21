#include "MassCrowdSubsystem.h"
#include "MassEntityCrowdProcessor.h"
#include "CrowdManager.h"
#include "CrowdNPC.h"
#include "CrowdVehicle.h"
#include "MassEntityManager.h"
#include "MassEntitySubsystem.h"
#include "MassCommonFragments.h"
#include "MassMovementFragments.h"
#include "MassRepresentationFragments.h"
#include "NavigationSystem.h"
#include "Engine/World.h"

void UMassCrowdSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	UE_LOG(LogTemp, Log, TEXT("MassCrowdSubsystem: Initializing..."));

	// 获取导航系统
	if (UWorld* World = GetWorld())
	{
		NavigationSystem = World->GetNavigationSystem();
	}

	// 初始化实体池
	InitializeEntityPool();

	UE_LOG(LogTemp, Log, TEXT("MassCrowdSubsystem: Initialized with pool capacity=%d"), MaxPoolSize);
}

void UMassCrowdSubsystem::Deinitialize()
{
	// 清理所有实体
	DespawnAllEntities();
	EntityPool.Empty();

	UE_LOG(LogTemp, Log, TEXT("MassCrowdSubsystem: Deinitialized"));

	Super::Deinitialize();
}

void UMassCrowdSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 更新生成冷却
	if (SpawnCooldown > 0.0f)
	{
		SpawnCooldown = FMath::Max(0.0f, SpawnCooldown - DeltaTime);
	}

	// 更新区域密度
	UpdateDistrictDensities(DeltaTime);

	// 更新性能统计
	UpdatePerformanceStats(DeltaTime);

	// 回收闲置实体
	RecycleIdleEntities(DeltaTime);
}

TStatId UMassCrowdSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UMassCrowdSubsystem, STATGROUP_Tickables);
}

// ---- Spawn / Despawn API ----

bool UMassCrowdSubsystem::SpawnNPC(const FVector& Location, uint8 Profession)
{
	if (!bMassEntityEnabled || !CrowdManagerRef.IsValid())
	{
		return false;
	}

	FMassEntityHandle EntityHandle = AcquireEntityFromPool(0); // 0 = NPC
	if (!EntityHandle.IsValid())
	{
		return false;
	}

	// 设置实体数据
	if (UMassEntitySubsystem* EntitySubsystem = GetWorld()->GetSubsystem<UMassEntitySubsystem>())
	{
		FMassEntityManager& EntityManager = EntitySubsystem->GetMutableEntityManager();

		if (FMassCrowdFragment* CrowdFragment = EntityManager.GetFragmentDataPtr<FMassCrowdFragment>(EntityHandle))
		{
			CrowdFragment->Profession = Profession;
			CrowdFragment->bIsActive = true;
			CrowdFragment->WalkSpeed = CrowdManagerRef->CrowdParams.PedestrianWalkSpeed;

			// 随机目标位置
			CrowdFragment->TargetLocation = Location + FVector(
				FMath::RandRange(-500.0f, 500.0f),
				FMath::RandRange(-500.0f, 500.0f),
				0.0f
			);
		}

		if (FTransformFragment* TransformFragment = EntityManager.GetFragmentDataPtr<FTransformFragment>(EntityHandle))
		{
			TransformFragment->GetMutableTransform().SetLocation(Location);
			TransformFragment->GetMutableTransform().SetRotation(FQuat::Identity);
		}

		if (FMassVelocityFragment* VelocityFragment = EntityManager.GetFragmentDataPtr<FMassVelocityFragment>(EntityHandle))
		{
			VelocityFragment->Value = FVector::ZeroVector;
		}
	}

	UE_LOG(LogTemp, Verbose, TEXT("MassCrowdSubsystem: Spawned NPC at %s (Profession=%d)"), *Location.ToString(), Profession);
	return true;
}

int32 UMassCrowdSubsystem::SpawnNPCBatch(const TArray<FVector>& Locations, uint8 Profession)
{
	int32 SpawnedCount = 0;
	for (const FVector& Location : Locations)
	{
		if (SpawnNPC(Location, Profession))
		{
			++SpawnedCount;
		}

		// 限制每帧生成数量
		if (SpawnedCount >= MaxSpawnsPerFrame)
		{
			break;
		}
	}
	return SpawnedCount;
}

bool UMassCrowdSubsystem::SpawnVehicle(const FVector& Location, const FVector& ForwardDirection)
{
	if (!bMassEntityEnabled || !CrowdManagerRef.IsValid())
	{
		return false;
	}

	FMassEntityHandle EntityHandle = AcquireEntityFromPool(1); // 1 = Vehicle
	if (!EntityHandle.IsValid())
	{
		return false;
	}

	if (UMassEntitySubsystem* EntitySubsystem = GetWorld()->GetSubsystem<UMassEntitySubsystem>())
	{
		FMassEntityManager& EntityManager = EntitySubsystem->GetMutableEntityManager();

		if (FMassCrowdFragment* CrowdFragment = EntityManager.GetFragmentDataPtr<FMassCrowdFragment>(EntityHandle))
		{
			CrowdFragment->bIsActive = true;
			CrowdFragment->WalkSpeed = CrowdManagerRef->CrowdParams.VehicleCitySpeed * 100000.0f / 3600.0f; // km/h -> cm/s
			CrowdFragment->TargetLocation = Location + ForwardDirection * 10000.0f;
		}

		if (FTransformFragment* TransformFragment = EntityManager.GetFragmentDataPtr<FTransformFragment>(EntityHandle))
		{
			TransformFragment->GetMutableTransform().SetLocation(Location);
			TransformFragment->GetMutableTransform().SetRotation(ForwardDirection.Rotation().Quaternion());
		}

		if (FMassVelocityFragment* VelocityFragment = EntityManager.GetFragmentDataPtr<FMassVelocityFragment>(EntityHandle))
		{
			VelocityFragment->Value = ForwardDirection * CrowdManagerRef->CrowdParams.VehicleCitySpeed * 100000.0f / 3600.0f;
		}
	}

	UE_LOG(LogTemp, Verbose, TEXT("MassCrowdSubsystem: Spawned Vehicle at %s"), *Location.ToString());
	return true;
}

int32 UMassCrowdSubsystem::SpawnVehicleBatch(const TArray<FVector>& Locations)
{
	int32 SpawnedCount = 0;
	for (const FVector& Location : Locations)
	{
		FVector RandomDir = FRotator(0.0f, FMath::RandRange(0.0f, 360.0f), 0.0f).Vector();
		if (SpawnVehicle(Location, RandomDir))
		{
			++SpawnedCount;
		}

		if (SpawnedCount >= MaxSpawnsPerFrame)
		{
			break;
		}
	}
	return SpawnedCount;
}

bool UMassCrowdSubsystem::DespawnEntity(FMassEntityHandle EntityHandle)
{
	if (!EntityHandle.IsValid())
	{
		return false;
	}

	ReleaseEntityToPool(EntityHandle);
	return true;
}

int32 UMassCrowdSubsystem::DespawnEntitiesInRadius(const FVector& Center, float Radius)
{
	int32 DespawnedCount = 0;

	if (UMassEntitySubsystem* EntitySubsystem = GetWorld()->GetSubsystem<UMassEntitySubsystem>())
	{
		FMassEntityManager& EntityManager = EntitySubsystem->GetMutableEntityManager();

		for (FCrowdEntityPoolEntry& Entry : EntityPool)
		{
			if (!Entry.bIsAllocated || !Entry.EntityHandle.IsValid())
			{
				continue;
			}

			if (const FTransformFragment* TransformFragment = EntityManager.GetFragmentDataPtr<FTransformFragment>(Entry.EntityHandle))
			{
				float Dist = FVector::Dist(TransformFragment->GetTransform().GetLocation(), Center);
				if (Dist <= Radius)
				{
					ReleaseEntityToPool(Entry.EntityHandle);
					++DespawnedCount;
				}
			}
		}
	}

	return DespawnedCount;
}

void UMassCrowdSubsystem::DespawnAllEntities()
{
	for (FCrowdEntityPoolEntry& Entry : EntityPool)
	{
		if (Entry.bIsAllocated && Entry.EntityHandle.IsValid())
		{
			ReleaseEntityToPool(Entry.EntityHandle);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("MassCrowdSubsystem: All entities despawned"));
}

// ---- 查询 API ----

int32 UMassCrowdSubsystem::GetEntityCountInRadius(const FVector& Center, float Radius) const
{
	int32 Count = 0;

	if (const UMassEntitySubsystem* EntitySubsystem = GetWorld()->GetSubsystem<UMassEntitySubsystem>())
	{
		const FMassEntityManager& EntityManager = EntitySubsystem->GetEntityManager();

		for (const FCrowdEntityPoolEntry& Entry : EntityPool)
		{
			if (!Entry.bIsAllocated || !Entry.EntityHandle.IsValid())
			{
				continue;
			}

			if (const FTransformFragment* TransformFragment = EntityManager.GetFragmentDataPtr<FTransformFragment>(Entry.EntityHandle))
			{
				if (FVector::Dist(TransformFragment->GetTransform().GetLocation(), Center) <= Radius)
				{
					++Count;
				}
			}
		}
	}

	return Count;
}

int32 UMassCrowdSubsystem::GetTotalActiveEntityCount() const
{
	int32 Count = 0;
	for (const FCrowdEntityPoolEntry& Entry : EntityPool)
	{
		if (Entry.bIsAllocated)
		{
			++Count;
		}
	}
	return Count;
}

void UMassCrowdSubsystem::GetDistrictDensityInfo(TArray<FDistrictDensityInfo>& OutInfo) const
{
	OutInfo = DistrictDensities;
}

FCrowdPerformanceStats UMassCrowdSubsystem::GetPerformanceStats() const
{
	return PerfStats;
}

// ---- 配置 ----

void UMassCrowdSubsystem::SetCrowdManager(ACrowdManager* InManager)
{
	CrowdManagerRef = InManager;
}

void UMassCrowdSubsystem::SetMaxPoolCapacity(int32 MaxCapacity)
{
	MaxPoolSize = FMath::Max(MaxCapacity, 100);

	// 扩展池
	while (EntityPool.Num() < MaxPoolSize)
	{
		FCrowdEntityPoolEntry NewEntry;
		EntityPool.Add(NewEntry);
	}

	UE_LOG(LogTemp, Log, TEXT("MassCrowdSubsystem: Pool capacity set to %d"), MaxPoolSize);
}

// ---- 内部方法 ----

void UMassCrowdSubsystem::InitializeEntityPool()
{
	EntityPool.Reserve(MaxPoolSize);

	// 预分配实体
	if (UMassEntitySubsystem* EntitySubsystem = GetWorld()->GetSubsystem<UMassEntitySubsystem>())
	{
		FMassEntityManager& EntityManager = EntitySubsystem->GetMutableEntityManager();

		// 创建实体原型
		FMassEntityTemplateData TemplateData;
		TemplateData.AddFragment<FMassCrowdFragment>();
		TemplateData.AddFragment<FTransformFragment>();
		TemplateData.AddFragment<FMassVelocityFragment>();
		TemplateData.AddFragment<FMassRepresentationFragment>();
		TemplateData.AddFragment<FMassRepresentationLODFragment>();

		const FMassEntityTemplate* EntityTemplate = EntityManager.CreateTemplate(TemplateData);

		// 预创建池中的实体
		for (int32 i = 0; i < MaxPoolSize; ++i)
		{
			FCrowdEntityPoolEntry Entry;
			Entry.EntityHandle = EntityManager.CreateEntity(*EntityTemplate);
			Entry.bIsAllocated = false;
			EntityPool.Add(Entry);
		}
	}

	bPoolInitialized = true;
	UE_LOG(LogTemp, Log, TEXT("MassCrowdSubsystem: Entity pool initialized with %d entities"), EntityPool.Num());
}

FMassEntityHandle UMassCrowdSubsystem::AcquireEntityFromPool(uint8 EntityType)
{
	// 查找未分配的实体
	for (FCrowdEntityPoolEntry& Entry : EntityPool)
	{
		if (!Entry.bIsAllocated && Entry.EntityHandle.IsValid())
		{
			Entry.bIsAllocated = true;
			Entry.EntityType = EntityType;
			Entry.SpawnTime = GetWorld()->GetTimeSeconds();
			Entry.LastActiveTime = Entry.SpawnTime;
			return Entry.EntityHandle;
		}
	}

	// 池已满，尝试扩展
	if (EntityPool.Num() < MaxPoolSize * 2)
	{
		UE_LOG(LogTemp, Warning, TEXT("MassCrowdSubsystem: Pool exhausted, expanding..."));
		return FMassEntityHandle();
	}

	return FMassEntityHandle();
}

void UMassCrowdSubsystem::ReleaseEntityToPool(FMassEntityHandle EntityHandle)
{
	for (FCrowdEntityPoolEntry& Entry : EntityPool)
	{
		if (Entry.EntityHandle == EntityHandle)
		{
			Entry.bIsAllocated = false;

			// 重置实体状态
			if (UMassEntitySubsystem* EntitySubsystem = GetWorld()->GetSubsystem<UMassEntitySubsystem>())
			{
				FMassEntityManager& EntityManager = EntitySubsystem->GetMutableEntityManager();

				if (FMassCrowdFragment* CrowdFragment = EntityManager.GetFragmentDataPtr<FMassCrowdFragment>(EntityHandle))
				{
					CrowdFragment->bIsActive = false;
				}
			}
			return;
		}
	}
}

void UMassCrowdSubsystem::UpdateDistrictDensities(float DeltaTime)
{
	if (!CrowdManagerRef.IsValid())
	{
		return;
	}

	const FCrowdSystemParameters& Params = CrowdManagerRef->CrowdParams;

	// 初始化区域密度（如果尚未初始化）
	if (DistrictDensities.IsEmpty())
	{
		// 0=商业区, 1=住宅区, 2=工业区, 3=公园
		const TArray<float> Multipliers = {
			Params.CommercialDensityMultiplier,
			Params.ResidentialDensityMultiplier,
			Params.IndustrialDensityMultiplier,
			Params.ParkDensityMultiplier
		};

		for (int32 i = 0; i < Multipliers.Num(); ++i)
		{
			FDistrictDensityInfo Info;
			Info.DistrictType = i;
			Info.DensityMultiplier = Multipliers[i];
			DistrictDensities.Add(Info);
		}
	}

	// 更新每个区域的目标NPC数量
	const int32 TotalTargetNPCs = CrowdManagerRef->CrowdParams.MaxNPCCount;
	float TotalMultiplier = 0.0f;
	for (const FDistrictDensityInfo& Info : DistrictDensities)
	{
		TotalMultiplier += Info.DensityMultiplier;
	}

	if (TotalMultiplier > 0.0f)
	{
		for (FDistrictDensityInfo& Info : DistrictDensities)
		{
			Info.TargetNPCCount = FMath::RoundToInt(
				TotalTargetNPCs * (Info.DensityMultiplier / TotalMultiplier)
			);
		}
	}
}

void UMassCrowdSubsystem::UpdatePerformanceStats(float DeltaTime)
{
	// FPS统计
	const float CurrentFPS = DeltaTime > 0.0f ? 1.0f / DeltaTime : 0.0f;
	PerfStats.CurrentFPS = CurrentFPS;

	FPSSampleAccumulator += DeltaTime;
	FPSSum += CurrentFPS;
	++FPSSampleCount;

	if (FPSSampleAccumulator >= FPSSampleInterval)
	{
		PerfStats.AverageFPS = FPSSampleCount > 0 ? FPSSum / FPSSampleCount : 0.0f;
		PerfStats.MinFPS = FMath::Min(PerfStats.MinFPS, PerfStats.AverageFPS);
		FPSSampleAccumulator = 0.0f;
		FPSSum = 0.0f;
		FPSSampleCount = 0;
	}

	// 实体统计
	PerfStats.TotalEntities = EntityPool.Num();
	PerfStats.PoolCapacity = MaxPoolSize;

	int32 ActiveCount = 0;
	for (const FCrowdEntityPoolEntry& Entry : EntityPool)
	{
		if (Entry.bIsAllocated)
		{
			++ActiveCount;
		}
	}
	PerfStats.ActiveEntities = ActiveCount;
}

void UMassCrowdSubsystem::RecycleIdleEntities(float DeltaTime)
{
	if (!CrowdManagerRef.IsValid())
	{
		return;
	}

	const float CurrentTime = GetWorld()->GetTimeSeconds();

	if (UMassEntitySubsystem* EntitySubsystem = GetWorld()->GetSubsystem<UMassEntitySubsystem>())
	{
		FMassEntityManager& EntityManager = EntitySubsystem->GetMutableEntityManager();

		for (FCrowdEntityPoolEntry& Entry : EntityPool)
		{
			if (!Entry.bIsAllocated || !Entry.EntityHandle.IsValid())
			{
				continue;
			}

			// 检查是否超时闲置
			if (CurrentTime - Entry.LastActiveTime > IdleEntityTimeout)
			{
				if (const FMassCrowdFragment* CrowdFragment = EntityManager.GetFragmentDataPtr<FMassCrowdFragment>(Entry.EntityHandle))
				{
					if (!CrowdFragment->bIsActive)
					{
						ReleaseEntityToPool(Entry.EntityHandle);
					}
				}
			}
		}
	}
}
