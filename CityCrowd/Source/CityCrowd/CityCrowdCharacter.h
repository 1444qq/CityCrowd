#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CityCrowdCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInteractionComponent;
class USphereComponent;

UCLASS()
class CITYCROWD_API ACityCrowdCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    ACityCrowdCharacter();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

    /** 尝试与前方NPC交互 */
    UFUNCTION(BlueprintCallable, Category = "Interaction")
    void TryInteract();

    /** 获取交互组件 */
    UFUNCTION(BlueprintCallable, Category = "Interaction")
    UInteractionComponent* GetInteractionComponent() const { return InteractionComp; }

    /** SpringArm组件 */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    USpringArmComponent* CameraBoom;

    /** 跟随相机 */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    UCameraComponent* FollowCamera;

protected:
    /** 交互组件 */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
    UInteractionComponent* InteractionComp;

    /** 基础移动速度 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
    float WalkSpeed = 400.0f;

    /** 冲刺速度 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
    float SprintSpeed = 600.0f;
};
