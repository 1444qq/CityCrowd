#include "CityCrowdGameMode.h"
#include "CityCrowdPlayerController.h"
#include "CityCrowdCharacter.h"
#include "CityCrowdHUD.h"
#include "CityGeneratorManager.h"
#include "CrowdManager.h"
#include "DailyCycleSystem.h"
#include "NavMeshGenerator.h"
#include "QuestSystem.h"
#include "EconomySystem.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"

ACityCrowdGameMode::ACityCrowdGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = 1.0f;

    // 设置默认类
    PlayerControllerClass = ACityCrowdPlayerController::StaticClass();
    DefaultPawnClass = ACityCrowdCharacter::StaticClass();
    HUDClass = ACityCrowdHUD::StaticClass();
}

void ACityCrowdGameMode::BeginPlay()
{
    Super::BeginPlay();

    if (bAutoStartGeneration)
    {
        GetWorld()->GetTimerManager().SetTimerForNextTick([this]()
        {
            InitializeCity();
        });
    }
}

void ACityCrowdGameMode::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (bGameInitialized)
    {
        UpdateHUD();
    }
}

void ACityCrowdGameMode::InitializeCity()
{
    UWorld* World = GetWorld();
    if (!World) return;

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    // 1. 生成城市生成管理器
    CityGenerator = World->SpawnActor<ACityGeneratorManager>(ACityGeneratorManager::StaticClass(), SpawnParams);
    if (CityGenerator)
    {
        CityGenerator->OnGenerationComplete.AddDynamic(this, &ACityCrowdGameMode::OnCityGenerationComplete);
        CityGenerator->GenerateCity();
        UE_LOG(LogTemp, Log, TEXT("City generation started..."));
    }
}

void ACityCrowdGameMode::OnCityGenerationComplete(bool bSuccess)
{
    if (!bSuccess) return;

    UWorld* World = GetWorld();
    if (!World) return;

    UE_LOG(LogTemp, Log, TEXT("City generation complete! Initializing gameplay systems..."));

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    // 2. 生成导航网格
    NavMeshGen = World->SpawnActor<ANavMeshGenerator>(ANavMeshGenerator::StaticClass(), SpawnParams);
    if (NavMeshGen)
    {
        NavMeshGen->GenerateNavMesh();
    }

    // 3. 生成日常循环系统
    DailyCycle = World->SpawnActor<ADailyCycleSystem>(ADailyCycleSystem::StaticClass(), SpawnParams);
    if (DailyCycle)
    {
        DailyCycle->InitializeDefaultSchedules();
    }

    // 4. 生成人群管理器
    CrowdManager = World->SpawnActor<ACrowdManager>(ACrowdManager::StaticClass(), SpawnParams);
    if (CrowdManager && bAutoStartCrowd)
    {
        CrowdManager->InitializeCrowd(CrowdManager->CrowdParams);
        CrowdManager->StartCrowdSimulation();
    }

    // 5. 初始化经济系统
    if (UEconomySystem* Economy = World->GetSubsystem<UEconomySystem>())
    {
        // 经济系统在Initialize时自动初始化
    }

    // 6. 初始化任务系统
    if (UQuestSystem* QuestSys = World->GetSubsystem<UQuestSystem>())
    {
        // 任务系统在Initialize时自动初始化
    }

    // 7. 如果设置了飞行模式
    if (bStartInFlyMode)
    {
        if (ACityCrowdPlayerController* PC = Cast<ACityCrowdPlayerController>(
            UGameplayStatics::GetPlayerController(World, 0)))
        {
            PC->ToggleFlyMode();
        }
    }

    bGameInitialized = true;
    UE_LOG(LogTemp, Log, TEXT("All gameplay systems initialized!"));
}

void ACityCrowdGameMode::UpdateHUD()
{
    ACityCrowdHUD* HUD = Cast<ACityCrowdHUD>(
        UGameplayStatics::GetPlayerController(GetWorld(), 0)->GetHUD());
    
    if (!HUD) return;

    // 收集数据
    int32 NPCs = CrowdManager ? CrowdManager->GetCrowdStats().ActiveNPCs : 0;
    int32 Vehicles = CrowdManager ? CrowdManager->GetCrowdStats().ActiveVehicles : 0;
    float FPS = 1.0f / GetWorld()->GetDeltaSeconds();
    float GameTime = CrowdManager ? CrowdManager->GetCurrentGameTime() : 8.0f;
    FString District = TEXT("市中心");

    int32 Money = 0;
    if (UEconomySystem* Economy = GetWorld()->GetSubsystem<UEconomySystem>())
    {
        Money = Economy->GetMoney();
    }

    TArray<FString> QuestNames;
    if (UQuestSystem* QuestSys = GetWorld()->GetSubsystem<UQuestSystem>())
    {
        TArray<FQuestData> ActiveQuests = QuestSys->GetActiveQuests();
        for (const FQuestData& Quest : ActiveQuests)
        {
            QuestNames.Add(Quest.QuestName.ToString());
        }
    }

    HUD->UpdateHUDData(NPCs, Vehicles, FPS, GameTime, District, Money, QuestNames);
}
