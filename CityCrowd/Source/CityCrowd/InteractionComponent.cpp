#include "InteractionComponent.h"
#include "CrowdNPC.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"

UInteractionComponent::UInteractionComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UInteractionComponent::PerformInteraction()
{
    AActor* Target = FindInteractableActor();
    if (!Target)
    {
        UE_LOG(LogTemp, Warning, TEXT("No interactable target found"));
        return;
    }

    CurrentTarget = Target;
    bIsInteracting = true;

    EInteractionType Type = DetermineInteractionType(Target);

    switch (Type)
    {
    case EInteractionType::Talk:
        PerformDialog(Target);
        break;
    case EInteractionType::Trade:
        PerformTrade(Target);
        break;
    case EInteractionType::Quest:
        PerformQuestInteraction(Target);
        break;
    default:
        UE_LOG(LogTemp, Log, TEXT("Interacting with %s (Inspect)"), *Target->GetName());
        break;
    }

    OnInteractionStarted.Broadcast(Target);

    // 延迟结束交互
    if (UWorld* World = GetWorld())
    {
        FTimerHandle TimerHandle;
        World->GetTimerManager().SetTimer(TimerHandle, this, &UInteractionComponent::EndInteraction, 2.0f, false);
    }
}

AActor* UInteractionComponent::FindInteractableActor() const
{
    AActor* Owner = GetOwner();
    if (!Owner)
    {
        return nullptr;
    }

    UWorld* World = GetWorld();
    if (!World)
    {
        return nullptr;
    }

    FVector Start = Owner->GetActorLocation();
    FVector Forward = Owner->GetActorForwardVector();
    FVector End = Start + Forward * InteractionRange;

    // 球体扫描检测
    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(Owner);
    QueryParams.bTraceComplex = false;

    TArray<FHitResult> Hits;
    FCollisionShape SphereShape = FCollisionShape::MakeSphere(InteractionRadius);

    bool bHit = World->SweepMultiByChannel(
        Hits,
        Start,
        End,
        FQuat::Identity,
        ECC_GameTraceChannel1, // 可交互通道
        SphereShape,
        QueryParams
    );

    if (bHit)
    {
        for (const FHitResult& Hit : Hits)
        {
            // 优先返回CrowdNPC
            if (Cast<ACrowdNPC>(Hit.GetActor()))
            {
                return Hit.GetActor();
            }
        }
        // 返回第一个命中
        return Hits[0].GetActor();
    }

    // 备选：简单射线检测
    FHitResult LineHit;
    bool bLineHit = World->LineTraceSingleByChannel(
        LineHit,
        Start,
        End,
        ECC_Visibility,
        QueryParams
    );

    if (bLineHit && LineHit.GetActor())
    {
        return LineHit.GetActor();
    }

    return nullptr;
}

EInteractionType UInteractionComponent::DetermineInteractionType(AActor* Target) const
{
    if (Cast<ACrowdNPC>(Target))
    {
        // NPC默认为对话，可以根据NPC职业/状态改变
        return EInteractionType::Talk;
    }
    return EInteractionType::Inspect;
}

void UInteractionComponent::PerformDialog(AActor* Target)
{
    ACrowdNPC* NPC = Cast<ACrowdNPC>(Target);
    if (!NPC) return;

    UE_LOG(LogTemp, Log, TEXT("Starting dialog with NPC: %s"), *NPC->GetName());

    // 简单对话系统 - 在实际使用中通过蓝图事件触发UI
    FString DialogMessage = FString::Printf(TEXT("你好！我是%s，有什么可以帮助你的吗？"), *NPC->GetName());
    UE_LOG(LogTemp, Log, TEXT("NPC says: %s"), *DialogMessage);
}

void UInteractionComponent::PerformTrade(AActor* Target)
{
    UE_LOG(LogTemp, Log, TEXT("Opening trade with: %s"), *Target->GetName());
    // 交易系统通过EconomySubsystem处理
}

void UInteractionComponent::PerformQuestInteraction(AActor* Target)
{
    UE_LOG(LogTemp, Log, TEXT("Quest interaction with: %s"), *Target->GetName());
}

void UInteractionComponent::EndInteraction()
{
    bIsInteracting = false;
    OnInteractionEnded.Broadcast(CurrentTarget);
    CurrentTarget = nullptr;
}

FText UInteractionComponent::GetInteractionPrompt() const
{
    AActor* Target = const_cast<UInteractionComponent*>(this)->FindInteractableActor();
    if (!Target)
    {
        return FText::GetEmpty();
    }

    if (Cast<ACrowdNPC>(Target))
    {
        return FText::FromString(TEXT("按 E 与 NPC 对话"));
    }

    return FText::FromString(TEXT("按 E 交互"));
}
