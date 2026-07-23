#include "MassCrowdSubsystem.h"

#include "CrowdNPC.h"
#include "CrowdSystemParameters.h"
#include "CrowdVehicle.h"
#include "Engine/World.h"

void UMassCrowdSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
}

void UMassCrowdSubsystem::Deinitialize()
{
    DespawnAllEntities();
    Super::Deinitialize();
}

void UMassCrowdSubsystem::Tick(float DeltaTime)
{
    PruneInvalidActors();
    UpdatePerformanceStats(DeltaTime);
}

TStatId UMassCrowdSubsystem::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UMassCrowdSubsystem, STATGROUP_Tickables);
}

bool UMassCrowdSubsystem::SpawnNPC(const FVector& Location, uint8 Profession)
{
    UWorld* World = GetWorld();
    if (!World || GetTotalActiveEntityCount() >= MaxPoolSize)
    {
        return false;
    }

    FActorSpawnParameters SpawnParameters;
    SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

    ACrowdNPC* NPC = World->SpawnActor<ACrowdNPC>(ACrowdNPC::StaticClass(), Location, FRotator::ZeroRotator, SpawnParameters);
    if (!NPC)
    {
        return false;
    }

    NPC->InitializeNPC(static_cast<ENPCProfession>(Profession), ENPCActivityState::Walking);
    NPC->SetMassEntityManaged(true);
    ActiveNPCs.Add(NPC);
    return true;
}

int32 UMassCrowdSubsystem::SpawnNPCBatch(const TArray<FVector>& Locations, uint8 Profession)
{
    int32 SpawnedCount = 0;
    for (const FVector& Location : Locations)
    {
        if (SpawnNPC(Location, Profession))
        {
            ++SpawnedCount;
        }
    }
    return SpawnedCount;
}

bool UMassCrowdSubsystem::SpawnVehicle(const FVector& Location, const FVector& ForwardDirection)
{
    UWorld* World = GetWorld();
    if (!World || GetTotalActiveEntityCount() >= MaxPoolSize)
    {
        return false;
    }

    FActorSpawnParameters SpawnParameters;
    SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

    const FRotator Rotation = ForwardDirection.IsNearlyZero() ? FRotator::ZeroRotator : ForwardDirection.Rotation();
    ACrowdVehicle* Vehicle = World->SpawnActor<ACrowdVehicle>(ACrowdVehicle::StaticClass(), Location, Rotation, SpawnParameters);
    if (!Vehicle)
    {
        return false;
    }

    Vehicle->SetMassEntityManaged(true);
    ActiveVehicles.Add(Vehicle);
    return true;
}

int32 UMassCrowdSubsystem::SpawnVehicleBatch(const TArray<FVector>& Locations)
{
    int32 SpawnedCount = 0;
    for (const FVector& Location : Locations)
    {
        if (SpawnVehicle(Location, FVector::ForwardVector))
        {
            ++SpawnedCount;
        }
    }
    return SpawnedCount;
}

int32 UMassCrowdSubsystem::DespawnEntitiesInRadius(const FVector& Center, float Radius)
{
    const float RadiusSquared = FMath::Square(Radius);
    int32 DespawnedCount = 0;

    for (int32 Index = ActiveNPCs.Num() - 1; Index >= 0; --Index)
    {
        if (ACrowdNPC* NPC = ActiveNPCs[Index].Get())
        {
            if (FVector::DistSquared(NPC->GetActorLocation(), Center) <= RadiusSquared)
            {
                NPC->Destroy();
                ActiveNPCs.RemoveAtSwap(Index);
                ++DespawnedCount;
            }
        }
        else
        {
            ActiveNPCs.RemoveAtSwap(Index);
        }
    }

    for (int32 Index = ActiveVehicles.Num() - 1; Index >= 0; --Index)
    {
        if (ACrowdVehicle* Vehicle = ActiveVehicles[Index].Get())
        {
            if (FVector::DistSquared(Vehicle->GetActorLocation(), Center) <= RadiusSquared)
            {
                Vehicle->Destroy();
                ActiveVehicles.RemoveAtSwap(Index);
                ++DespawnedCount;
            }
        }
        else
        {
            ActiveVehicles.RemoveAtSwap(Index);
        }
    }

    return DespawnedCount;
}

void UMassCrowdSubsystem::DespawnAllEntities()
{
    for (const TWeakObjectPtr<ACrowdNPC>& NPC : ActiveNPCs)
    {
        if (NPC.IsValid())
        {
            NPC->Destroy();
        }
    }
    ActiveNPCs.Reset();

    for (const TWeakObjectPtr<ACrowdVehicle>& Vehicle : ActiveVehicles)
    {
        if (Vehicle.IsValid())
        {
            Vehicle->Destroy();
        }
    }
    ActiveVehicles.Reset();
}

int32 UMassCrowdSubsystem::GetEntityCountInRadius(const FVector& Center, float Radius) const
{
    const float RadiusSquared = FMath::Square(Radius);
    int32 Count = 0;

    for (const TWeakObjectPtr<ACrowdNPC>& NPC : ActiveNPCs)
    {
        if (NPC.IsValid() && FVector::DistSquared(NPC->GetActorLocation(), Center) <= RadiusSquared)
        {
            ++Count;
        }
    }
    for (const TWeakObjectPtr<ACrowdVehicle>& Vehicle : ActiveVehicles)
    {
        if (Vehicle.IsValid() && FVector::DistSquared(Vehicle->GetActorLocation(), Center) <= RadiusSquared)
        {
            ++Count;
        }
    }
    return Count;
}

int32 UMassCrowdSubsystem::GetTotalActiveEntityCount() const
{
    int32 Count = 0;
    for (const TWeakObjectPtr<ACrowdNPC>& NPC : ActiveNPCs)
    {
        Count += NPC.IsValid() ? 1 : 0;
    }
    for (const TWeakObjectPtr<ACrowdVehicle>& Vehicle : ActiveVehicles)
    {
        Count += Vehicle.IsValid() ? 1 : 0;
    }
    return Count;
}

void UMassCrowdSubsystem::SetCrowdManager(ACrowdManager* InManager)
{
    CrowdManager = InManager;
}

void UMassCrowdSubsystem::SetMaxPoolCapacity(int32 InMaxPoolSize)
{
    MaxPoolSize = FMath::Max(1, InMaxPoolSize);
}

void UMassCrowdSubsystem::PruneInvalidActors()
{
    ActiveNPCs.RemoveAll([](const TWeakObjectPtr<ACrowdNPC>& NPC) { return !NPC.IsValid(); });
    ActiveVehicles.RemoveAll([](const TWeakObjectPtr<ACrowdVehicle>& Vehicle) { return !Vehicle.IsValid(); });
}

void UMassCrowdSubsystem::UpdatePerformanceStats(float DeltaTime)
{
    FPSAccumulatedTime += DeltaTime;
    ++FPSFrameCount;

    if (FPSAccumulatedTime >= 1.0f)
    {
        PerformanceStats.CurrentFPS = static_cast<float>(FPSFrameCount) / FPSAccumulatedTime;
        PerformanceStats.AverageFPS = PerformanceStats.CurrentFPS;
        FPSAccumulatedTime = 0.0f;
        FPSFrameCount = 0;
    }

    PerformanceStats.ActiveNPCs = ActiveNPCs.Num();
    PerformanceStats.ActiveVehicles = ActiveVehicles.Num();
    PerformanceStats.TotalActiveEntities = PerformanceStats.ActiveNPCs + PerformanceStats.ActiveVehicles;
}
