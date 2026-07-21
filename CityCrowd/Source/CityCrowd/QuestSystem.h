#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "QuestSystem.generated.h"

/** 任务状态 */
UENUM(BlueprintType)
enum class EQuestStatus : uint8
{
    Locked      UMETA(DisplayName = "未解锁"),
    Available   UMETA(DisplayName = "可接取"),
    Active      UMETA(DisplayName = "进行中"),
    Completed   UMETA(DisplayName = "已完成"),
    Failed      UMETA(DisplayName = "已失败")
};

/** 任务目标类型 */
UENUM(BlueprintType)
enum class EQuestObjectiveType : uint8
{
    ReachLocation   UMETA(DisplayName = "到达地点"),
    TalkToNPC       UMETA(DisplayName = "与NPC对话"),
    CollectItem     UMETA(DisplayName = "收集物品"),
    EliminateTarget UMETA(DisplayName = "消灭目标")
};

/** 任务目标 */
USTRUCT(BlueprintType)
struct FQuestObjective
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FText Description;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    EQuestObjectiveType Type;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 TargetCount = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 CurrentCount = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FName TargetID; // NPC名字或位置标识

    bool IsComplete() const { return CurrentCount >= TargetCount; }
};

/** 任务奖励 */
USTRUCT(BlueprintType)
struct FQuestReward
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 Money = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 Experience = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TArray<FName> ItemIDs;
};

/** 任务数据 */
USTRUCT(BlueprintType)
struct FQuestData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FName QuestID;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FText QuestName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FText Description;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    EQuestStatus Status = EQuestStatus::Locked;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TArray<FQuestObjective> Objectives;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FQuestReward Reward;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TArray<FName> PrerequisiteQuestIDs; // 前置任务

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    bool bIsMainQuest = false;

    bool IsAllObjectivesComplete() const
    {
        for (const FQuestObjective& Obj : Objectives)
        {
            if (!Obj.IsComplete()) return false;
        }
        return Objectives.Num() > 0;
    }
};

/** 任务系统 */
UCLASS()
class CITYCROWD_API UQuestSystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    /** 获取所有任务 */
    UFUNCTION(BlueprintCallable, Category = "Quest")
    TArray<FQuestData> GetAllQuests() const { return Quests; }

    /** 获取活跃任务 */
    UFUNCTION(BlueprintCallable, Category = "Quest")
    TArray<FQuestData> GetActiveQuests() const;

    /** 获取可接取任务 */
    UFUNCTION(BlueprintCallable, Category = "Quest")
    TArray<FQuestData> GetAvailableQuests() const;

    /** 接受任务 */
    UFUNCTION(BlueprintCallable, Category = "Quest")
    bool AcceptQuest(FName QuestID);

    /** 完成任务 */
    UFUNCTION(BlueprintCallable, Category = "Quest")
    bool CompleteQuest(FName QuestID);

    /** 更新任务目标进度 */
    UFUNCTION(BlueprintCallable, Category = "Quest")
    bool UpdateObjective(FName QuestID, int32 ObjectiveIndex, int32 Progress);

    /** 获取任务 */
    UFUNCTION(BlueprintCallable, Category = "Quest")
    FQuestData GetQuest(FName QuestID) const;

    /** 获取玩家金钱 */
    UFUNCTION(BlueprintCallable, Category = "Quest")
    int32 GetPlayerMoney() const { return PlayerMoney; }

    // 委托
    DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnQuestAccepted, FName, QuestID);
    DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnQuestCompleted, FName, QuestID);
    DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnObjectiveUpdated, FName, QuestID, int32, ObjectiveIndex);

    UPROPERTY(BlueprintAssignable, Category = "Quest")
    FOnQuestAccepted OnQuestAccepted;

    UPROPERTY(BlueprintAssignable, Category = "Quest")
    FOnQuestCompleted OnQuestCompleted;

    UPROPERTY(BlueprintAssignable, Category = "Quest")
    FOnObjectiveUpdated OnObjectiveUpdated;

protected:
    /** 初始化预设任务 */
    void InitializeDefaultQuests();

    /** 检查并解锁依赖任务 */
    void CheckPrerequisites();

    /** 所有任务 */
    UPROPERTY()
    TArray<FQuestData> Quests;

    /** 玩家金钱 */
    UPROPERTY()
    int32 PlayerMoney = 0;
};
