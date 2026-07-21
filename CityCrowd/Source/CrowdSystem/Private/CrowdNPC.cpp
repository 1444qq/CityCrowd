#include "CrowdNPC.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "NavigationSystem.h"
#include "Engine/World.h"

ACrowdNPC::ACrowdNPC()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.033f; // ~30fps

	// 创建根碰撞体
	CapsuleCollision = CreateDefaultSubobject<UCapsuleComponent>(TEXT("CapsuleCollision"));
	CapsuleCollision->InitCapsuleSize(35.0f, 90.0f);
	CapsuleCollision->SetCollisionProfileName(TEXT("Pawn"));
	RootComponent = CapsuleCollision;

	// 创建骨骼网格组件
	SkeletalMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SkeletalMesh"));
	SkeletalMesh->SetupAttachment(CapsuleCollision);
	SkeletalMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SkeletalMesh->SetVisibility(false);

	// 创建Fallback静态网格组件
	FallbackMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FallbackMesh"));
	FallbackMesh->SetupAttachment(CapsuleCollision);
	FallbackMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FallbackMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -90.0f));
	FallbackMesh->SetRelativeScale3D(FVector(0.6f, 0.6f, 1.8f));

	// 创建移动组件
	MovementComponent = CreateDefaultSubobject<UFloatingPawnMovement>(TEXT("MovementComponent"));
	MovementComponent->MaxSpeed = WalkSpeed;
	MovementComponent->Acceleration = 500.0f;
	MovementComponent->Deceleration = 1000.0f;
}

void ACrowdNPC::BeginPlay()
{
	Super::BeginPlay();

	// 生成巡逻点
	if (PatrolMode == 1 && PatrolRadius > 0.0f)
	{
		const int32 NumPoints = FMath::RandRange(3, 6);
		for (int32 i = 0; i < NumPoints; ++i)
		{
			float Angle = (360.0f / NumPoints) * i + FMath::RandRange(-20.0f, 20.0f);
			float Dist = PatrolRadius * FMath::RandRange(0.3f, 1.0f);
			FVector Point = PatrolCenter + FVector(
				FMath::Cos(FMath::DegreesToRadians(Angle)) * Dist,
				FMath::Sin(FMath::DegreesToRadians(Angle)) * Dist,
				0.0f
			);
			PatrolPoints.Add(Point);
		}
	}

	// 初始目标
	if (TargetLocation.IsZero())
	{
		SelectNextPatrolPoint();
	}
}

void ACrowdNPC::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 如果由Mass Entity管理，跳过自身Tick逻辑
	if (bManagedByMassEntity)
	{
		return;
	}

	switch (PatrolMode)
	{
	case 0:
		RandomWander(DeltaTime);
		break;
	case 1:
		UpdatePatrolBehavior(DeltaTime);
		break;
	case 2:
		UpdateNavMeshMovement(DeltaTime);
		break;
	default:
		break;
	}
}

void ACrowdNPC::InitializeNPC(ENPCProfession InProfession, ENPCActivityState InActivity)
{
	Profession = InProfession;
	ActivityState = InActivity;

	switch (Profession)
	{
	case ENPCProfession::OfficeWorker:
		WalkSpeed = 160.0f;
		break;
	case ENPCProfession::Tourist:
		WalkSpeed = 100.0f;
		break;
	case ENPCProfession::Student:
		WalkSpeed = 150.0f;
		break;
	default:
		WalkSpeed = 140.0f;
		break;
	}

	MovementComponent->MaxSpeed = WalkSpeed;
}

void ACrowdNPC::SetWalkSpeed(float Speed)
{
	WalkSpeed = FMath::Clamp(Speed, 50.0f, 600.0f);
	MovementComponent->MaxSpeed = WalkSpeed;
}

void ACrowdNPC::SetPatrolCenter(const FVector& Center, float Radius)
{
	PatrolCenter = Center;
	PatrolRadius = FMath::Max(Radius, 100.0f);

	// 重新生成巡逻点
	PatrolPoints.Empty();
	const int32 NumPoints = FMath::RandRange(3, 6);
	for (int32 i = 0; i < NumPoints; ++i)
	{
		float Angle = (360.0f / NumPoints) * i + FMath::RandRange(-20.0f, 20.0f);
		float Dist = PatrolRadius * FMath::RandRange(0.3f, 1.0f);
		FVector Point = PatrolCenter + FVector(
			FMath::Cos(FMath::DegreesToRadians(Angle)) * Dist,
			FMath::Sin(FMath::DegreesToRadians(Angle)) * Dist,
			0.0f
		);
		PatrolPoints.Add(Point);
	}
}

void ACrowdNPC::SetTargetLocation(const FVector& Target)
{
	TargetLocation = Target;
	bIsWaiting = false;
}

void ACrowdNPC::UpdatePatrolBehavior(float DeltaTime)
{
	if (bIsWaiting)
	{
		WaitTimer += DeltaTime;
		if (WaitTimer >= WaitTimeAtPoint)
		{
			bIsWaiting = false;
			WaitTimer = 0.0f;
			SelectNextPatrolPoint();
		}
		return;
	}

	if (PatrolPoints.IsEmpty())
	{
		return;
	}

	const FVector CurrentLocation = GetActorLocation();
	FVector Direction = TargetLocation - CurrentLocation;
	float DistanceToTarget = Direction.Size();

	if (DistanceToTarget <= ArrivalDistance)
	{
		// 到达巡逻点，等待
		bIsWaiting = true;
		bIsMoving = false;
		MovementComponent->Velocity = FVector::ZeroVector;
		return;
	}

	// 向目标移动
	Direction.Normalize();
	bIsMoving = true;

	FVector NewLocation = CurrentLocation + Direction * WalkSpeed * DeltaTime;
	SetActorLocation(NewLocation);

	// 更新朝向
	FRotator TargetRotation = Direction.Rotation();
	FRotator CurrentRotation = GetActorRotation();
	FRotator NewRotation = FMath::RInterpTo(CurrentRotation, TargetRotation, DeltaTime, 5.0f);
	SetActorRotation(NewRotation);

	// 更新移动组件
	MovementComponent->Velocity = Direction * WalkSpeed;
}

void ACrowdNPC::UpdateNavMeshMovement(float DeltaTime)
{
	UNavigationSystemV1* NavSystem = UNavigationSystemV1::GetCurrent(GetWorld());
	if (!NavSystem)
	{
		// Fallback到随机移动
		RandomWander(DeltaTime);
		return;
	}

	const FVector CurrentLocation = GetActorLocation();
	FVector Direction = TargetLocation - CurrentLocation;
	float DistanceToTarget = Direction.Size();

	if (DistanceToTarget <= ArrivalDistance)
	{
		// 到达目标，选择新目标
		SelectNextPatrolPoint();
		bIsMoving = false;
		MovementComponent->Velocity = FVector::ZeroVector;
		return;
	}

	// 向目标移动
	Direction.Normalize();
	bIsMoving = true;

	FVector NewLocation = CurrentLocation + Direction * WalkSpeed * DeltaTime;
	SetActorLocation(NewLocation);

	FRotator TargetRotation = Direction.Rotation();
	FRotator NewRotation = FMath::RInterpTo(GetActorRotation(), TargetRotation, DeltaTime, 5.0f);
	SetActorRotation(NewRotation);

	MovementComponent->Velocity = Direction * WalkSpeed;
}

void ACrowdNPC::SelectNextPatrolPoint()
{
	if (PatrolMode == 0)
	{
		// 随机漫游
		TargetLocation = GetActorLocation() + FVector(
			FMath::RandRange(-PatrolRadius, PatrolRadius),
			FMath::RandRange(-PatrolRadius, PatrolRadius),
			0.0f
		);
	}
	else if (PatrolMode == 1 && PatrolPoints.Num() > 0)
	{
		// 巡逻点循环
		CurrentPatrolIndex = (CurrentPatrolIndex + 1) % PatrolPoints.Num();
		TargetLocation = PatrolPoints[CurrentPatrolIndex];
	}
	else
	{
		// 导航网格模式：在巡逻中心附近随机选点
		UNavigationSystemV1* NavSystem = UNavigationSystemV1::GetCurrent(GetWorld());
		if (NavSystem)
		{
			FNavLocation NavLocation;
			if (NavSystem->GetRandomPointInNavigableRadius(PatrolCenter, PatrolRadius, NavLocation))
			{
				TargetLocation = NavLocation.Location;
			}
			else
			{
				// Fallback
				TargetLocation = PatrolCenter + FVector(
					FMath::RandRange(-PatrolRadius, PatrolRadius),
					FMath::RandRange(-PatrolRadius, PatrolRadius),
					0.0f
				);
			}
		}
	}
}

void ACrowdNPC::RandomWander(float DeltaTime)
{
	const FVector CurrentLocation = GetActorLocation();
	FVector Direction = TargetLocation - CurrentLocation;
	float DistanceToTarget = Direction.Size();

	if (DistanceToTarget <= ArrivalDistance)
	{
		// 到达目标，等待随机时间后选择新目标
		if (!bIsWaiting)
		{
			bIsWaiting = true;
			WaitTimer = 0.0f;
			bIsMoving = false;
			MovementComponent->Velocity = FVector::ZeroVector;
		}

		WaitTimer += DeltaTime;
		if (WaitTimer >= FMath::RandRange(1.0f, WaitTimeAtPoint))
		{
			bIsWaiting = false;
			WaitTimer = 0.0f;
			SelectNextPatrolPoint();
		}
		return;
	}

	bIsWaiting = false;
	bIsMoving = true;
	Direction.Normalize();

	FVector NewLocation = CurrentLocation + Direction * WalkSpeed * DeltaTime;
	SetActorLocation(NewLocation);

	FRotator TargetRotation = Direction.Rotation();
	FRotator NewRotation = FMath::RInterpTo(GetActorRotation(), TargetRotation, DeltaTime, 5.0f);
	SetActorRotation(NewRotation);

	MovementComponent->Velocity = Direction * WalkSpeed;
}
