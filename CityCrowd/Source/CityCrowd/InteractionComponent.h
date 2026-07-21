#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InteractionComponent.generated.h"

class ACrowdNPC;

/** 交互类型 */
UENUM(BlueprintType)
enum class EInteractionType : uint8
{
    Talk        UMETA(DisplayName = "对话"),
    Trade       UMETA(DisplayName = "交易"),
    Quest       UMETA(DisplayName = "任务"),
    Inspect     UMETA(DisplayName = "观察")
};

/** 对话行 */
USTRUCT(BlueprintType)
struct FDialogLine
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FText SpeakerName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FText DialogText;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float DisplayDuration = 3.0f;
};

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class CITYCROWD_API UInteractionComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UInteractionComponent();

    /** 执行交互 */
    UFUNCTION(BlueprintCallable, Category = "Interaction")
    void PerformInteraction();

    /** 检测前方是否有可交互对象 */
    UFUNCTION(BlueprintCallable, Category = "Interaction")
    AActor* FindInteractableActor() const;

    /** 获取当前交互目标 */
    UFUNCTION(BlueprintCallable, Category = "Interaction")
    AActor* GetCurrentTarget() const { return CurrentTarget; }

    /** 是否正在交互 */
    UFUNCTION(BlueprintCallable, Category = "Interaction")
    bool IsInteracting() const { return bIsInteracting; }

    /** 获取提示文本 */
    UFUNCTION(BlueprintCallable, Category = "Interaction")
    FText GetInteractionPrompt() const;

    // 委托
    DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInteractionStarted, AActor*, Target);
    DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInteractionEnded, AActor*, Target);

    UPROPERTY(BlueprintAssignable, Category = "Interaction")
    FOnInteractionStarted OnInteractionStarted;

    UPROPERTY(BlueprintAssignable, Category = "Interaction")
    FOnInteractionEnded OnInteractionEnded;

    /** 交互检测距离 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
    float InteractionRange = 300.0f;

    /** 交互检测半径 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
    float InteractionRadius = 100.0f;

protected:
    /** 当前交互目标 */
    UPROPERTY()
    AActor* CurrentTarget = nullptr;

    /** 是否正在交互 */
    bool bIsInteracting = false;

    /** 获取交互类型 */
    EInteractionType DetermineInteractionType(AActor* Target) const;

    /** 执行对话 */
    void PerformDialog(AActor* Target);

    /** 执行交易 */
    void PerformTrade(AActor* Target);

    /** 执行任务交互 */
    void PerformQuestInteraction(AActor* Target);

    /** 结束交互 */
    void EndInteraction();
};
