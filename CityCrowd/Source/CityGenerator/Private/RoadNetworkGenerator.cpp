#include "RoadNetworkGenerator.h"
#include "Math/RandomStream.h"

void URoadNetworkGenerator::GenerateRoadNetwork(const FCityGenerationParameters& Params)
{
    Reset();

    // 1. 生成主干道网格
    GenerateHighways(Params);

    // 2. 在主干道网格中生成次干道
    GenerateArterials(Params);

    // 3. 在次干道划分的区块中生成支路
    GenerateLocalStreets(Params);

    // 4. 计算统计数据
    CalculateCoverage(Params);

    UE_LOG(LogTemp, Log, TEXT("Road network generated: %d highways, %d arterials, %d local streets, %d intersections"),
           HighwayCount, ArterialCount, LocalStreetCount, Intersections.Num());
    UE_LOG(LogTemp, Log, TEXT("Total road length: %.0fm, Road coverage: %.2f%%"),
           TotalRoadLength, RoadCoverage * 100.0f);
}

void URoadNetworkGenerator::GenerateHighways(const FCityGenerationParameters& Params)
{
    FRandomStream Random(Params.RandomSeed);

    const float HalfW = Params.CityWidth * 0.5f;
    const float HalfL = Params.CityLength * 0.5f;

    // 生成水平主干道
    for (float Y = -HalfL + Params.HighwaySpacing * 0.5f; 
         Y < HalfL; 
         Y += Params.HighwaySpacing)
    {
        FRoadSegment Segment(
            FVector2D(-HalfW, Y),
            FVector2D(HalfW, Y),
            ERoadType::Highway,
            Params.HighwayWidth
        );
        AddRoadSegment(Segment);
        HighwayCount++;
    }

    // 生成垂直主干道
    for (float X = -HalfW + Params.HighwaySpacing * 0.5f; 
         X < HalfW; 
         X += Params.HighwaySpacing)
    {
        FRoadSegment Segment(
            FVector2D(X, -HalfL),
            FVector2D(X, HalfL),
            ERoadType::Highway,
            Params.HighwayWidth
        );
        AddRoadSegment(Segment);
        HighwayCount++;
    }
}

void URoadNetworkGenerator::GenerateArterials(const FCityGenerationParameters& Params)
{
    const float HalfW = Params.CityWidth * 0.5f;
    const float HalfL = Params.CityLength * 0.5f;

    // 在每个主干道区块中生成次干道
    for (float BlockY = -HalfL; BlockY < HalfL; BlockY += Params.HighwaySpacing)
    {
        for (float BlockX = -HalfW; BlockX < HalfW; BlockX += Params.HighwaySpacing)
        {
            float BlockEndX = FMath::Min(BlockX + Params.HighwaySpacing, HalfW);
            float BlockEndY = FMath::Min(BlockY + Params.HighwaySpacing, HalfL);

            // 水平次干道
            for (float Y = BlockY + Params.ArterialSpacing; Y < BlockEndY; Y += Params.ArterialSpacing)
            {
                FRoadSegment Segment(
                    FVector2D(BlockX, Y),
                    FVector2D(BlockEndX, Y),
                    ERoadType::Arterial,
                    Params.ArterialWidth
                );
                AddRoadSegment(Segment);
                ArterialCount++;
            }

            // 垂直次干道
            for (float X = BlockX + Params.ArterialSpacing; X < BlockEndX; X += Params.ArterialSpacing)
            {
                FRoadSegment Segment(
                    FVector2D(X, BlockY),
                    FVector2D(X, BlockEndY),
                    ERoadType::Arterial,
                    Params.ArterialWidth
                );
                AddRoadSegment(Segment);
                ArterialCount++;
            }
        }
    }
}

void URoadNetworkGenerator::GenerateLocalStreets(const FCityGenerationParameters& Params)
{
    // 为每个次干道区块添加支路
    for (int32 i = 0; i < Intersections.Num(); i++)
    {
        const FRoadIntersection& Intersection = Intersections[i];

        // 查找相邻交叉点形成区块
        for (int32 j = i + 1; j < Intersections.Num(); j++)
        {
            const FRoadIntersection& Other = Intersections[j];
            float Dx = FMath::Abs(Intersection.Location.X - Other.Location.X);
            float Dy = FMath::Abs(Intersection.Location.Y - Other.Location.Y);

            // 如果两个交叉点在合理的支路间距范围内
            if (Dx <= Params.ArterialSpacing && Dy <= Params.ArterialSpacing &&
                Dx > 10.0f && Dy > 10.0f)
            {
                // 检查是否已有直接连接的道路
                bool bAlreadyConnected = false;
                for (int32 RoadIdx : Intersection.ConnectedRoadIndices)
                {
                    const FRoadSegment& Road = RoadSegments[RoadIdx];
                    if ((Road.StartPoint.Equals(Intersection.Location, 1.0f) && 
                         Road.EndPoint.Equals(Other.Location, 1.0f)) ||
                        (Road.EndPoint.Equals(Intersection.Location, 1.0f) && 
                         Road.StartPoint.Equals(Other.Location, 1.0f)))
                    {
                        bAlreadyConnected = true;
                        break;
                    }
                }

                if (!bAlreadyConnected)
                {
                    FVector2D BlockMin(
                        FMath::Min(Intersection.Location.X, Other.Location.X),
                        FMath::Min(Intersection.Location.Y, Other.Location.Y)
                    );
                    FVector2D BlockMax(
                        FMath::Max(Intersection.Location.X, Other.Location.X),
                        FMath::Max(Intersection.Location.Y, Other.Location.Y)
                    );

                    AddLocalStreetsToBlock(BlockMin, BlockMax, Params);
                }
            }
        }
    }
}

void URoadNetworkGenerator::AddLocalStreetsToBlock(const FVector2D& BlockMin, const FVector2D& BlockMax,
                                                    const FCityGenerationParameters& Params)
{
    float BlockWidth = BlockMax.X - BlockMin.X;
    float BlockHeight = BlockMax.Y - BlockMin.Y;

    // 如果区块太小，不添加支路
    if (BlockWidth < Params.LocalStreetSpacing * 2.0f || BlockHeight < Params.LocalStreetSpacing * 2.0f)
    {
        return;
    }

    // 水平支路
    for (float Y = BlockMin.Y + Params.LocalStreetSpacing; Y < BlockMax.Y; Y += Params.LocalStreetSpacing)
    {
        FRoadSegment Segment(
            FVector2D(BlockMin.X, Y),
            FVector2D(BlockMax.X, Y),
            ERoadType::Local,
            Params.LocalStreetWidth
        );
        AddRoadSegment(Segment);
        LocalStreetCount++;
    }

    // 垂直支路
    for (float X = BlockMin.X + Params.LocalStreetSpacing; X < BlockMax.X; X += Params.LocalStreetSpacing)
    {
        FRoadSegment Segment(
            FVector2D(X, BlockMin.Y),
            FVector2D(X, BlockMax.Y),
            ERoadType::Local,
            Params.LocalStreetWidth
        );
        AddRoadSegment(Segment);
        LocalStreetCount++;
    }
}

int32 URoadNetworkGenerator::AddRoadSegment(const FRoadSegment& Segment)
{
    int32 Index = RoadSegments.Add(Segment);

    // 更新交叉点
    int32 StartIdx = FindOrCreateIntersection(Segment.StartPoint);
    int32 EndIdx = FindOrCreateIntersection(Segment.EndPoint);

    Intersections[StartIdx].ConnectedRoadIndices.Add(Index);
    Intersections[EndIdx].ConnectedRoadIndices.Add(Index);

    TotalRoadLength += FVector2D::Distance(Segment.StartPoint, Segment.EndPoint);

    return Index;
}

int32 URoadNetworkGenerator::FindOrCreateIntersection(const FVector2D& Location)
{
    // 查找现有交叉点（容差1米内）
    for (int32 i = 0; i < Intersections.Num(); i++)
    {
        if (Intersections[i].Location.Equals(Location, 1.0f))
        {
            return i;
        }
    }

    // 创建新交叉点
    FRoadIntersection NewIntersection;
    NewIntersection.Location = Location;
    return Intersections.Add(NewIntersection);
}

void URoadNetworkGenerator::CalculateCoverage(const FCityGenerationParameters& Params)
{
    float CityArea = Params.CityWidth * Params.CityLength;
    if (CityArea <= 0.0f)
    {
        RoadCoverage = 0.0f;
        return;
    }

    float TotalRoadArea = 0.0f;
    for (const FRoadSegment& Road : RoadSegments)
    {
        float Length = FVector2D::Distance(Road.StartPoint, Road.EndPoint);
        TotalRoadArea += Length * Road.Width;
    }

    // 考虑交叉点重叠，简单折减
    float OverlapFactor = 0.85f;
    RoadCoverage = (TotalRoadArea * OverlapFactor) / CityArea;
}

void URoadNetworkGenerator::Reset()
{
    RoadSegments.Empty();
    Intersections.Empty();
    RoadCoverage = 0.0f;
    TotalRoadLength = 0.0f;
    HighwayCount = 0;
    ArterialCount = 0;
    LocalStreetCount = 0;
}
