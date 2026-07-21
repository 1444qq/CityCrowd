#include "CrowdVehicle.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"

ACrowdVehicle::ACrowdVehicle()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.033f; // ~30fps

	// 根碰撞体
	BoxCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("BoxCollision"));
	BoxCollision->SetBoxExtent(FVector(220.0f, 90.0f, 70.0f));
	BoxCollision->SetCollisionProfileName(TEXT("Vehicle"));
	RootComponent = BoxCollision;

	// 车身
	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(BoxCollision);
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));

	// 车轮
	WheelFL = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WheelFL"));
	WheelFL->SetupAttachment(BoxCollision);
	WheelFL->SetRelativeLocation(FVector(120.0f, 80.0f, -30.0f));
	WheelFL->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	WheelFR = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WheelFR"));
	WheelFR->SetupAttachment(BoxCollision);
	WheelFR->SetRelativeLocation(FVector(120.0f, -80.0f, -30.0f));
	WheelFR->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	WheelRL = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WheelRL"));
	WheelRL->SetupAttachment(BoxCollision);
	WheelRL->SetRelativeLocation(FVector(-120.0f, 80.0f, -30.0f));
	WheelRL->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	WheelRR = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WheelRR"));
	WheelRR->SetupAttachment(BoxCollision);
	WheelRR->SetRelativeLocation(FVector(-120.0f, -80.0f, -30.0f));
	WheelRR->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ACrowdVehicle::BeginPlay()
{
	Super::BeginPlay();

	// 初始化目标速度为最大速度
	TargetSpeed = MaxSpeed;

	// 如果没有路径点，生成直线路径
	if (RoutePoints.IsEmpty())
	{
		FVector Forward = GetActorForwardVector();
		for (int32 i = 0; i < 10; ++i)
		{
			RoutePoints.Add(GetActorLocation() + Forward * (i + 1) * 5000.0f);
		}
	}
}

void ACrowdVehicle::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 如果由Mass Entity管理，跳过自身Tick逻辑
	if (bManagedByMassEntity)
	{
		return;
	}

	switch (DriveState)
	{
	case EVehicleDriveState::Driving:
	case EVehicleDriveState::Turning:
		UpdateRoadDriving(DeltaTime);
		break;

	case EVehicleDriveState::WaitingTraffic:
		UpdateRedLightWait(DeltaTime);
		break;

	case EVehicleDriveState::Stopped:
	case EVehicleDriveState::Parked:
		CurrentSpeed = 0.0f;
		break;
	}
}

void ACrowdVehicle::InitializeVehicle(EVehicleType InType, float InMaxSpeed)
{
	VehicleType = InType;
	MaxSpeed = InMaxSpeed;
	TargetSpeed = InMaxSpeed;

	// 根据车辆类型设置不同参数
	switch (InType)
	{
	case EVehicleType::Bus:
		Acceleration = 10.0f;
		Deceleration = 30.0f;
		BoxCollision->SetBoxExtent(FVector(500.0f, 120.0f, 150.0f));
		break;
	case EVehicleType::Truck:
		Acceleration = 12.0f;
		Deceleration = 30.0f;
		BoxCollision->SetBoxExtent(FVector(350.0f, 100.0f, 120.0f));
		break;
	case EVehicleType::Motorcycle:
		Acceleration = 35.0f;
		Deceleration = 50.0f;
		BoxCollision->SetBoxExtent(FVector(100.0f, 40.0f, 50.0f));
		break;
	case EVehicleType::Taxi:
		Acceleration = 25.0f;
		Deceleration = 45.0f;
		break;
	default:
		Acceleration = 20.0f;
		Deceleration = 40.0f;
		break;
	}
}

void ACrowdVehicle::SetRoutePoints(const TArray<FVector>& Points)
{
	RoutePoints = Points;
	CurrentRouteIndex = 0;
}

void ACrowdVehicle::AddRoutePoint(const FVector& Point)
{
	RoutePoints.Add(Point);
}

void ACrowdVehicle::SetTargetSpeed(float Speed)
{
	TargetSpeed = FMath::Clamp(Speed, 0.0f, MaxSpeed);
}

void ACrowdVehicle::StopAtRedLight(float StopDuration)
{
	if (bEmergencyStopped)
	{
		return;
	}

	bIsWaitingAtRedLight = true;
	RedLightWaitTime = StopDuration;
	RedLightRemaining = StopDuration;
	SetDriveState(EVehicleDriveState::WaitingTraffic);
}

void ACrowdVehicle::ResumeFromRedLight()
{
	bIsWaitingAtRedLight = false;
	RedLightRemaining = 0.0f;
	SetDriveState(EVehicleDriveState::Driving);
}

void ACrowdVehicle::EmergencyStop()
{
	bEmergencyStopped = true;
	bIsWaitingAtRedLight = false;
	CurrentSpeed = 0.0f;
	SetDriveState(EVehicleDriveState::Stopped);
}

void ACrowdVehicle::UpdateRoadDriving(float DeltaTime)
{
	if (bEmergencyStopped || RoutePoints.IsEmpty())
	{
		return;
	}

	// 获取当前路径点
	const FVector& TargetPoint = RoutePoints[CurrentRouteIndex];
	const FVector CurrentLocation = GetActorLocation();

	FVector Direction = TargetPoint - CurrentLocation;
	float DistanceToTarget = Direction.Size();

	// 到达路径点，切换到下一个
	if (DistanceToTarget <= RoutePointArrivalDistance)
	{
		CurrentRouteIndex = (CurrentRouteIndex + 1) % RoutePoints.Num();

		// 有一定概率在路径点随机停车
		if (FMath::RandRange(0.0f, 1.0f) < 0.02f)
		{
			bIsWaitingAtRedLight = true;
			RedLightRemaining = FMath::RandRange(3.0f, 10.0f);
			SetDriveState(EVehicleDriveState::WaitingTraffic);
			return;
		}

		return;
	}

	// 更新速度（加速/减速到目标速度）
	float SpeedDelta = CalculateAcceleration() * DeltaTime;
	if (CurrentSpeed < TargetSpeed)
	{
		CurrentSpeed = FMath::Min(CurrentSpeed + SpeedDelta, TargetSpeed);
	}
	else
	{
		CurrentSpeed = FMath::Max(CurrentSpeed - SpeedDelta, TargetSpeed);
	}

	// 根据距离减速
	float BrakeDistance = (CurrentSpeed * CurrentSpeed) / (2.0f * Deceleration * 3.6f * 3.6f) * 100000.0f;
	if (DistanceToTarget < BrakeDistance)
	{
		float SlowSpeed = FMath::Sqrt(2.0f * Deceleration * DistanceToTarget / 100000.0f) * 3.6f;
		CurrentSpeed = FMath::Min(CurrentSpeed, SlowSpeed);
	}

	// 计算移动
	Direction.Normalize();
	float SpeedCmPerSec = CurrentSpeed * 100000.0f / 3600.0f; // km/h -> cm/s
	FVector NewLocation = CurrentLocation + Direction * SpeedCmPerSec * DeltaTime;
	SetActorLocation(NewLocation);

	// 更新朝向
	FRotator TargetRotation = Direction.Rotation();
	FRotator NewRotation = FMath::RInterpTo(GetActorRotation(), TargetRotation, DeltaTime, 3.0f);
	SetActorRotation(NewRotation);

	// 更新车轮旋转
	UpdateWheelRotation(DeltaTime);
}

void ACrowdVehicle::UpdateRedLightWait(float DeltaTime)
{
	RedLightRemaining -= DeltaTime;

	// 减速到0
	float SpeedDelta = Deceleration * DeltaTime;
	CurrentSpeed = FMath::Max(CurrentSpeed - SpeedDelta, 0.0f);

	// 红灯结束
	if (RedLightRemaining <= 0.0f)
	{
		ResumeFromRedLight();
	}
}

float ACrowdVehicle::CalculateAcceleration() const
{
	return Acceleration;
}

void ACrowdVehicle::UpdateWheelRotation(float DeltaTime)
{
	if (CurrentSpeed <= 0.1f)
	{
		return;
	}

	// 计算车轮旋转角度
	float SpeedCmPerSec = CurrentSpeed * 100000.0f / 3600.0f;
	float AngularVelocity = SpeedCmPerSec / WheelRadius; // rad/s
	WheelRotationAccumulator += AngularVelocity * DeltaTime;

	FRotator WheelRotation(0.0f, 0.0f, FMath::RadiansToDegrees(WheelRotationAccumulator));

	if (WheelFL) WheelFL->SetRelativeRotation(WheelRotation);
	if (WheelFR) WheelFR->SetRelativeRotation(WheelRotation);
	if (WheelRL) WheelRL->SetRelativeRotation(WheelRotation);
	if (WheelRR) WheelRR->SetRelativeRotation(WheelRotation);
}

void ACrowdVehicle::SetDriveState(EVehicleDriveState NewState)
{
	EVehicleDriveState OldState = DriveState;
	DriveState = NewState;

	if (OldState != NewState)
	{
		UE_LOG(LogTemp, Verbose, TEXT("CrowdVehicle[%s]: State %d -> %d"), *GetName(), (int32)OldState, (int32)NewState);
	}
}
