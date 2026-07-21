#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "MassEntityTypes.h"
#include "MassCommonFragments.h"
#include "MassMovementFragments.h"
#include "MassLODFragments.h"
#include "MassRepresentationFragments.h"
#include "MassNavigationFragments.h"
#include "MassEntityCrowdProcessor.generated.h"

struct FMassEntityQuery;

/** NPC 人群状态碎片 - 附加在Mass实体上的自定义数据 */
USTRUCT()
struct CROWDSYSTEM_API FMassCrowdFragment : public FMassFragment
{
	GENERATED_BODY()

	/** NPC职业 */
	UPROPERTY()
	uint8 Profession = 0;

	/** 当前活动状态 */
	UPROPERTY()
	uint8 ActivityState = 0;

	/** 是否活跃 */
	UPROPERTY()
	bool bIsActive = true;

	/** 目标位置 */
	UPROPERTY()
	FVector TargetLocation = FVector::ZeroVector;

	/** 行走速度 (cm/s) */
	UPROPERTY()
	float WalkSpeed = 140.0f;

	/** 所属区域类型 */
	UPROPERTY()
	uint8 DistrictType = 0;

	/** 上次路径更新时间 */
	UPROPERTY()
	float LastPathUpdateTime = 0.0f;

	/** 路径更新间隔 */
	UPROPERTY()
	float PathUpdateInterval = 2.0f;
};

/** NPC LOD 级别 */
UENUM()
enum class ECrowdLODLevel : uint8
{
	LOD0_HighDetail		UMETA(DisplayName = "近景 - 完整动画"),
	LOD1_MediumDetail	UMETA(DisplayName = "中景 - 简化动画"),
	LOD2_LowDetail		UMETA(DisplayName = "远景 - 仅位置"),
	LOD3_Culled			UMETA(DisplayName = "已剔除")
};

/**
 * Mass Entity 人群处理器
 * 负责每帧更新所有Mass NPC实体的位置、状态和LOD
 */
UCLASS()
class CROWDSYSTEM_API UMassEntityCrowdProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
	UMassEntityCrowdProcessor();

	/** 设置人群管理器引用 */
	void SetCrowdManager(class ACrowdManager* InCrowdManager);

	/** 设置导航系统 */
	void SetNavigationSystem(class UNavigationSystemV1* InNavSystem);

protected:
	virtual void ConfigureQueries() override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	/** 更新实体位置（沿导航路径移动） */
	void UpdateEntityMovement(FMassEntityManager& EntityManager, FMassExecutionContext& Context, float DeltaTime);

	/** 更新LOD级别 */
	void UpdateEntityLOD(FMassEntityManager& EntityManager, FMassExecutionContext& Context);

	/** 更新实体活跃状态 */
	void UpdateEntityActivity(FMassEntityManager& EntityManager, FMassExecutionContext& Context);

	/** 计算LOD级别 */
	ECrowdLODLevel CalculateLODLevel(const FVector& EntityLocation, const FVector& CameraLocation) const;

	/** 为实体查找导航路径 */
	void FindPathForEntity(FMassEntityHandle Entity, const FVector& Start, const FVector& End);

	/** 实体查询 - 所有人群实体 */
	FMassEntityQuery EntityQuery;

	/** 人群管理器引用 */
	TWeakObjectPtr<class ACrowdManager> CrowdManager;

	/** 导航系统引用 */
	TWeakObjectPtr<class UNavigationSystemV1> NavigationSystem;

	/** LOD 距离阈值 */
	UPROPERTY(EditAnywhere, Category = "LOD")
	float LOD0Distance = 3000.0f;		// 近景距离 (cm)

	UPROPERTY(EditAnywhere, Category = "LOD")
	float LOD1Distance = 8000.0f;		// 中景距离 (cm)

	UPROPERTY(EditAnywhere, Category = "LOD")
	float LOD2Distance = 15000.0f;		// 远景距离 (cm)

	/** 每帧处理的最大实体数 */
	UPROPERTY(EditAnywhere, Category = "Performance")
	int32 MaxEntitiesPerFrame = 5000;

	/** 路径查找超时 */
	UPROPERTY(EditAnywhere, Category = "Navigation")
	float PathFindTimeout = 0.005f;

	/** 上一帧时间 */
	float LastDeltaTime = 0.0f;

	/** 当前处理的实体偏移 */
	int32 CurrentEntityOffset = 0;
};
