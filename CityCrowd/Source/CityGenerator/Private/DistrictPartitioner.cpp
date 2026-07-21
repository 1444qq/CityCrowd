#include "DistrictPartitioner.h"
#include "RoadNetworkGenerator.h"

void UDistrictPartitioner::PartitionDistricts(const FCityGenerationParameters& Params,
                                              const TArray<FRoadSegment>& RoadSegments,
                                              const TArray<FRoadIntersection>& Intersections)
{
    Reset();
    RandomStream.Initialize(Params.RandomSeed + 100);

    // 从道路网络提取区块
    ExtractBlocksFromRoads(Params, RoadSegments, Intersections);

    // 分配区域类型
    AssignDistrictTypes(Params);

    // 计算属性
    CalculateBlockProperties();

    int32 Commercial, Residential, Industrial, Park, Mixed;
    GetBlockStats(Commercial, Residential, Industrial, Park, Mixed);
    UE_LOG(LogTemp, Log, TEXT("District partition complete: %d blocks total"), CityBlocks.Num());
    UE_LOG(LogTemp, Log, TEXT("  Commercial: %d, Residential: %d, Industrial: %d, Park: %d, Mixed: %d"),
           Commercial, Residential, Industrial, Park, Mixed);
}

void UDistrictPartitioner::ExtractBlocksFromRoads(const FCityGenerationParameters& Params,
                                                   const TArray<FRoadSegment>& RoadSegments,
                                                   const TArray<FRoadIntersection>& Intersections)
{
    // 使用简单网格方法：将城市划分为规则网格，每个网格是一个区块
    const float HalfW = Params.CityWidth * 0.5f;
    const float HalfL = Params.CityLength * 0.5f;
    const float BlockSize = 200.0f; // 每个区块200米

    int32 BlockID = 0;
    for (float Y = -HalfL; Y < HalfL; Y += BlockSize)
    {
        for (float X = -HalfW; X < HalfW; X += BlockSize)
        {
            FCityBlock Block;
            Block.BlockID = BlockID++;
            Block.MinBounds = FVector2D(X, Y);
            Block.MaxBounds = FVector2D(
                FMath::Min(X + BlockSize, HalfW),
                FMath::Min(Y + BlockSize, HalfL)
            );

            // 检查是否有道路穿过（简单检测：检查区块中心是否太靠近主干道）
            FVector2D BlockCenter = (Block.MinBounds + Block.MaxBounds) * 0.5f;
            bool bNearHighway = false;

            for (const FRoadSegment& Road : RoadSegments)
            {
                if (Road.RoadType == ERoadType::Highway)
                {
                    // 简单AABB检测
                    float RoadMinX = FMath::Min(Road.StartPoint.X, Road.EndPoint.X) - Road.Width;
                    float RoadMaxX = FMath::Max(Road.StartPoint.X, Road.EndPoint.X) + Road.Width;
                    float RoadMinY = FMath::Min(Road.StartPoint.Y, Road.EndPoint.Y) - Road.Width;
                    float RoadMaxY = FMath::Max(Road.StartPoint.Y, Road.EndPoint.Y) + Road.Width;

                    if (BlockCenter.X >= RoadMinX && BlockCenter.X <= RoadMaxX &&
                        BlockCenter.Y >= RoadMinY && BlockCenter.Y <= RoadMaxY)
                    {
                        bNearHighway = true;
                        break;
                    }
                }
            }

            // 主干道上的区块跳过（作为道路用地）
            if (!bNearHighway)
            {
                CityBlocks.Add(Block);
            }
        }
    }
}

void UDistrictPartitioner::AssignDistrictTypes(const FCityGenerationParameters& Params)
{
    const float HalfW = Params.CityWidth * 0.5f;

    for (FCityBlock& Block : CityBlocks)
    {
        FVector2D BlockCenter = (Block.MinBounds + Block.MaxBounds) * 0.5f;

        // 策略：中心区域为商业区，向外依次为混合区、住宅区、边缘为工业区
        float DistFromCenter = FMath::Abs(BlockCenter.X) / (HalfW * 0.5f);

        // 20% 概率随机变异
        float RandomVariation = RandomStream.FRand();

        if (DistFromCenter < 0.15f && RandomVariation < 0.85f)
        {
            Block.DistrictType = ECityDistrictType::Commercial;
            Block.BuildingDensity = Params.CommercialDensity;
        }
        else if (DistFromCenter < 0.3f)
        {
            if (RandomVariation < 0.4f)
            {
                Block.DistrictType = ECityDistrictType::Mixed;
                Block.BuildingDensity = (Params.CommercialDensity + Params.ResidentialDensity) * 0.5f;
            }
            else
            {
                Block.DistrictType = ECityDistrictType::Commercial;
                Block.BuildingDensity = Params.CommercialDensity;
            }
        }
        else if (DistFromCenter < 0.6f)
        {
            if (RandomVariation < 0.1f)
            {
                Block.DistrictType = ECityDistrictType::Park;
                Block.BuildingDensity = 0.05f;
            }
            else if (RandomVariation < 0.3f)
            {
                Block.DistrictType = ECityDistrictType::Mixed;
                Block.BuildingDensity = (Params.CommercialDensity + Params.ResidentialDensity) * 0.5f;
            }
            else
            {
                Block.DistrictType = ECityDistrictType::Residential;
                Block.BuildingDensity = Params.ResidentialDensity;
            }
        }
        else
        {
            if (RandomVariation < 0.15f)
            {
                Block.DistrictType = ECityDistrictType::Park;
                Block.BuildingDensity = 0.02f;
            }
            else if (RandomVariation < 0.5f)
            {
                Block.DistrictType = ECityDistrictType::Residential;
                Block.BuildingDensity = Params.ResidentialDensity * 0.7f;
            }
            else
            {
                Block.DistrictType = ECityDistrictType::Industrial;
                Block.BuildingDensity = Params.IndustrialDensity;
            }
        }
    }
}

void UDistrictPartitioner::CalculateBlockProperties()
{
    for (FCityBlock& Block : CityBlocks)
    {
        Block.Center = (Block.MinBounds + Block.MaxBounds) * 0.5f;
        Block.Area = (Block.MaxBounds.X - Block.MinBounds.X) * (Block.MaxBounds.Y - Block.MinBounds.Y);
    }
}

TArray<FCityBlock> UDistrictPartitioner::GetBlocksByType(ECityDistrictType Type) const
{
    TArray<FCityBlock> Result;
    for (const FCityBlock& Block : CityBlocks)
    {
        if (Block.DistrictType == Type)
        {
            Result.Add(Block);
        }
    }
    return Result;
}

void UDistrictPartitioner::GetBlockStats(int32& OutCommercial, int32& OutResidential,
                                          int32& OutIndustrial, int32& OutPark, int32& OutMixed) const
{
    OutCommercial = 0;
    OutResidential = 0;
    OutIndustrial = 0;
    OutPark = 0;
    OutMixed = 0;

    for (const FCityBlock& Block : CityBlocks)
    {
        switch (Block.DistrictType)
        {
        case ECityDistrictType::Commercial: OutCommercial++; break;
        case ECityDistrictType::Residential: OutResidential++; break;
        case ECityDistrictType::Industrial: OutIndustrial++; break;
        case ECityDistrictType::Park: OutPark++; break;
        case ECityDistrictType::Mixed: OutMixed++; break;
        }
    }
}

void UDistrictPartitioner::Reset()
{
    CityBlocks.Empty();
}
