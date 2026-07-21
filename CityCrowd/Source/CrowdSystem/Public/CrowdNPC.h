#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "CrowdSystemParameters.h"
#include "CrowdNPC.generated.h"

class USkeletalMeshComponent;
class UStaticMeshComponent;
class UFloatingPawnMovement;
class UCapsuleComponent;

/**
 * 人群NPC Actor
 * 代表城市中的单个行人NPC，可被Mass Entity系统管理
 */
UCLASS(BlueprintType, Blueprintable)
class CROWDSYSTEM_API ACrowdNPC : public AActor
{
	GENERATED_BODY()

public:
	ACrowdNPC();

	virtual void Tick(float DeltaTime) override;

	// ---- 配置 ----

	/** 初始化NPC */
	UFUNCTION(BlueprintCallable, Category = "CrowdNPC")
	void InitializeNPC(ENPCProfession InProfession, ENPCActivityState InActivity);

	/** 设置行走速度 */
	UFUNCTION(BlueprintCallable, Category = "CrowdNPC")
	void SetWalkSpeed(float Speed);

	/** 获取当前行走速度 */
	UFUNCTION(BlueprintCallable, Category = "CrowdNPC")
	float GetWalkSpeed() const { return WalkSpeed; }

	/** 设置巡逻区域中心 */
	UFUNCTION(BlueprintCallable, Category = "CrowdNPC")
	void SetPatrolCenter(const FVector& Center, float Radius);

	/** 设置目标位置 */
	UFUNCTION(BlueprintCallable, Category = "CrowdNPC")
	void SetTargetLocation(const FVector& Target);

	/** 获取当前目标位置 */
	UFUNCTION(BlueprintCallable, Category = "CrowdNPC")
	FVector GetTargetLocation() const { return TargetLocation; }

	// ---- 状态 ----

	/** 获取职业 */
	UFUNCTION(BlueprintCallable, Category = "CrowdNPC")
	ENPCProfession GetProfession() const { return Profession; }

	/** 获取活动状态 */
	UFUNCTION(BlueprintCallable, Category = "CrowdNPC")
	ENPCActivityState GetActivityState() const { return ActivityState; }

	/** 是否正在移动 */
	UFUNCTION(BlueprintCallable, Category = "CrowdNPC")
	bool IsMoving() const { return bIsMoving; }

	/** 是否由Mass Entity管理 */
	UFUNCTION(BlueprintCallable, Category = "CrowdNPC")
	bool IsManagedByMassEntity() const { return bManagedByMassEntity; }

	/** 设置Mass Entity管理模式 */
	void SetMassEntityManaged(bool bManaged) { bManagedByMassEntity = bManaged; }

	// ---- 组件 ----

	/** 骨骼网格组件（主身体） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> SkeletalMesh;

	/** 静态网格组件（Fallback） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> FallbackMesh;

	/** 碰撞体 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCapsuleComponent> CapsuleCollision;

	/** 移动组件 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UFloatingPawnMovement> MovementComponent;

protected:
	virtual void BeginPlay() override;

	/** 简单随机巡逻逻辑 */
	void UpdatePatrolBehavior(float DeltaTime);

	/** 沿导航路径移动 */
	void UpdateNavMeshMovement(float DeltaTime);

	/** 选择下一个巡逻点 */
	void SelectNextPatrolPoint();

	/** 随机移动逻辑 */
	void RandomWander(float DeltaTime);

private:
	/** NPC职业 */
	UPROPERTY(EditAnywhere, Category = "CrowdNPC")
	ENPCProfession Profession = ENPCProfession::Resident;

	/** 当前活动状态 */
	UPROPERTY(EditAnywhere, Category = "CrowdNPC")
	ENPCActivityState ActivityState = ENPCActivityState::Idle;

	/** 行走速度 (cm/s) */
	UPROPERTY(EditAnywhere, Category = "CrowdNPC|Movement")
	float WalkSpeed = 140.0f;

	/** 跑步速度 (cm/s) */
	UPROPERTY(EditAnywhere, Category = "CrowdNPC|Movement")
	float RunSpeed = 400.0f;

	/** 目标位置 */
	UPROPERTY()
	FVector TargetLocation = FVector::ZeroVector;

	/** 巡逻区域中心 */
	UPROPERTY()
	FVector PatrolCenter = FVector::ZeroVector;

	/** 巡逻半径 */
	UPROPERTY(EditAnywhere, Category = "CrowdNPC|Patrol")
	float PatrolRadius = 500.0f;

	/** 当前巡逻点索引 */
	int32 CurrentPatrolIndex = 0;

	/** 巡逻点列表 */
	UPROPERTY()
	TArray<FVector> PatrolPoints;

	/** 在巡逻点等待时间 */
	UPROPERTY(EditAnywhere, Category = "CrowdNPC|Patrol")
	float WaitTimeAtPoint = 2.0f;

	/** 等待计时器 */
	float WaitTimer = 0.0f;

	/** 是否正在等待 */
	bool bIsWaiting = false;

	/** 是否正在移动 */
	bool bIsMoving = false;

	/** 是否由Mass Entity系统管理 */
	bool bManagedByMassEntity = false;

	/** 巡逻模式：0=随机漫游, 1=巡逻点, 2=导航网格 */
	UPROPERTY(EditAnywhere, Category = "CrowdNPC|Patrol")
	int32 PatrolMode = 0;

	/** 到达目标距离阈值 */
	UPROPERTY(EditAnywhere, Category = "CrowdNPC|Movement")
	float ArrivalDistance = 50.0f;
};
