#include "InteractionSystem.h"
#include "CrowdNPC.h"
#include "CrowdSystemParameters.h"
#include "GameFramework/Character.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

UInteractionSystem::UInteractionSystem()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.1f;

	// 创建默认对话
	DefaultDialogue.DialogueID = FName("Default");
	DefaultDialogue.DialogueTitle = FText::FromString(TEXT("闲聊"));
	DefaultDialogue.bRepeatable = true;
	DefaultDialogue.Lines.Add({ TEXT("路人"), FText::FromString(TEXT("你好啊！今天天气不错。")) });
	DefaultDialogue.Lines.Add({ TEXT("路人"), FText::FromString(TEXT("这座城市真热闹。")) });
}

void UInteractionSystem::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bInDialogue)
	{
		DetectClosestNPC();
	}
}

void UInteractionSystem::TryInteract()
{
	if (!CurrentClosestNPC.bInRange || !CurrentClosestNPC.NPC) return;

	switch (CurrentClosestNPC.InteractionType)
	{
	case EInteractionType::Dialogue:
	{
		// 查找NPC的对话数据
		FDialogueData* FoundDialogue = NPCDialogueMap.Find(CurrentClosestNPC.NPC);
		if (FoundDialogue)
		{
			CurrentDialogue = *FoundDialogue;
		}
		else
		{
			CurrentDialogue = DefaultDialogue;
		}
		CurrentDialogueLineIndex = 0;
		bInDialogue = true;
		OnDialogueStarted.Broadcast(CurrentDialogue);
		OnDialogueLineChanged.Broadcast(CurrentDialogueLineIndex);
		break;
	}
	case EInteractionType::Trade:
		OnTradeRequested.Broadcast(CurrentClosestNPC.NPC);
		break;

	case EInteractionType::Quest:
		OnQuestRequested.Broadcast(CurrentClosestNPC.NPC);
		break;

	default:
		break;
	}
}

bool UInteractionSystem::AdvanceDialogue()
{
	if (!bInDialogue) return false;

	CurrentDialogueLineIndex++;

	if (CurrentDialogueLineIndex >= CurrentDialogue.Lines.Num())
	{
		EndDialogue();
		return false;
	}

	OnDialogueLineChanged.Broadcast(CurrentDialogueLineIndex);
	return true;
}

void UInteractionSystem::EndDialogue()
{
	bInDialogue = false;
	CurrentDialogueLineIndex = 0;
	OnDialogueEnded.Broadcast();
}

void UInteractionSystem::RegisterNPCDialogue(ACrowdNPC* NPC, const FDialogueData& Dialogue)
{
	if (NPC)
	{
		NPCDialogueMap.Add(NPC, Dialogue);
	}
}

void UInteractionSystem::DetectClosestNPC()
{
	AActor* Owner = GetOwner();
	if (!Owner) return;

	UWorld* World = GetWorld();
	if (!World) return;

	FVector OwnerLocation = Owner->GetActorLocation();

	// 查找范围内的所有CrowdNPC
	TArray<AActor*> FoundNPCs;
	UGameplayStatics::GetAllActorsOfClass(World, ACrowdNPC::StaticClass(), FoundNPCs);

	ACrowdNPC* ClosestNPC = nullptr;
	float ClosestDistance = InteractionDistance;

	for (AActor* Actor : FoundNPCs)
	{
		ACrowdNPC* NPC = Cast<ACrowdNPC>(Actor);
		if (!NPC) continue;

		float Distance = FVector::Dist(OwnerLocation, NPC->GetActorLocation());
		if (Distance < ClosestDistance)
		{
			ClosestDistance = Distance;
			ClosestNPC = NPC;
		}
	}

	// 更新最近NPC信息
	FInteractableNPC PreviousNPC = CurrentClosestNPC;

	if (ClosestNPC)
	{
		CurrentClosestNPC.NPC = ClosestNPC;
		CurrentClosestNPC.Distance = ClosestDistance;
		CurrentClosestNPC.bInRange = true;
		CurrentClosestNPC.InteractionType = DetermineInteractionType(ClosestNPC);

		// 设置交互提示
		switch (CurrentClosestNPC.InteractionType)
		{
		case EInteractionType::Dialogue:
			CurrentClosestNPC.InteractionPrompt = FText::FromString(TEXT("按 E 对话"));
			break;
		case EInteractionType::Trade:
			CurrentClosestNPC.InteractionPrompt = FText::FromString(TEXT("按 E 交易"));
			break;
		case EInteractionType::Quest:
			CurrentClosestNPC.InteractionPrompt = FText::FromString(TEXT("按 E 接受任务"));
			break;
		default:
			CurrentClosestNPC.InteractionPrompt = FText::GetEmpty();
			break;
		}
	}
	else
	{
		CurrentClosestNPC = FInteractableNPC();
	}

	// 如果有变化则广播
	if (CurrentClosestNPC.NPC != PreviousNPC.NPC)
	{
		OnInteractableNPCChanged.Broadcast(CurrentClosestNPC);
	}
}

EInteractionType UInteractionSystem::DetermineInteractionType(ACrowdNPC* NPC) const
{
	if (!NPC) return EInteractionType::None;

	ENPCProfession Profession = NPC->GetProfession();

	switch (Profession)
	{
	case ENPCProfession::ShopWorker:
		return EInteractionType::Trade;

	case ENPCProfession::OfficeWorker:
	case ENPCProfession::Resident:
	case ENPCProfession::Tourist:
	case ENPCProfession::Student:
		return EInteractionType::Dialogue;

	case ENPCProfession::Police:
	case ENPCProfession::Construction:
		return EInteractionType::Quest;

	default:
		return EInteractionType::Dialogue;
	}
}
