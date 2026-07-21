#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CrowdVehicle.generated.h"

class UStaticMeshComponent;
class UBoxComponent;

/** 车辆驾驶状态 */
UENUM(BlueprintType)
enum class EVehicleDriveState : uint8
{
	Driving			UMETA(DisplayName = "行驶中"),
	Stopped			UMETA(DisplayName = "停车"),
	WaitingTraffic	UMETA(DisplayName = "等红灯"),
	Turning			UMETA(DisplayName = "转弯中"),
	Parked			UMETA(DisplayName = "已停泊")
};

/** 车辆类型 */
UENUM(BlueprintType)
enum class EVehicleType : uint8
{
	Sedan			UMETA(DisplayName = "轿车"),
	SUV				UMETA(DisplayName = "SUV"),
	Truck			UMETA(DisplayName = "卡车"),
	Bus				UMETA(DisplayName = "公交车"),
	Taxi			UMETA(DisplayName = "出租车"),
	Motorcycle		UMETA(DisplayName = "摩托车")
};

/**
 * 城市车辆Actor
 * 沿道路行驶，支持速度控制和交通灯模拟
 */
UCLASS(BlueprintType, Blueprintable)
class CROWDSYSTEM_API ACrowdVehicle : public AActor
{
	GENERATED_BODY()

public:
	ACrowdVehicle();

	virtual void Tick(float DeltaTime) override;

	// ---- 配置 ----

	/** 初始化车辆 */
	UFUNCTION(BlueprintCallable, Category = "CrowdVehicle")
	void InitializeVehicle(EVehicleType InType, float InMaxSpeed);

	/** 设置行驶路径点 */
	UFUNCTION(BlueprintCallable, Category = "CrowdVehicle")
	void SetRoutePoints(const TArray<FVector>& Points);

	/** 添加行驶路径点 */
	UFUNCTION(BlueprintCallable, Category = "CrowdVehicle")
	void AddRoutePoint(const FVector& Point);

	/** 设置目标速度 */
	UFUNCTION(BlueprintCallable, Category = "CrowdVehicle")
	void SetTargetSpeed(float Speed);

	/** 获取当前速度 (km/h) */
	UFUNCTION(BlueprintCallable, Category = "CrowdVehicle")
	float GetCurrentSpeed() const { return CurrentSpeed; }

	/** 获取最大速度 (km/h) */
	UFUNCTION(BlueprintCallable, Category = "CrowdVehicle")
	float GetMaxSpeed() const { return MaxSpeed; }

	// ---- 交通控制 ----

	/** 遇到红灯停车 */
	UFUNCTION(BlueprintCallable, Category = "CrowdVehicle|Traffic")
	void StopAtRedLight(float StopDuration);

	/** 红灯变绿，继续行驶 */
	UFUNCTION(BlueprintCallable, Category = "CrowdVehicle|Traffic")
	void ResumeFromRedLight();

	/** 是否在等红灯 */
	UFUNCTION(BlueprintCallable, Category = "CrowdVehicle|Traffic")
	bool IsWaitingAtRedLight() const { return bIsWaitingAtRedLight; }

	/** 紧急停车 */
	UFUNCTION(BlueprintCallable, Category = "CrowdVehicle|Traffic")
	void EmergencyStop();

	// ---- 状态 ----

	/** 获取驾驶状态 */
	UFUNCTION(BlueprintCallable, Category = "CrowdVehicle")
	EVehicleDriveState GetDriveState() const { return DriveState; }

	/** 获取车辆类型 */
	UFUNCTION(BlueprintCallable, Category = "CrowdVehicle")
	EVehicleType GetVehicleType() const { return VehicleType; }

	/** 是否由Mass Entity管理 */
	UFUNCTION(BlueprintCallable, Category = "CrowdVehicle")
	bool IsManagedByMassEntity() const { return bManagedByMassEntity; }

	/** 设置Mass Entity管理模式 */
	void SetMassEntityManaged(bool bManaged) { bManagedByMassEntity = bManaged; }

	// ---- 组件 ----

	/** 车身静态网格 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	/** 碰撞体 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> BoxCollision;

	/** 前轮左 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> WheelFL;

	/** 前轮右 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> WheelFR;

	/** 后轮左 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> WheelRL;

	/** 后轮右 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> WheelRR;

protected:
	virtual void BeginPlay() override;

	/** 更新沿道路行驶 */
	void UpdateRoadDriving(float DeltaTime);

	/** 更新红灯等待 */
	void UpdateRedLightWait(float DeltaTime);

	/** 计算加速度 */
	float CalculateAcceleration() const;

	/** 更新车轮旋转 */
	void UpdateWheelRotation(float DeltaTime);

	/** 设置驾驶状态 */
	void SetDriveState(EVehicleDriveState NewState);

private:
	/** 车辆类型 */
	UPROPERTY(EditAnywhere, Category = "CrowdVehicle")
	EVehicleType VehicleType = EVehicleType::Sedan;

	/** 驾驶状态 */
	EVehicleDriveState DriveState = EVehicleDriveState::Driving;

	/** 当前速度 (km/h) */
	UPROPERTY(EditAnywhere, Category = "CrowdVehicle|Speed")
	float CurrentSpeed = 0.0f;

	/** 目标速度 (km/h) */
	float TargetSpeed = 50.0f;

	/** 最大速度 (km/h) */
	UPROPERTY(EditAnywhere, Category = "CrowdVehicle|Speed")
	float MaxSpeed = 50.0f;

	/** 加速度 (km/h per second) */
	UPROPERTY(EditAnywhere, Category = "CrowdVehicle|Speed")
	float Acceleration = 20.0f;

	/** 减速度 (km/h per second) */
	UPROPERTY(EditAnywhere, Category = "CrowdVehicle|Speed")
	float Deceleration = 40.0f;

	/** 行驶路径点 */
	UPROPERTY()
	TArray<FVector> RoutePoints;

	/** 当前路径点索引 */
	int32 CurrentRouteIndex = 0;

	/** 到达路径点距离阈值 */
	UPROPERTY(EditAnywhere, Category = "CrowdVehicle|Route")
	float RoutePointArrivalDistance = 200.0f;

	/** 红灯等待时间 */
	float RedLightWaitTime = 0.0f;

	/** 红灯剩余等待时间 */
	float RedLightRemaining = 0.0f;

	/** 是否在等红灯 */
	bool bIsWaitingAtRedLight = false;

	/** 是否由Mass Entity管理 */
	bool bManagedByMassEntity = false;

	/** 紧急停车标志 */
	bool bEmergencyStopped = false;

	/** 轮子半径 */
	UPROPERTY(EditAnywhere, Category = "CrowdVehicle|Visual")
	float WheelRadius = 35.0f;

	/** 车轮累计旋转角度 */
	float WheelRotationAccumulator = 0.0f;
};
