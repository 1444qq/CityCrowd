#pragma once

#include "CoreMinimal.h"
#include "CityGenerationParameters.h"
#include "DistrictPartitioner.generated.h"

/** 城市区块数据 */
USTRUCT(BlueprintType)
struct CITYGENERATOR_API FCityBlock
{
    GENERATED_BODY()

    /** 区块边界（左下角） */
    UPROPERTY(BlueprintReadOnly)
    FVector2D MinBounds;

    /** 区块边界（右上角） */
    UPROPERTY(BlueprintReadOnly)
    FVector2D MaxBounds;

    /** 区块类型 */
    UPROPERTY(BlueprintReadOnly)
    ECityDistrictType DistrictType;

    /** 区块中心点 */
    UPROPERTY(BlueprintReadOnly)
    FVector2D Center;

    /** 区块面积（平方米） */
    UPROPERTY(BlueprintReadOnly)
    float Area;

    /** 建筑密度 (0-1) */
    UPROPERTY(BlueprintReadOnly)
    float BuildingDensity;

    /** 区块ID */
    UPROPERTY(BlueprintReadOnly)
    int32 BlockID;

    FCityBlock()
        : MinBounds(FVector2D::ZeroVector)
        , MaxBounds(FVector2D::ZeroVector)
        , DistrictType(ECityDistrictType::Residential)
        , Center(FVector2D::ZeroVector)
        , Area(0.0f)
        , BuildingDensity(0.5f)
        , BlockID(-1)
    {}
};

/** 区域划分器 - 将城市划分为功能区块 */
UCLASS(BlueprintType)
class CITYGENERATOR_API UDistrictPartitioner : public UObject
{
    GENERATED_BODY()

public:
    /** 执行区域划分 */
    UFUNCTION(BlueprintCallable, Category = "City Generation")
    void PartitionDistricts(const FCityGenerationParameters& Params, 
                           const TArray<class FRoadSegment>& RoadSegments,
                           const TArray<class FRoadIntersection>& Intersections);

    /** 获取所有城市区块 */
    UFUNCTION(BlueprintCallable, Category = "City Generation")
    const TArray<FCityBlock>& GetCityBlocks() const { return CityBlocks; }

    /** 获取指定类型的区块 */
    UFUNCTION(BlueprintCallable, Category = "City Generation")
    TArray<FCityBlock> GetBlocksByType(ECityDistrictType Type) const;

    /** 获取区块统计 */
    UFUNCTION(BlueprintCallable, Category = "City Generation")
    void GetBlockStats(int32& OutCommercial, int32& OutResidential, 
                      int32& OutIndustrial, int32& OutPark, int32& OutMixed) const;

    /** 重置 */
    UFUNCTION(BlueprintCallable, Category = "City Generation")
    void Reset();

private:
    /** 从道路网络提取区块 */
    void ExtractBlocksFromRoads(const FCityGenerationParameters& Params,
                                const TArray<FRoadSegment>& RoadSegments,
                                const TArray<FRoadIntersection>& Intersections);

    /** 为区块分配类型 */
    void AssignDistrictTypes(const FCityGenerationParameters& Params);

    /** 计算区块中心点和面积 */
    void CalculateBlockProperties();

    /** 所有城市区块 */
    UPROPERTY()
    TArray<FCityBlock> CityBlocks;

    /** 随机数生成器 */
    FRandomStream RandomStream;
};
