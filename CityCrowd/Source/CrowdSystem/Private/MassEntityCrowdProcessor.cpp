#include "MassEntityCrowdProcessor.h"

#include "MassEntityManager.h"

UMassEntityCrowdProcessor::UMassEntityCrowdProcessor()
    : EntityQuery(*this)
{
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
}

void UMassEntityCrowdProcessor::ConfigureQueries()
{
    EntityQuery.AddRequirement<FMassCityCrowdFragment>(EMassFragmentAccess::ReadWrite);
}

void UMassEntityCrowdProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    EntityQuery.ForEachEntityChunk(EntityManager, Context, [](FMassExecutionContext& ChunkContext)
    {
        const float DeltaTime = ChunkContext.GetDeltaTimeSeconds();
        TArrayView<FMassCityCrowdFragment> CrowdFragments =
            ChunkContext.GetMutableFragmentView<FMassCityCrowdFragment>();

        for (FMassCityCrowdFragment& CrowdFragment : CrowdFragments)
        {
            if (CrowdFragment.bIsActive)
            {
                CrowdFragment.SimulationTime += DeltaTime;
            }
        }
    });
}
