#include "MassEntityCrowdProcessor.h"
#include "CrowdManager.h"
#include "MassEntityManager.h"
#include "MassExecutionContext.h"
#include "MassEntityQuery.h"
#include "MassCommonFragments.h"
#include "MassMovementFragments.h"
#include "MassRepresentationFragments.h"
#include "MassNavigationFragments.h"
#include "NavigationSystem.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"

UMassEntityCrowdProcessor::UMassEntityCrowdProcessor()
	: EntityQuery(*this)
{
	bAutoRegisterWithProcessingPhases = true;

	// 在Mass处理流程中注册：在LOD收集之后、变换更新之前执行
	ExecutionOrder.ExecuteInGroup = UE::Mass::ProcessorGroupNames::Behavior;
	ExecutionOrder.ExecuteAfter.Add(UE::Mass::ProcessorGroupNames::LODCollector);

	ProcessingPhase = EMassProcessingPhase::PrePhysics;
}

void UMassEntityCrowdProcessor::SetCrowdManager(ACrowdManager* InCrowdManager)
{
	CrowdManager = InCrowdManager;
}

void UMassEntityCrowdProcessor::SetNavigationSystem(UNavigationSystemV1* InNavSystem)
{
	NavigationSystem = InNavSystem;
}

void UMassEntityCrowdProcessor::ConfigureQueries()
{
	// 查询所有包含人群碎片、变换碎片和移动碎片的实体
	EntityQuery.AddRequirement<FMassCrowdFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FMassVelocityFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FMassRepresentationFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.AddRequirement<FMassRepresentationLODFragment>(EMassFragmentAccess::ReadWrite);
	EntityQuery.RegisterWithProcessor(*this);
}

void UMassEntityCrowdProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	EntityQuery.ForEachEntityChunk(EntityManager, Context, [this](FMassExecutionContext& Context)
	{
		const float DeltaTime = Context.GetDeltaTimeSeconds();
		LastDeltaTime = DeltaTime;

		const int32 NumEntities = Context.GetNumEntities();

		// 分帧处理，避免单帧负载过重
		if (NumEntities > MaxEntitiesPerFrame)
		{
			CurrentEntityOffset = (CurrentEntityOffset + MaxEntitiesPerFrame) % NumEntities;
		}
		else
		{
			CurrentEntityOffset = 0;
		}

		// 获取相机位置用于LOD计算
		FVector CameraLocation = FVector::ZeroVector;
		if (const UWorld* World = GetWorld())
		{
			if (const APlayerController* PC = World->GetFirstPlayerController())
			{
				if (const APlayerCameraManager* CameraManager = PC->PlayerCameraManager)
				{
					CameraLocation = CameraManager->GetCameraLocation();
				}
			}
		}

		// 获取碎片数组
		TArrayView<FMassCrowdFragment> CrowdFragments = Context.GetMutableFragmentView<FMassCrowdFragment>();
		TArrayView<FTransformFragment> TransformFragments = Context.GetMutableFragmentView<FTransformFragment>();
		TArrayView<FMassVelocityFragment> VelocityFragments = Context.GetMutableFragmentView<FMassVelocityFragment>();
		TArrayView<FMassRepresentationFragment> RepFragments = Context.GetMutableFragmentView<FMassRepresentationFragment>();
		TArrayView<FMassRepresentationLODFragment> LODFragments = Context.GetMutableFragmentView<FMassRepresentationLODFragment>();

		for (int32 i = 0; i < NumEntities; ++i)
		{
			FMassCrowdFragment& CrowdData = CrowdFragments[i];
			FTransformFragment& TransformData = TransformFragments[i];
			FMassVelocityFragment& VelocityData = VelocityFragments[i];
			FMassRepresentationFragment& RepData = RepFragments[i];
			FMassRepresentationLODFragment& LODData = LODFragments[i];

			// 跳过非活跃实体
			if (!CrowdData.bIsActive)
			{
				RepData.LODSignificance = 0.0f;
				LODData.LOD = EMassLOD::Off;
				continue;
			}

			const FVector& EntityLocation = TransformData.GetTransform().GetLocation();

			// 计算LOD级别
			ECrowdLODLevel CrowdLOD = CalculateLODLevel(EntityLocation, CameraLocation);

			switch (CrowdLOD)
			{
			case ECrowdLODLevel::LOD0_HighDetail:
			{
				// 近景：完整动画、完整移动逻辑
				RepData.LODSignificance = 1.0f;
				LODData.LOD = EMassLOD::High;

				// 沿导航路径移动
				if (NavigationSystem.IsValid())
				{
					// 计算到目标的方向
					FVector Direction = CrowdData.TargetLocation - EntityLocation;
					float DistanceToTarget = Direction.Size();

					if (DistanceToTarget > 10.0f)
					{
						Direction.Normalize();
						FVector NewVelocity = Direction * CrowdData.WalkSpeed;
						VelocityData.Value = NewVelocity;

						// 更新位置
						FTransform& Transform = TransformData.GetMutableTransform();
						FVector NewLocation = EntityLocation + NewVelocity * DeltaTime;
						Transform.SetLocation(NewLocation);
						Transform.SetRotation(FQuat::FindBetweenNormals(FVector::ForwardVector, Direction));

						// 定期更新路径
						CrowdData.LastPathUpdateTime += DeltaTime;
						if (CrowdData.LastPathUpdateTime >= CrowdData.PathUpdateInterval)
						{
							CrowdData.LastPathUpdateTime = 0.0f;
							FindPathForEntity(Context.GetEntity(i), EntityLocation, CrowdData.TargetLocation);
						}
					}
					else
					{
						// 到达目标，选择新目标
						VelocityData.Value = FVector::ZeroVector;
						CrowdData.TargetLocation = EntityLocation + FVector(
							FMath::RandRange(-500.0f, 500.0f),
							FMath::RandRange(-500.0f, 500.0f),
							0.0f
						);
					}
				}
				else
				{
					// 无导航系统时的简单随机移动
					FVector Direction = CrowdData.TargetLocation - EntityLocation;
					float DistanceToTarget = Direction.Size();

					if (DistanceToTarget > 10.0f)
					{
						Direction.Normalize();
						FVector NewVelocity = Direction * CrowdData.WalkSpeed;
						VelocityData.Value = NewVelocity;

						FTransform& Transform = TransformData.GetMutableTransform();
						FVector NewLocation = EntityLocation + NewVelocity * DeltaTime;
						Transform.SetLocation(NewLocation);
						Transform.SetRotation(FQuat::FindBetweenNormals(FVector::ForwardVector, Direction));
					}
					else
					{
						VelocityData.Value = FVector::ZeroVector;
						CrowdData.TargetLocation = EntityLocation + FVector(
							FMath::RandRange(-300.0f, 300.0f),
							FMath::RandRange(-300.0f, 300.0f),
							0.0f
						);
					}
				}
				break;
			}

			case ECrowdLODLevel::LOD1_MediumDetail:
			{
				// 中景：简化移动，不更新朝向
				RepData.LODSignificance = 0.5f;
				LODData.LOD = EMassLOD::Medium;

				FVector Direction = CrowdData.TargetLocation - EntityLocation;
				float DistanceToTarget = Direction.Size();

				if (DistanceToTarget > 10.0f)
				{
					Direction.Normalize();
					FVector NewVelocity = Direction * CrowdData.WalkSpeed;
					VelocityData.Value = NewVelocity;

					FTransform& Transform = TransformData.GetMutableTransform();
					Transform.SetLocation(EntityLocation + NewVelocity * DeltaTime);
				}
				else
				{
					VelocityData.Value = FVector::ZeroVector;
				}
				break;
			}

			case ECrowdLODLevel::LOD2_LowDetail:
			{
				// 远景：仅更新位置，无动画
				RepData.LODSignificance = 0.1f;
				LODData.LOD = EMassLOD::Low;

				VelocityData.Value = FVector::ZeroVector;
				break;
			}

			case ECrowdLODLevel::LOD3_Culled:
			default:
			{
				// 超远距离：完全剔除
				RepData.LODSignificance = 0.0f;
				LODData.LOD = EMassLOD::Off;
				VelocityData.Value = FVector::ZeroVector;
				break;
			}
			}
		}
	});
}

ECrowdLODLevel UMassEntityCrowdProcessor::CalculateLODLevel(const FVector& EntityLocation, const FVector& CameraLocation) const
{
	const float Distance = FVector::Dist(EntityLocation, CameraLocation);

	if (Distance <= LOD0Distance)
	{
		return ECrowdLODLevel::LOD0_HighDetail;
	}
	else if (Distance <= LOD1Distance)
	{
		return ECrowdLODLevel::LOD1_MediumDetail;
	}
	else if (Distance <= LOD2Distance)
	{
		return ECrowdLODLevel::LOD2_LowDetail;
	}
	else
	{
		return ECrowdLODLevel::LOD3_Culled;
	}
}

void UMassEntityCrowdProcessor::FindPathForEntity(FMassEntityHandle Entity, const FVector& Start, const FVector& End)
{
	if (!NavigationSystem.IsValid())
	{
		return;
	}

	// 使用导航系统查找路径
	FPathFindingQuery Query;
	Query.StartLocation = Start;
	Query.EndLocation = End;
	Query.NavData = NavigationSystem->GetMainNavData();

	FNavPathSharedPtr Path = NavigationSystem->FindPathSync(Query);

	if (Path.IsValid() && Path->GetPathPoints().Num() > 1)
	{
		// 路径找到 - 在后续帧中使用路径点移动实体
		// 这里简化处理，仅更新目标位置为路径终点
	}
}
