#include "CityCrowdGameMode.h"
#include "CityGeneratorManager.h"
#include "CrowdManager.h"
#include "DailyCycleSystem.h"
#include "NavMeshGenerator.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

ACityCrowdGameMode::ACityCrowdGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = 1.0f;
}

void ACityCrowdGameMode::BeginPlay()
{
    Super::BeginPlay();

    if (bAutoStartGeneration)
    {
        // 延迟一帧确保世界初始化完成
        GetWorld()->GetTimerManager().SetTimerForNextTick([this]()
        {
            InitializeCity();
        });
    }
}

void ACityCrowdGameMode::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

void ACityCrowdGameMode::InitializeCity()
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    // 生成城市生成管理器
    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    CityGenerator = World->SpawnActor<ACityGeneratorManager>(ACityGeneratorManager::StaticClass(), SpawnParams);
    if (CityGenerator)
    {
        CityGenerator->OnGenerationComplete.AddDynamic(this, &ACityCrowdGameMode::InitializeCrowd);
        CityGenerator->GenerateCity();
        UE_LOG(LogTemp, Log, TEXT("City generation started..."));
    }
}

void ACityCrowdGameMode::InitializeCrowd()
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("City generation complete! Initializing crowd system..."));

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    // 生成导航网格生成器
    NavMeshGen = World->SpawnActor<ANavMeshGenerator>(ANavMeshGenerator::StaticClass(), SpawnParams);
    if (NavMeshGen)
    {
        NavMeshGen->GenerateNavMesh();
    }

    // 生成日常循环系统
    DailyCycle = World->SpawnActor<ADailyCycleSystem>(ADailyCycleSystem::StaticClass(), SpawnParams);
    if (DailyCycle)
    {
        DailyCycle->InitializeDefaultSchedules();
    }

    // 生成人群管理器
    CrowdManager = World->SpawnActor<ACrowdManager>(ACrowdManager::StaticClass(), SpawnParams);
    if (CrowdManager && bAutoStartCrowd)
    {
        CrowdManager->InitializeCrowd(CrowdManager->CrowdParams);
        CrowdManager->StartCrowdSimulation();
    }

    UE_LOG(LogTemp, Log, TEXT("Crowd system initialized!"));
}
