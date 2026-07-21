// CityCrowd 自动化测试
// 使用 UE5 Automation Test Framework
// 运行方式: UE5Editor-Cmd CityCrowd.uproject -nullrhi -ExecCmds="Automation RunTests CityCrowd"

#include "Misc/AutomationTest.h"
#include "CityGenerationParameters.h"
#include "RoadNetworkGenerator.h"
#include "DistrictPartitioner.h"
#include "BuildingGenerator.h"

#if WITH_AUTOMATION_TESTS

// ============================================================
// 道路网络生成器测试
// ============================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRoadNetworkBasicTest, "CityCrowd.RoadNetwork.BasicGeneration",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FRoadNetworkBasicTest::RunTest(const FString& Parameters)
{
    // 创建参数
    FCityGenerationParameters Params;
    Params.CityWidth = 2000.0f;
    Params.CityLength = 2000.0f;
    Params.HighwaySpacing = 500.0f;
    Params.ArterialSpacing = 250.0f;
    Params.LocalStreetSpacing = 100.0f;
    Params.RandomSeed = 42;

    // 创建生成器
    URoadNetworkGenerator* Generator = NewObject<URoadNetworkGenerator>();
    Generator->GenerateRoadNetwork(Params);

    // 验证道路段数量
    const TArray<FRoadSegment>& Roads = Generator->GetRoadSegments();
    TestTrue(TEXT("Road segments should be generated"), Roads.Num() > 0);

    // 验证交叉点数量
    const TArray<FRoadIntersection>& Intersections = Generator->GetIntersections();
    TestTrue(TEXT("Intersections should be generated"), Intersections.Num() > 0);

    // 验证道路覆盖率在合理范围内
    float Coverage = Generator->GetRoadCoverage();
    TestTrue(TEXT("Road coverage should be > 0"), Coverage > 0.0f);
    TestTrue(TEXT("Road coverage should be < 0.5"), Coverage < 0.5f);

    // 验证总长度
    float TotalLength = Generator->GetTotalRoadLength();
    TestTrue(TEXT("Total road length should be > 0"), TotalLength > 0.0f);

    UE_LOG(LogTemp, Log, TEXT("Road test: %d roads, %d intersections, %.1f%% coverage, %.0fm length"),
           Roads.Num(), Intersections.Num(), Coverage * 100.0f, TotalLength);

    return true;
}

// ============================================================
// 区域划分测试
// ============================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDistrictPartitionTest, "CityCrowd.District.Partitioning",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FDistrictPartitionTest::RunTest(const FString& Parameters)
{
    FCityGenerationParameters Params;
    Params.CityWidth = 2000.0f;
    Params.CityLength = 2000.0f;
    Params.RandomSeed = 42;

    // 先生成道路
    URoadNetworkGenerator* RoadGen = NewObject<URoadNetworkGenerator>();
    RoadGen->GenerateRoadNetwork(Params);

    // 区域划分
    UDistrictPartitioner* Partitioner = NewObject<UDistrictPartitioner>();
    Partitioner->PartitionDistricts(Params, RoadGen->GetRoadSegments(), RoadGen->GetIntersections());

    // 验证区块数量
    const TArray<FCityBlock>& Blocks = Partitioner->GetCityBlocks();
    TestTrue(TEXT("City blocks should be generated"), Blocks.Num() > 0);

    // 验证每种类型的区块都存在
    int32 Commercial, Residential, Industrial, Park, Mixed;
    Partitioner->GetBlockStats(Commercial, Residential, Industrial, Park, Mixed);
    
    TestTrue(TEXT("Should have commercial blocks"), Commercial > 0);
    TestTrue(TEXT("Should have residential blocks"), Residential > 0);

    // 验证每个区块有有效面积
    for (const FCityBlock& Block : Blocks)
    {
        TestTrue(TEXT("Block area should be > 0"), Block.Area > 0.0f);
    }

    UE_LOG(LogTemp, Log, TEXT("District test: %d blocks (C:%d R:%d I:%d P:%d M:%d)"),
           Blocks.Num(), Commercial, Residential, Industrial, Park, Mixed);

    return true;
}

// ============================================================
// 建筑生成器测试
// ============================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBuildingGenerationTest, "CityCrowd.Building.Generation",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FBuildingGenerationTest::RunTest(const FString& Parameters)
{
    FCityGenerationParameters Params;
    Params.CityWidth = 2000.0f;
    Params.CityLength = 2000.0f;
    Params.RandomSeed = 42;

    // 完整流程
    URoadNetworkGenerator* RoadGen = NewObject<URoadNetworkGenerator>();
    RoadGen->GenerateRoadNetwork(Params);

    UDistrictPartitioner* Partitioner = NewObject<UDistrictPartitioner>();
    Partitioner->PartitionDistricts(Params, RoadGen->GetRoadSegments(), RoadGen->GetIntersections());

    UBuildingGenerator* BuildingGen = NewObject<UBuildingGenerator>();
    BuildingGen->InitializeVariants(Params);
    BuildingGen->PlaceBuildings(Params, Partitioner->GetCityBlocks());

    // 验证变体
    const TArray<FBuildingVariant>& Variants = BuildingGen->GetVariants();
    TestTrue(TEXT("Building variants should be generated"), Variants.Num() > 0);

    // 验证建筑实例
    const TArray<FBuildingInstance>& Buildings = BuildingGen->GetBuildingInstances();
    TestTrue(TEXT("Building instances should be placed"), Buildings.Num() > 0);

    // 验证统计
    int32 TotalBuildings;
    float AvgFloors, MaxFloors;
    BuildingGen->GetBuildingStats(TotalBuildings, AvgFloors, MaxFloors);
    
    TestTrue(TEXT("Average floors should be > 0"), AvgFloors > 0.0f);
    TestTrue(TEXT("Max floors should be >= average"), MaxFloors >= AvgFloors);

    UE_LOG(LogTemp, Log, TEXT("Building test: %d variants, %d buildings, avg %.1f floors, max %.0f floors"),
           Variants.Num(), TotalBuildings, AvgFloors, MaxFloors);

    return true;
}

// ============================================================
// 完整城市生成集成测试
// ============================================================

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCityIntegrationTest, "CityCrowd.Integration.FullCityGeneration",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FCityIntegrationTest::RunTest(const FString& Parameters)
{
    FCityGenerationParameters Params;
    Params.CityWidth = 4000.0f;
    Params.CityLength = 4000.0f;
    Params.HighwaySpacing = 800.0f;
    Params.ArterialSpacing = 400.0f;
    Params.LocalStreetSpacing = 100.0f;
    Params.RandomSeed = 42;

    // 1. 道路网络
    URoadNetworkGenerator* RoadGen = NewObject<URoadNetworkGenerator>();
    RoadGen->GenerateRoadNetwork(Params);
    TestTrue(TEXT("Road network generated"), RoadGen->GetRoadSegments().Num() > 0);

    // 2. 区域划分
    UDistrictPartitioner* Partitioner = NewObject<UDistrictPartitioner>();
    Partitioner->PartitionDistricts(Params, RoadGen->GetRoadSegments(), RoadGen->GetIntersections());
    TestTrue(TEXT("Districts partitioned"), Partitioner->GetCityBlocks().Num() > 0);

    // 3. 建筑生成
    UBuildingGenerator* BuildingGen = NewObject<UBuildingGenerator>();
    BuildingGen->InitializeVariants(Params);
    BuildingGen->PlaceBuildings(Params, Partitioner->GetCityBlocks());
    TestTrue(TEXT("Buildings placed"), BuildingGen->GetBuildingInstances().Num() > 0);

    // 4. 验证城市规模
    int32 TotalBuildings;
    float AvgFloors, MaxFloors;
    BuildingGen->GetBuildingStats(TotalBuildings, AvgFloors, MaxFloors);

    // 4km x 4km 城市应该有相当数量的建筑
    TestTrue(TEXT("Large city should have many buildings"), TotalBuildings > 100);

    int32 Com, Res, Ind, Park, Mix;
    Partitioner->GetBlockStats(Com, Res, Ind, Park, Mix);
    int32 TotalBlocks = Partitioner->GetCityBlocks().Num();

    UE_LOG(LogTemp, Log, TEXT("=== Integration Test Summary ==="));
    UE_LOG(LogTemp, Log, TEXT("Roads: %d, Intersections: %d"),
           RoadGen->GetRoadSegments().Num(), RoadGen->GetIntersections().Num());
    UE_LOG(LogTemp, Log, TEXT("Blocks: %d (C:%d R:%d I:%d P:%d M:%d)"),
           TotalBlocks, Com, Res, Ind, Park, Mix);
    UE_LOG(LogTemp, Log, TEXT("Buildings: %d (avg %.1f floors, max %.0f)"),
           TotalBuildings, AvgFloors, MaxFloors);
    UE_LOG(LogTemp, Log, TEXT("Road coverage: %.1f%%"), RoadGen->GetRoadCoverage() * 100.0f);

    return true;
}

#endif // WITH_AUTOMATION_TESTS
