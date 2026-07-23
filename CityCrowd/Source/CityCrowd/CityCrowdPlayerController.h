#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CityCrowdPlayerController.generated.h"

class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

UCLASS()
class CITYCROWD_API ACityCrowdPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    ACityCrowdPlayerController();

    virtual void BeginPlay() override;
    virtual void SetupInputComponent() override;

    /** 切换飞行/观察模式 */
    UFUNCTION(BlueprintCallable, Category = "CityCrowd")
    void ToggleFlyMode();

    /** 是否在飞行模式 */
    UFUNCTION(BlueprintCallable, Category = "CityCrowd")
    bool IsInFlyMode() const { return bFlyMode; }

    /** 获取当前游戏时间字符串 */
    UFUNCTION(BlueprintCallable, Category = "CityCrowd")
    FString GetGameTimeString() const;

    /** 获取HUD显示数据 */
    UFUNCTION(BlueprintCallable, Category = "CityCrowd")
    int32 GetActiveNPCCount() const;

    UFUNCTION(BlueprintCallable, Category = "CityCrowd")
    int32 GetActiveVehicleCount() const;

protected:
    // Enhanced Input
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    UInputMappingContext* DefaultMappingContext;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    UInputAction* MoveAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    UInputAction* LookAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    UInputAction* JumpAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    UInputAction* SprintAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    UInputAction* InteractAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    UInputAction* FlyModeAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    UInputAction* PauseAction;

    void OnMove(const FInputActionValue& Value);
    void OnLook(const FInputActionValue& Value);
    void OnJump();
    void OnStopJump();
    void OnSprintStart();
    void OnSprintStop();
    void OnInteract();
    void OnPause();
    void OnToggleFly(const FInputActionValue& Value);

    /** 飞行模式 */
    bool bFlyMode = false;

    /** 飞行速度 */
    UPROPERTY(EditAnywhere, Category = "FlyMode")
    float FlySpeed = 2000.0f;

    /** 飞行加速 */
    UPROPERTY(EditAnywhere, Category = "FlyMode")
    float FlyFastSpeed = 8000.0f;

    /** 鼠标灵敏度 */
    UPROPERTY(EditAnywhere, Category = "Input")
    float MouseSensitivity = 1.0f;
};
