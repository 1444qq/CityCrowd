#pragma once

#include "CoreMinimal.h"
#include "CityGenerationParameters.h"
#include "RoadNetworkGenerator.generated.h"

/** 道路段数据结构 */
USTRUCT(BlueprintType)
struct CITYGENERATOR_API FRoadSegment
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    FVector2D StartPoint;

    UPROPERTY(BlueprintReadOnly)
    FVector2D EndPoint;

    UPROPERTY(BlueprintReadOnly)
    ERoadType RoadType;

    UPROPERTY(BlueprintReadOnly)
    float Width;

    FRoadSegment()
        : StartPoint(FVector2D::ZeroVector)
        , EndPoint(FVector2D::ZeroVector)
        , RoadType(ERoadType::Local)
        , Width(12.0f)
    {}

    FRoadSegment(const FVector2D& InStart, const FVector2D& InEnd, ERoadType InType, float InWidth)
        : StartPoint(InStart)
        , EndPoint(InEnd)
        , RoadType(InType)
        , Width(InWidth)
    {}
};

/** 道路交叉点 */
USTRUCT(BlueprintType)
struct CITYGENERATOR_API FRoadIntersection
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    FVector2D Location;

    UPROPERTY(BlueprintReadOnly)
    TArray<int32> ConnectedRoadIndices;

    FRoadIntersection()
        : Location(FVector2D::ZeroVector)
    {}
};

/** 道路网络生成器 - 生成城市道路骨架 */
UCLASS(BlueprintType)
class CITYGENERATOR_API URoadNetworkGenerator : public UObject
{
    GENERATED_BODY()

public:
    /** 生成道路网络 */
    UFUNCTION(BlueprintCallable, Category = "City Generation")
    void GenerateRoadNetwork(const FCityGenerationParameters& Params);

    /** 获取所有道路段 */
    UFUNCTION(BlueprintCallable, Category = "City Generation")
    const TArray<FRoadSegment>& GetRoadSegments() const { return RoadSegments; }

    /** 获取所有交叉点 */
    UFUNCTION(BlueprintCallable, Category = "City Generation")
    const TArray<FRoadIntersection>& GetIntersections() const { return Intersections; }

    /** 获取道路覆盖率 (0-1) */
    UFUNCTION(BlueprintCallable, Category = "City Generation")
    float GetRoadCoverage() const { return RoadCoverage; }

    /** 获取总道路长度（米） */
    UFUNCTION(BlueprintCallable, Category = "City Generation")
    float GetTotalRoadLength() const { return TotalRoadLength; }

    /** 重置生成器 */
    UFUNCTION(BlueprintCallable, Category = "City Generation")
    void Reset();

private:
    /** 生成主干道网格 */
    void GenerateHighways(const FCityGenerationParameters& Params);

    /** 生成次干道 */
    void GenerateArterials(const FCityGenerationParameters& Params);

    /** 生成支路 */
    void GenerateLocalStreets(const FCityGenerationParameters& Params);

    /** 为指定区域添加支路 */
    void AddLocalStreetsToBlock(const FVector2D& BlockMin, const FVector2D& BlockMax, 
                                 const FCityGenerationParameters& Params);

    /** 添加道路段并更新交叉点 */
    int32 AddRoadSegment(const FRoadSegment& Segment);

    /** 查找或创建交叉点 */
    int32 FindOrCreateIntersection(const FVector2D& Location);

    /** 计算道路覆盖率 */
    void CalculateCoverage(const FCityGenerationParameters& Params);

    /** 所有道路段 */
    UPROPERTY()
    TArray<FRoadSegment> RoadSegments;

    /** 所有交叉点 */
    UPROPERTY()
    TArray<FRoadIntersection> Intersections;

    /** 道路覆盖率 */
    float RoadCoverage = 0.0f;

    /** 总道路长度 */
    float TotalRoadLength = 0.0f;

    /** 主干道数量 */
    int32 HighwayCount = 0;

    /** 次干道数量 */
    int32 ArterialCount = 0;

    /** 支路数量 */
    int32 LocalStreetCount = 0;
};
