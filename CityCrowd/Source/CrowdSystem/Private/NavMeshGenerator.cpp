#include "NavMeshGenerator.h"
#include "NavigationSystem.h"
#include "NavMesh/RecastNavMesh.h"
#include "Engine/World.h"

ANavMeshGenerator::ANavMeshGenerator()
{
    PrimaryActorTick.bCanEverTick = false;
}

void ANavMeshGenerator::BeginPlay()
{
    Super::BeginPlay();
}

void ANavMeshGenerator::GenerateNavMesh()
{
    UNavigationSystemV1* NavSys = GetNavigationSystem();
    if (!NavSys)
    {
        UE_LOG(LogTemp, Warning, TEXT("NavMeshGenerator: No navigation system found!"));
        return;
    }

    // 获取主NavMesh
    ARecastNavMesh* NavMesh = Cast<ARecastNavMesh>(NavSys->GetDefaultNavDataInstance());
    if (!NavMesh)
    {
        UE_LOG(LogTemp, Warning, TEXT("NavMeshGenerator: No RecastNavMesh found!"));
        return;
    }

    // 配置NavMesh参数
    NavMesh->AgentRadius = AgentRadius;
    NavMesh->AgentHeight = AgentHeight;
    NavMesh->CellSize = CellSize;
    NavMesh->CellHeight = CellHeight;

    // 触发导航网格重建
    NavSys->Build();

    bNavMeshGenerated = true;

    UE_LOG(LogTemp, Log, TEXT("NavMesh generation triggered for the city"));
}

void ANavMeshGenerator::RebuildNavMesh()
{
    UNavigationSystemV1* NavSys = GetNavigationSystem();
    if (!NavSys)
    {
        return;
    }

    NavSys->Build();

    UE_LOG(LogTemp, Log, TEXT("NavMesh rebuilt"));
}

bool ANavMeshGenerator::IsNavMeshReady() const
{
    UNavigationSystemV1* NavSys = GetNavigationSystem();
    if (!NavSys)
    {
        return false;
    }

    return !NavSys->IsNavigationBuildInProgress();
}

UNavigationSystemV1* ANavMeshGenerator::GetNavigationSystem() const
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return nullptr;
    }

    return FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
}
