#include "BuildingGenerator.h"

void UBuildingGenerator::InitializeVariants(const FCityGenerationParameters& Params)
{
    Reset();
    RandomStream.Initialize(Params.RandomSeed + 200);

    GenerateCommercialVariants(Params);
    GenerateResidentialVariants(Params);
    GenerateIndustrialVariants(Params);

    UE_LOG(LogTemp, Log, TEXT("Building variants generated: %d total"), Variants.Num());
}

void UBuildingGenerator::PlaceBuildings(const FCityGenerationParameters& Params,
                                        const TArray<FCityBlock>& Blocks)
{
    BuildingInstances.Empty();

    for (const FCityBlock& Block : Blocks)
    {
        PlaceBuildingsInBlock(Block, Params);
    }

    int32 TotalBuildings;
    float AvgFloors, MaxFloors;
    GetBuildingStats(TotalBuildings, AvgFloors, MaxFloors);
    UE_LOG(LogTemp, Log, TEXT("Buildings placed: %d total, avg floors: %.1f, max floors: %.0f"),
           TotalBuildings, AvgFloors, MaxFloors);
}

void UBuildingGenerator::GenerateCommercialVariants(const FCityGenerationParameters& Params)
{
    // 写字楼
    for (int32 i = 0; i < 6; i++)
    {
        FBuildingVariant Variant;
        Variant.Name = FString::Printf(TEXT("Office_%d"), i + 1);
        Variant.BaseWidth = RandomStream.FRandRange(20.0f, 40.0f);
        Variant.BaseDepth = RandomStream.FRandRange(20.0f, 40.0f);
        Variant.FloorCount = FMath::RandRange(Params.CommercialMinFloors, Params.CommercialMaxFloors);
        Variant.BuildingType = ECityDistrictType::Commercial;
        Variant.bHasRoofFeature = (RandomStream.FRand() < 0.6f);
        Variant.bHasPodium = (RandomStream.FRand() < 0.3f);
        Variant.FacadeColorIndex = RandomStream.RandRange(0, 2);
        Variants.Add(Variant);
    }

    // 购物中心
    for (int32 i = 0; i < 3; i++)
    {
        FBuildingVariant Variant;
        Variant.Name = FString::Printf(TEXT("ShoppingMall_%d"), i + 1);
        Variant.BaseWidth = RandomStream.FRandRange(50.0f, 80.0f);
        Variant.BaseDepth = RandomStream.FRandRange(40.0f, 60.0f);
        Variant.FloorCount = FMath::RandRange(3, 8);
        Variant.BuildingType = ECityDistrictType::Commercial;
        Variant.bHasRoofFeature = true;
        Variant.bHasPodium = true;
        Variant.FacadeColorIndex = 0;
        Variants.Add(Variant);
    }
}

void UBuildingGenerator::GenerateResidentialVariants(const FCityGenerationParameters& Params)
{
    // 高层公寓
    for (int32 i = 0; i < 5; i++)
    {
        FBuildingVariant Variant;
        Variant.Name = FString::Printf(TEXT("Apartment_High_%d"), i + 1);
        Variant.BaseWidth = RandomStream.FRandRange(15.0f, 30.0f);
        Variant.BaseDepth = RandomStream.FRandRange(15.0f, 25.0f);
        Variant.FloorCount = FMath::RandRange(15, Params.ResidentialMaxFloors);
        Variant.BuildingType = ECityDistrictType::Residential;
        Variant.bHasRoofFeature = (RandomStream.FRand() < 0.3f);
        Variant.bHasPodium = false;
        Variant.FacadeColorIndex = RandomStream.RandRange(0, 4);
        Variants.Add(Variant);
    }

    // 中层住宅
    for (int32 i = 0; i < 4; i++)
    {
        FBuildingVariant Variant;
        Variant.Name = FString::Printf(TEXT("Apartment_Mid_%d"), i + 1);
        Variant.BaseWidth = RandomStream.FRandRange(20.0f, 35.0f);
        Variant.BaseDepth = RandomStream.FRandRange(12.0f, 20.0f);
        Variant.FloorCount = FMath::RandRange(Params.ResidentialMinFloors, 12);
        Variant.BuildingType = ECityDistrictType::Residential;
        Variant.bHasRoofFeature = (RandomStream.FRand() < 0.5f);
        Variant.bHasPodium = false;
        Variant.FacadeColorIndex = RandomStream.RandRange(0, 4);
        Variants.Add(Variant);
    }

    // 低层住宅
    for (int32 i = 0; i < 3; i++)
    {
        FBuildingVariant Variant;
        Variant.Name = FString::Printf(TEXT("Apartment_Low_%d"), i + 1);
        Variant.BaseWidth = RandomStream.FRandRange(15.0f, 25.0f);
        Variant.BaseDepth = RandomStream.FRandRange(10.0f, 15.0f);
        Variant.FloorCount = FMath::RandRange(3, 6);
        Variant.BuildingType = ECityDistrictType::Residential;
        Variant.bHasRoofFeature = (RandomStream.FRand() < 0.7f);
        Variant.bHasPodium = false;
        Variant.FacadeColorIndex = RandomStream.RandRange(0, 4);
        Variants.Add(Variant);
    }
}

void UBuildingGenerator::GenerateIndustrialVariants(const FCityGenerationParameters& Params)
{
    // 仓库
    for (int32 i = 0; i < 3; i++)
    {
        FBuildingVariant Variant;
        Variant.Name = FString::Printf(TEXT("Warehouse_%d"), i + 1);
        Variant.BaseWidth = RandomStream.FRandRange(30.0f, 60.0f);
        Variant.BaseDepth = RandomStream.FRandRange(20.0f, 50.0f);
        Variant.FloorCount = FMath::RandRange(1, 3);
        Variant.BuildingType = ECityDistrictType::Industrial;
        Variant.bHasRoofFeature = false;
        Variant.bHasPodium = false;
        Variant.FacadeColorIndex = 0;
        Variants.Add(Variant);
    }

    // 工厂
    for (int32 i = 0; i < 2; i++)
    {
        FBuildingVariant Variant;
        Variant.Name = FString::Printf(TEXT("Factory_%d"), i + 1);
        Variant.BaseWidth = RandomStream.FRandRange(40.0f, 70.0f);
        Variant.BaseDepth = RandomStream.FRandRange(30.0f, 60.0f);
        Variant.FloorCount = FMath::RandRange(2, 5);
        Variant.BuildingType = ECityDistrictType::Industrial;
        Variant.bHasRoofFeature = false;
        Variant.bHasPodium = false;
        Variant.FacadeColorIndex = 0;
        Variants.Add(Variant);
    }
}

void UBuildingGenerator::PlaceBuildingsInBlock(const FCityBlock& Block, const FCityGenerationParameters& Params)
{
    float BlockWidth = Block.MaxBounds.X - Block.MinBounds.X;
    float BlockDepth = Block.MaxBounds.Y - Block.MinBounds.Y;

    if (BlockWidth < 20.0f || BlockDepth < 20.0f)
    {
        return; // 区块太小
    }

    // 计算建筑间距
    float BuildingSpacing = 30.0f; // 建筑之间最小间距
    float RoadMargin = 15.0f;      // 离道路边缘距离

    // 在区块中放置建筑
    for (float Y = Block.MinBounds.Y + RoadMargin; Y < Block.MaxBounds.Y - RoadMargin; Y += BuildingSpacing)
    {
        for (float X = Block.MinBounds.X + RoadMargin; X < Block.MaxBounds.X - RoadMargin; X += BuildingSpacing)
        {
            // 基于密度概率决定是否放置建筑
            if (RandomStream.FRand() > Block.BuildingDensity)
            {
                continue;
            }

            int32 VariantIdx = SelectVariantForBlock(Block, Params);
            if (VariantIdx < 0 || VariantIdx >= Variants.Num())
            {
                continue;
            }

            const FBuildingVariant& Variant = Variants[VariantIdx];

            // 检查建筑是否在区块边界内
            float HalfW = Variant.BaseWidth * 0.5f;
            float HalfD = Variant.BaseDepth * 0.5f;

            if (X - HalfW < Block.MinBounds.X || X + HalfW > Block.MaxBounds.X ||
                Y - HalfD < Block.MinBounds.Y || Y + HalfD > Block.MaxBounds.Y)
            {
                continue; // 建筑超出区块边界
            }

            // 添加微小随机偏移
            float OffsetX = RandomStream.FRandRange(-2.0f, 2.0f);
            float OffsetY = RandomStream.FRandRange(-2.0f, 2.0f);

            FBuildingInstance Instance;
            Instance.WorldLocation = FVector(X + OffsetX, Y + OffsetY, 0.0f);
            Instance.RotationYaw = RandomStream.FRandRange(-5.0f, 5.0f); // 微小旋转
            Instance.Scale = FVector(
                RandomStream.FRandRange(0.9f, 1.1f),
                RandomStream.FRandRange(0.9f, 1.1f),
                RandomStream.FRandRange(0.95f, 1.05f)
            );
            Instance.VariantIndex = VariantIdx;
            Instance.BlockID = Block.BlockID;

            BuildingInstances.Add(Instance);
        }
    }
}

int32 UBuildingGenerator::SelectVariantForBlock(const FCityBlock& Block, const FCityGenerationParameters& Params)
{
    // 收集与区块类型匹配的变体
    TArray<int32> MatchingVariants;
    for (int32 i = 0; i < Variants.Num(); i++)
    {
        if (Variants[i].BuildingType == Block.DistrictType ||
            (Block.DistrictType == ECityDistrictType::Mixed && 
             (Variants[i].BuildingType == ECityDistrictType::Commercial ||
              Variants[i].BuildingType == ECityDistrictType::Residential)))
        {
            MatchingVariants.Add(i);
        }
    }

    if (MatchingVariants.Num() == 0)
    {
        // 回退：使用任意变体
        if (Variants.Num() > 0)
        {
            return RandomStream.RandRange(0, Variants.Num() - 1);
        }
        return -1;
    }

    return MatchingVariants[RandomStream.RandRange(0, MatchingVariants.Num() - 1)];
}

void UBuildingGenerator::GetBuildingStats(int32& OutTotalBuildings, float& OutAverageFloors,
                                           float& OutMaxFloors) const
{
    OutTotalBuildings = BuildingInstances.Num();
    OutAverageFloors = 0.0f;
    OutMaxFloors = 0.0f;

    if (BuildingInstances.Num() == 0)
    {
        return;
    }

    int32 TotalFloors = 0;
    for (const FBuildingInstance& Instance : BuildingInstances)
    {
        if (Instance.VariantIndex >= 0 && Instance.VariantIndex < Variants.Num())
        {
            int32 Floors = Variants[Instance.VariantIndex].FloorCount;
            TotalFloors += Floors;
            OutMaxFloors = FMath::Max(OutMaxFloors, (float)Floors);
        }
    }

    OutAverageFloors = (float)TotalFloors / BuildingInstances.Num();
}

void UBuildingGenerator::Reset()
{
    Variants.Empty();
    BuildingInstances.Empty();
}
