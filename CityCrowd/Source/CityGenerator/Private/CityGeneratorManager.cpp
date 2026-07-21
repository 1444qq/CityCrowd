#include "CityGeneratorManager.h"
#include "RoadNetworkGenerator.h"
#include "DistrictPartitioner.h"
#include "BuildingGenerator.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"

ACityGeneratorManager::ACityGeneratorManager()
{
    PrimaryActorTick.bCanEverTick = false;

    RoadMeshComponent = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("RoadMesh"));
    RoadMeshComponent->SetupAttachment(RootComponent);

    BuildingMeshComponent = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("BuildingMesh"));
    BuildingMeshComponent->SetupAttachment(RootComponent);

    PropsMeshComponent = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("PropsMesh"));
    PropsMeshComponent->SetupAttachment(RootComponent);

    RoadGenerator = CreateDefaultSubobject<URoadNetworkGenerator>(TEXT("RoadGenerator"));
    DistrictPartitioner = CreateDefaultSubobject<UDistrictPartitioner>(TEXT("DistrictPartitioner"));
    BuildingGenerator = CreateDefaultSubobject<UBuildingGenerator>(TEXT("BuildingGenerator"));
}

void ACityGeneratorManager::BeginPlay()
{
    Super::BeginPlay();

    if (bAutoGenerateOnPlay)
    {
        GenerateCity();
    }
}

void ACityGeneratorManager::GenerateCity()
{
    UE_LOG(LogTemp, Log, TEXT("=== Starting City Generation ==="));

    // Step 1: 生成道路网络
    OnGenerationProgress.Broadcast(1, TEXT("生成道路网络..."));
    RoadGenerator->GenerateRoadNetwork(GenerationParams);

    // Step 2: 区域划分
    OnGenerationProgress.Broadcast(2, TEXT("划分城市区域..."));
    DistrictPartitioner->PartitionDistricts(GenerationParams, 
        RoadGenerator->GetRoadSegments(), 
        RoadGenerator->GetIntersections());

    // Step 3: 生成建筑变体
    OnGenerationProgress.Broadcast(3, TEXT("生成建筑变体..."));
    BuildingGenerator->InitializeVariants(GenerationParams);

    // Step 4: 放置建筑
    OnGenerationProgress.Broadcast(4, TEXT("放置建筑..."));
    BuildingGenerator->PlaceBuildings(GenerationParams, DistrictPartitioner->GetCityBlocks());

    // Step 5: 渲染
    OnGenerationProgress.Broadcast(5, TEXT("渲染道路..."));
    RenderRoads();

    OnGenerationProgress.Broadcast(6, TEXT("渲染建筑..."));
    RenderBuildings();

    OnGenerationProgress.Broadcast(7, TEXT("完成！"));
    OnGenerationComplete.Broadcast(true);

    UE_LOG(LogTemp, Log, TEXT("=== City Generation Complete ==="));
    UE_LOG(LogTemp, Log, TEXT("%s"), *GetGenerationReport());
}

void ACityGeneratorManager::GenerateRoadsOnly()
{
    RoadGenerator->GenerateRoadNetwork(GenerationParams);
    RenderRoads();
}

void ACityGeneratorManager::GenerateDistrictsOnly()
{
    DistrictPartitioner->PartitionDistricts(GenerationParams,
        RoadGenerator->GetRoadSegments(),
        RoadGenerator->GetIntersections());
}

void ACityGeneratorManager::GenerateBuildingsOnly()
{
    BuildingGenerator->InitializeVariants(GenerationParams);
    BuildingGenerator->PlaceBuildings(GenerationParams, DistrictPartitioner->GetCityBlocks());
    RenderBuildings();
}

void ACityGeneratorManager::ClearAll()
{
    RoadGenerator->Reset();
    DistrictPartitioner->Reset();
    BuildingGenerator->Reset();

    RoadMeshComponent->ClearAllMeshSections();
    BuildingMeshComponent->ClearAllMeshSections();
    PropsMeshComponent->ClearAllMeshSections();
}

FString ACityGeneratorManager::GetGenerationReport() const
{
    FString Report;
    Report += TEXT("=== City Generation Report ===\n");
    Report += FString::Printf(TEXT("City Size: %.0f x %.0f meters\n"), 
        GenerationParams.CityWidth, GenerationParams.CityLength);
    Report += FString::Printf(TEXT("Road Segments: %d\n"), RoadGenerator->GetRoadSegments().Num());
    Report += FString::Printf(TEXT("Intersections: %d\n"), RoadGenerator->GetIntersections().Num());
    Report += FString::Printf(TEXT("Road Coverage: %.1f%%\n"), RoadGenerator->GetRoadCoverage() * 100.0f);
    Report += FString::Printf(TEXT("Total Road Length: %.0f m\n"), RoadGenerator->GetTotalRoadLength());

    int32 Com, Res, Ind, Park, Mix;
    DistrictPartitioner->GetBlockStats(Com, Res, Ind, Park, Mix);
    Report += FString::Printf(TEXT("City Blocks: %d (Commercial:%d, Residential:%d, Industrial:%d, Park:%d, Mixed:%d)\n"),
        DistrictPartitioner->GetCityBlocks().Num(), Com, Res, Ind, Park, Mix);

    int32 TotalBuildings;
    float AvgFloors, MaxFloors;
    BuildingGenerator->GetBuildingStats(TotalBuildings, AvgFloors, MaxFloors);
    Report += FString::Printf(TEXT("Buildings: %d (Avg Floors: %.1f, Max Floors: %.0f)\n"),
        TotalBuildings, AvgFloors, MaxFloors);

    Report += FString::Printf(TEXT("Building Variants: %d\n"), BuildingGenerator->GetVariants().Num());

    return Report;
}

void ACityGeneratorManager::RenderRoads()
{
    TArray<FVector> AllVertices;
    TArray<int32> AllTriangles;
    TArray<FVector> AllNormals;
    TArray<FVector2D> AllUVs;
    TArray<FColor> AllColors;

    const TArray<FRoadSegment>& Roads = RoadGenerator->GetRoadSegments();

    for (const FRoadSegment& Road : Roads)
    {
        TArray<FVector> Vertices;
        TArray<int32> Triangles;
        TArray<FVector> Normals;

        GenerateRoadMesh(Road, Vertices, Triangles, Normals);

        int32 VertexOffset = AllVertices.Num();

        for (int32 i = 0; i < Triangles.Num(); i++)
        {
            Triangles[i] += VertexOffset;
        }

        AllVertices.Append(Vertices);
        AllTriangles.Append(Triangles);
        AllNormals.Append(Normals);

        // UV和颜色
        for (int32 i = 0; i < Vertices.Num(); i++)
        {
            AllUVs.Add(FVector2D(Vertices[i].X / 100.0f, Vertices[i].Y / 100.0f));

            FColor RoadColor;
            switch (Road.RoadType)
            {
            case ERoadType::Highway:
                RoadColor = FColor(60, 60, 65);     // 深灰色主干道
                break;
            case ERoadType::Arterial:
                RoadColor = FColor(75, 75, 80);     // 灰色次干道
                break;
            case ERoadType::Local:
                RoadColor = FColor(90, 90, 95);     // 浅灰支路
                break;
            default:
                RoadColor = FColor(100, 100, 105);
                break;
            }
            AllColors.Add(RoadColor);
        }
    }

    if (AllVertices.Num() > 0)
    {
        RoadMeshComponent->CreateMeshSection(0, AllVertices, AllTriangles, AllNormals, AllUVs, AllColors, 
            TArray<FProcMeshTangent>(), true);
    }
}

void ACityGeneratorManager::GenerateRoadMesh(const FRoadSegment& Road,
                                              TArray<FVector>& OutVertices,
                                              TArray<int32>& OutTriangles,
                                              TArray<FVector>& OutNormals)
{
    FVector2D Direction = (Road.EndPoint - Road.StartPoint).GetSafeNormal();
    FVector2D Perpendicular(-Direction.Y, Direction.X);

    float HalfWidth = Road.Width * 0.5f;

    FVector P1(Road.StartPoint.X + Perpendicular.X * HalfWidth, Road.StartPoint.Y + Perpendicular.Y * HalfWidth, 0.1f);
    FVector P2(Road.StartPoint.X - Perpendicular.X * HalfWidth, Road.StartPoint.Y - Perpendicular.Y * HalfWidth, 0.1f);
    FVector P3(Road.EndPoint.X + Perpendicular.X * HalfWidth, Road.EndPoint.Y + Perpendicular.Y * HalfWidth, 0.1f);
    FVector P4(Road.EndPoint.X - Perpendicular.X * HalfWidth, Road.EndPoint.Y - Perpendicular.Y * HalfWidth, 0.1f);

    OutVertices.Add(P1); // 0
    OutVertices.Add(P2); // 1
    OutVertices.Add(P3); // 2
    OutVertices.Add(P4); // 3

    // 两个三角形
    OutTriangles.Add(0); OutTriangles.Add(2); OutTriangles.Add(1);
    OutTriangles.Add(1); OutTriangles.Add(2); OutTriangles.Add(3);

    // 法线朝上
    for (int32 i = 0; i < 4; i++)
    {
        OutNormals.Add(FVector::UpVector);
    }
}

void ACityGeneratorManager::RenderBuildings()
{
    TArray<FVector> AllVertices;
    TArray<int32> AllTriangles;
    TArray<FVector> AllNormals;
    TArray<FVector2D> AllUVs;
    TArray<FColor> AllColors;

    const TArray<FBuildingInstance>& Instances = BuildingGenerator->GetBuildingInstances();
    const TArray<FBuildingVariant>& Variants = BuildingGenerator->GetVariants();

    for (const FBuildingInstance& Instance : Instances)
    {
        if (Instance.VariantIndex < 0 || Instance.VariantIndex >= Variants.Num())
        {
            continue;
        }

        const FBuildingVariant& Variant = Variants[Instance.VariantIndex];

        TArray<FVector> Vertices;
        TArray<int32> Triangles;
        TArray<FVector> Normals;
        TArray<FVector2D> UVs;

        GenerateBuildingMesh(Instance, Variant, Vertices, Triangles, Normals, UVs);

        int32 VertexOffset = AllVertices.Num();

        for (int32 i = 0; i < Triangles.Num(); i++)
        {
            Triangles[i] += VertexOffset;
        }

        AllVertices.Append(Vertices);
        AllTriangles.Append(Triangles);
        AllNormals.Append(Normals);
        AllUVs.Append(UVs);

        // 基于建筑类型的颜色
        FColor BuildingColor;
        switch (Variant.BuildingType)
        {
        case ECityDistrictType::Commercial:
            BuildingColor = FColor(70, 130, 180);  // 钢蓝色
            break;
        case ECityDistrictType::Residential:
            BuildingColor = FColor(210, 180, 140); // 黄褐色
            break;
        case ECityDistrictType::Industrial:
            BuildingColor = FColor(128, 128, 128); // 灰色
            break;
        default:
            BuildingColor = FColor(180, 180, 180);
            break;
        }

        for (int32 i = 0; i < Vertices.Num(); i++)
        {
            AllColors.Add(BuildingColor);
        }
    }

    if (AllVertices.Num() > 0)
    {
        BuildingMeshComponent->CreateMeshSection(0, AllVertices, AllTriangles, AllNormals, AllUVs, AllColors,
            TArray<FProcMeshTangent>(), true);
    }
}

void ACityGeneratorManager::GenerateBuildingMesh(const FBuildingInstance& Instance,
                                                   const FBuildingVariant& Variant,
                                                   TArray<FVector>& OutVertices,
                                                   TArray<int32>& OutTriangles,
                                                   TArray<FVector>& OutNormals,
                                                   TArray<FVector2D>& OutUVs)
{
    float Width = Variant.BaseWidth * Instance.Scale.X;
    float Depth = Variant.BaseDepth * Instance.Scale.Y;
    float Height = Variant.FloorCount * GenerationParams.FloorHeight * Instance.Scale.Z;

    FVector Size(Width, Depth, Height);
    FVector Location = Instance.WorldLocation;
    Location.Z = Height * 0.5f; // 底部在地面

    CreateBoxMesh(Location, Size, OutVertices, OutTriangles, OutNormals, OutUVs);
}

void ACityGeneratorManager::CreateBoxMesh(const FVector& Location, const FVector& Size,
                                           TArray<FVector>& OutVertices,
                                           TArray<int32>& OutTriangles,
                                           TArray<FVector>& OutNormals,
                                           TArray<FVector2D>& OutUVs)
{
    float HalfW = Size.X * 0.5f;
    float HalfD = Size.Y * 0.5f;
    float HalfH = Size.Z * 0.5f;

    FVector Center = Location;

    // 8个顶点
    FVector V0 = Center + FVector(-HalfW, -HalfD, -HalfH);
    FVector V1 = Center + FVector( HalfW, -HalfD, -HalfH);
    FVector V2 = Center + FVector( HalfW,  HalfD, -HalfH);
    FVector V3 = Center + FVector(-HalfW,  HalfD, -HalfH);
    FVector V4 = Center + FVector(-HalfW, -HalfD,  HalfH);
    FVector V5 = Center + FVector( HalfW, -HalfD,  HalfH);
    FVector V6 = Center + FVector( HalfW,  HalfD,  HalfH);
    FVector V7 = Center + FVector(-HalfW,  HalfD,  HalfH);

    // 底面 (0,1,2,3)
    OutVertices.Add(V0); OutVertices.Add(V1); OutVertices.Add(V2); OutVertices.Add(V3);
    OutTriangles.Add(0); OutTriangles.Add(2); OutTriangles.Add(1);
    OutTriangles.Add(0); OutTriangles.Add(3); OutTriangles.Add(2);
    for (int32 i = 0; i < 4; i++) { OutNormals.Add(FVector::DownVector); OutUVs.Add(FVector2D::ZeroVector); }

    // 顶面 (4,5,6,7)
    OutVertices.Add(V4); OutVertices.Add(V5); OutVertices.Add(V6); OutVertices.Add(V7);
    OutTriangles.Add(4); OutTriangles.Add(5); OutTriangles.Add(6);
    OutTriangles.Add(4); OutTriangles.Add(6); OutTriangles.Add(7);
    for (int32 i = 0; i < 4; i++) { OutNormals.Add(FVector::UpVector); OutUVs.Add(FVector2D::ZeroVector); }

    // 前面 (0,1,5,4)
    OutVertices.Add(V0); OutVertices.Add(V1); OutVertices.Add(V5); OutVertices.Add(V4);
    OutTriangles.Add(8); OutTriangles.Add(9); OutTriangles.Add(10);
    OutTriangles.Add(8); OutTriangles.Add(10); OutTriangles.Add(11);
    for (int32 i = 0; i < 4; i++) { OutNormals.Add(FVector::BackwardVector); OutUVs.Add(FVector2D::ZeroVector); }

    // 右面 (1,2,6,5)
    OutVertices.Add(V1); OutVertices.Add(V2); OutVertices.Add(V6); OutVertices.Add(V5);
    OutTriangles.Add(12); OutTriangles.Add(13); OutTriangles.Add(14);
    OutTriangles.Add(12); OutTriangles.Add(14); OutTriangles.Add(15);
    for (int32 i = 0; i < 4; i++) { OutNormals.Add(FVector::RightVector); OutUVs.Add(FVector2D::ZeroVector); }

    // 后面 (2,3,7,6)
    OutVertices.Add(V2); OutVertices.Add(V3); OutVertices.Add(V7); OutVertices.Add(V6);
    OutTriangles.Add(16); OutTriangles.Add(17); OutTriangles.Add(18);
    OutTriangles.Add(16); OutTriangles.Add(18); OutTriangles.Add(19);
    for (int32 i = 0; i < 4; i++) { OutNormals.Add(FVector::ForwardVector); OutUVs.Add(FVector2D::ZeroVector); }

    // 左面 (3,0,4,7)
    OutVertices.Add(V3); OutVertices.Add(V0); OutVertices.Add(V4); OutVertices.Add(V7);
    OutTriangles.Add(20); OutTriangles.Add(21); OutTriangles.Add(22);
    OutTriangles.Add(20); OutTriangles.Add(22); OutTriangles.Add(23);
    for (int32 i = 0; i < 4; i++) { OutNormals.Add(FVector::LeftVector); OutUVs.Add(FVector2D::ZeroVector); }
}
