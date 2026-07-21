#include "QuestSystem.h"
#include "Engine/World.h"

void UQuestSystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    InitializeDefaultQuests();
    UE_LOG(LogTemp, Log, TEXT("QuestSystem initialized with %d quests"), Quests.Num());
}

void UQuestSystem::Deinitialize()
{
    Super::Deinitialize();
}

void UQuestSystem::InitializeDefaultQuests()
{
    // 任务1: 欢迎来到城市 (主线)
    {
        FQuestData Quest;
        Quest.QuestID = FName("Q_Welcome");
        Quest.QuestName = FText::FromString(TEXT("欢迎来到现代都市"));
        Quest.Description = FText::FromString(TEXT("探索这座充满活力的城市，了解它的运作方式。"));
        Quest.bIsMainQuest = true;
        Quest.Status = EQuestStatus::Available;

        FQuestObjective Obj1;
        Obj1.Description = FText::FromString(TEXT("到达市中心商业区"));
        Obj1.Type = EQuestObjectiveType::ReachLocation;
        Obj1.TargetCount = 1;
        Obj1.TargetID = FName("Downtown");
        Quest.Objectives.Add(Obj1);

        FQuestObjective Obj2;
        Obj2.Description = FText::FromString(TEXT("与3位市民对话"));
        Obj2.Type = EQuestObjectiveType::TalkToNPC;
        Obj2.TargetCount = 3;
        Quest.Objectives.Add(Obj2);

        Quest.Reward.Money = 100;
        Quest.Reward.Experience = 50;
        Quests.Add(Quest);
    }

    // 任务2: 城市观察者 (支线)
    {
        FQuestData Quest;
        Quest.QuestID = FName("Q_Observer");
        Quest.QuestName = FText::FromString(TEXT("城市观察者"));
        Quest.Description = FText::FromString(TEXT("访问城市的不同区域，观察市民的日常生活。"));
        Quest.Status = EQuestStatus::Available;
        Quest.PrerequisiteQuestIDs.Add(FName("Q_Welcome"));

        FQuestObjective Obj1;
        Obj1.Description = FText::FromString(TEXT("访问住宅区"));
        Obj1.Type = EQuestObjectiveType::ReachLocation;
        Obj1.TargetCount = 1;
        Obj1.TargetID = FName("Residential");
        Quest.Objectives.Add(Obj1);

        FQuestObjective Obj2;
        Obj2.Description = FText::FromString(TEXT("访问工业区"));
        Obj2.Type = EQuestObjectiveType::ReachLocation;
        Obj2.TargetCount = 1;
        Obj2.TargetID = FName("Industrial");
        Quest.Objectives.Add(Obj2);

        FQuestObjective Obj3;
        Obj3.Description = FText::FromString(TEXT("访问公园"));
        Obj3.Type = EQuestObjectiveType::ReachLocation;
        Obj3.TargetCount = 1;
        Obj3.TargetID = FName("Park");
        Quest.Objectives.Add(Obj3);

        Quest.Reward.Money = 200;
        Quest.Reward.Experience = 100;
        Quests.Add(Quest);
    }

    // 任务3: 购物达人 (支线)
    {
        FQuestData Quest;
        Quest.QuestID = FName("Q_Shopper");
        Quest.QuestName = FText::FromString(TEXT("购物达人"));
        Quest.Description = FText::FromString(TEXT("在商业区收集各种物品，体验城市购物文化。"));
        Quest.Status = EQuestStatus::Available;

        FQuestObjective Obj1;
        Obj1.Description = FText::FromString(TEXT("收集3个纪念品"));
        Obj1.Type = EQuestObjectiveType::CollectItem;
        Obj1.TargetCount = 3;
        Obj1.TargetID = FName("Souvenir");
        Quest.Objectives.Add(Obj1);

        Quest.Reward.Money = 150;
        Quest.Reward.Experience = 75;
        Quest.Reward.ItemIDs.Add(FName("Item_VIPCard"));
        Quests.Add(Quest);
    }

    // 任务4: 城市交通大师 (支线)
    {
        FQuestData Quest;
        Quest.QuestID = FName("Q_Transit");
        Quest.QuestName = FText::FromString(TEXT("城市交通大师"));
        Quest.Description = FText::FromString(TEXT("观察城市交通系统的运作，了解不同道路类型。"));
        Quest.Status = EQuestStatus::Available;
        Quest.PrerequisiteQuestIDs.Add(FName("Q_Welcome"));

        FQuestObjective Obj1;
        Obj1.Description = FText::FromString(TEXT("在早高峰时段观察主干道交通"));
        Obj1.Type = EQuestObjectiveType::ReachLocation;
        Obj1.TargetCount = 1;
        Obj1.TargetID = FName("Highway");
        Quest.Objectives.Add(Obj1);

        FQuestObjective Obj2;
        Obj2.Description = FText::FromString(TEXT("观察20辆车辆通过"));
        Obj2.Type = EQuestObjectiveType::ReachLocation;
        Obj2.TargetCount = 1;
        Quest.Objectives.Add(Obj2);

        Quest.Reward.Money = 300;
        Quest.Reward.Experience = 150;
        Quests.Add(Quest);
    }

    // 任务5: 夜生活探索 (支线)
    {
        FQuestData Quest;
        Quest.QuestID = FName("Q_Nightlife");
        Quest.QuestName = FText::FromString(TEXT("夜生活探索"));
        Quest.Description = FText::FromString(TEXT("等到夜晚，探索城市不为人知的一面。"));
        Quest.Status = EQuestStatus::Available;

        FQuestObjective Obj1;
        Obj1.Description = FText::FromString(TEXT("等到夜晚(22:00后)"));
        Obj1.Type = EQuestObjectiveType::ReachLocation;
        Obj1.TargetCount = 1;
        Obj1.TargetID = FName("NightCity");
        Quest.Objectives.Add(Obj1);

        Quest.Reward.Money = 250;
        Quest.Reward.Experience = 200;
        Quests.Add(Quest);
    }

    CheckPrerequisites();
}

TArray<FQuestData> UQuestSystem::GetActiveQuests() const
{
    TArray<FQuestData> ActiveQuests;
    for (const FQuestData& Quest : Quests)
    {
        if (Quest.Status == EQuestStatus::Active)
        {
            ActiveQuests.Add(Quest);
        }
    }
    return ActiveQuests;
}

TArray<FQuestData> UQuestSystem::GetAvailableQuests() const
{
    TArray<FQuestData> AvailableQuests;
    for (const FQuestData& Quest : Quests)
    {
        if (Quest.Status == EQuestStatus::Available)
        {
            AvailableQuests.Add(Quest);
        }
    }
    return AvailableQuests;
}

bool UQuestSystem::AcceptQuest(FName QuestID)
{
    for (FQuestData& Quest : Quests)
    {
        if (Quest.QuestID == QuestID && Quest.Status == EQuestStatus::Available)
        {
            Quest.Status = EQuestStatus::Active;
            OnQuestAccepted.Broadcast(QuestID);
            UE_LOG(LogTemp, Log, TEXT("Quest accepted: %s"), *QuestID.ToString());
            return true;
        }
    }
    return false;
}

bool UQuestSystem::CompleteQuest(FName QuestID)
{
    for (FQuestData& Quest : Quests)
    {
        if (Quest.QuestID == QuestID && Quest.Status == EQuestStatus::Active)
        {
            if (Quest.IsAllObjectivesComplete())
            {
                Quest.Status = EQuestStatus::Completed;
                PlayerMoney += Quest.Reward.Money;
                OnQuestCompleted.Broadcast(QuestID);
                UE_LOG(LogTemp, Log, TEXT("Quest completed: %s (Reward: $%d)"), *QuestID.ToString(), Quest.Reward.Money);
                CheckPrerequisites();
                return true;
            }
        }
    }
    return false;
}

bool UQuestSystem::UpdateObjective(FName QuestID, int32 ObjectiveIndex, int32 Progress)
{
    for (FQuestData& Quest : Quests)
    {
        if (Quest.QuestID == QuestID && Quest.Status == EQuestStatus::Active)
        {
            if (ObjectiveIndex >= 0 && ObjectiveIndex < Quest.Objectives.Num())
            {
                Quest.Objectives[ObjectiveIndex].CurrentCount += Progress;
                OnObjectiveUpdated.Broadcast(QuestID, ObjectiveIndex);
                return true;
            }
        }
    }
    return false;
}

FQuestData UQuestSystem::GetQuest(FName QuestID) const
{
    for (const FQuestData& Quest : Quests)
    {
        if (Quest.QuestID == QuestID)
        {
            return Quest;
        }
    }
    return FQuestData();
}

void UQuestSystem::CheckPrerequisites()
{
    for (FQuestData& Quest : Quests)
    {
        if (Quest.Status == EQuestStatus::Locked && Quest.PrerequisiteQuestIDs.Num() > 0)
        {
            bool bAllPrereqComplete = true;
            for (const FName& PrereqID : Quest.PrerequisiteQuestIDs)
            {
                FQuestData Prereq = GetQuest(PrereqID);
                if (Prereq.Status != EQuestStatus::Completed)
                {
                    bAllPrereqComplete = false;
                    break;
                }
            }
            if (bAllPrereqComplete)
            {
                Quest.Status = EQuestStatus::Available;
                UE_LOG(LogTemp, Log, TEXT("Quest unlocked: %s"), *Quest.QuestID.ToString());
            }
        }
    }
}
