#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InteractionSystem.generated.h"

class ACrowdNPC;

/** 交互类型 */
UENUM(BlueprintType)
enum class EInteractionType : uint8
{
	None		UMETA(DisplayName = "无"),
	Dialogue	UMETA(DisplayName = "对话"),
	Trade		UMETA(DisplayName = "交易"),
	Quest		UMETA(DisplayName = "任务")
};

/** 单条对话数据 */
USTRUCT(BlueprintType)
struct CITYCROWD_API FDialogueLine
{
	GENERATED_BODY()

	/** 说话者名称 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString SpeakerName;

	/** 对话文本 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText DialogueText;

	/** 语音资源（可选） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<USoundBase> VoiceLine;
};

/** 对话数据 */
USTRUCT(BlueprintType)
struct CITYCROWD_API FDialogueData
{
	GENERATED_BODY()

	/** 对话ID */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName DialogueID;

	/** 对话标题 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText DialogueTitle;

	/** 对话内容行列表 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FDialogueLine> Lines;

	/** 是否可重复 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bRepeatable = false;
};

/** 可交互NPC信息 */
USTRUCT(BlueprintType)
struct CITYCROWD_API FInteractableNPC
{
	GENERATED_BODY()

	/** NPC引用 */
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<ACrowdNPC> NPC;

	/** 交互类型 */
	UPROPERTY(BlueprintReadOnly)
	EInteractionType InteractionType = EInteractionType::Dialogue;

	/** 交互提示文本 */
	UPROPERTY(BlueprintReadOnly)
	FText InteractionPrompt;

	/** 交互距离 */
	UPROPERTY(BlueprintReadOnly)
	float Distance = 0.0f;

	/** 是否在交互范围内 */
	UPROPERTY(BlueprintReadOnly)
	bool bInRange = false;
};

/** 交互事件委托 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInteractableNPCChanged, const FInteractableNPC&, NPCInfo);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDialogueStarted, const FDialogueData&, Dialogue);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDialogueEnded);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDialogueLineChanged, int32, CurrentLineIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTradeRequested, ACrowdNPC*, NPC);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnQuestRequested, ACrowdNPC*, NPC);

/**
 * NPC交互系统组件
 * 挂载到玩家角色上，处理与NPC的检测、对话、交易、任务交互
 */
UCLASS(ClassGroup = (CityCrowd), meta = (BlueprintSpawnableComponent))
class CITYCROWD_API UInteractionSystem : public UActorComponent
{
	GENERATED_BODY()

public:
	UInteractionSystem();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** 尝试与最近的NPC交互 */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void TryInteract();

	/** 获取当前最近的NPC信息 */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	FInteractableNPC GetClosestNPC() const { return CurrentClosestNPC; }

	/** 是否有可交互NPC */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	bool HasInteractableNPC() const { return CurrentClosestNPC.bInRange; }

	/** 获取当前对话数据 */
	UFUNCTION(BlueprintCallable, Category = "Interaction|Dialogue")
	FDialogueData GetCurrentDialogue() const { return CurrentDialogue; }

	/** 获取当前对话行索引 */
	UFUNCTION(BlueprintCallable, Category = "Interaction|Dialogue")
	int32 GetCurrentDialogueLineIndex() const { return CurrentDialogueLineIndex; }

	/** 进入下一行对话 */
	UFUNCTION(BlueprintCallable, Category = "Interaction|Dialogue")
	bool AdvanceDialogue();

	/** 结束对话 */
	UFUNCTION(BlueprintCallable, Category = "Interaction|Dialogue")
	void EndDialogue();

	/** 是否正在对话 */
	UFUNCTION(BlueprintCallable, Category = "Interaction|Dialogue")
	bool IsInDialogue() const { return bInDialogue; }

	/** 注册NPC的对话数据 */
	UFUNCTION(BlueprintCallable, Category = "Interaction|Dialogue")
	void RegisterNPCDialogue(ACrowdNPC* NPC, const FDialogueData& Dialogue);

	/** 为NPC设置默认对话 */
	UFUNCTION(BlueprintCallable, Category = "Interaction|Dialogue")
	void SetDefaultDialogue(const FDialogueData& Dialogue) { DefaultDialogue = Dialogue; }

	// ---- 事件委托 ----

	/** 可交互NPC变化 */
	UPROPERTY(BlueprintAssignable, Category = "Interaction|Events")
	FOnInteractableNPCChanged OnInteractableNPCChanged;

	/** 对话开始 */
	UPROPERTY(BlueprintAssignable, Category = "Interaction|Events")
	FOnDialogueStarted OnDialogueStarted;

	/** 对话结束 */
	UPROPERTY(BlueprintAssignable, Category = "Interaction|Events")
	FOnDialogueEnded OnDialogueEnded;

	/** 对话行变化 */
	UPROPERTY(BlueprintAssignable, Category = "Interaction|Events")
	FOnDialogueLineChanged OnDialogueLineChanged;

	/** 交易请求 */
	UPROPERTY(BlueprintAssignable, Category = "Interaction|Events")
	FOnTradeRequested OnTradeRequested;

	/** 任务请求 */
	UPROPERTY(BlueprintAssignable, Category = "Interaction|Events")
	FOnQuestRequested OnQuestRequested;

	// ---- 配置 ----

	/** 交互检测距离 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	float InteractionDistance = 300.0f;

	/** 交互检测频率 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	float DetectionInterval = 0.2f;

protected:
	/** 检测最近的NPC */
	void DetectClosestNPC();

	/** 判断NPC的交互类型 */
	EInteractionType DetermineInteractionType(ACrowdNPC* NPC) const;

private:
	/** 当前最近的NPC信息 */
	FInteractableNPC CurrentClosestNPC;

	/** 当前对话 */
	FDialogueData CurrentDialogue;

	/** 当前对话行索引 */
	int32 CurrentDialogueLineIndex = 0;

	/** 是否正在对话 */
	bool bInDialogue = false;

	/** 检测计时器 */
	float DetectionTimer = 0.0f;

	/** NPC对话注册表 */
	UPROPERTY()
	TMap<TObjectPtr<ACrowdNPC>, FDialogueData> NPCDialogueMap;

	/** 默认对话 */
	FDialogueData DefaultDialogue;
};
