#pragma once

#include "CoreMinimal.h"
#include "CityGenerationParameters.h"
#include "DistrictPartitioner.h"
#include "BuildingGenerator.generated.h"

/** 建筑变体描述 */
USTRUCT(BlueprintType)
struct CITYGENERATOR_API FBuildingVariant
{
    GENERATED_BODY()

    /** 变体名称 */
    UPROPERTY(BlueprintReadOnly)
    FString Name;

    /** 基础宽度（米） */
    UPROPERTY(BlueprintReadOnly)
    float BaseWidth;

    /** 基础深度（米） */
    UPROPERTY(BlueprintReadOnly)
    float BaseDepth;

    /** 楼层数 */
    UPROPERTY(BlueprintReadOnly)
    int32 FloorCount;

    /** 建筑类型 */
    UPROPERTY(BlueprintReadOnly)
    ECityDistrictType BuildingType;

    /** 是否有屋顶装饰 */
    UPROPERTY(BlueprintReadOnly)
    bool bHasRoofFeature;

    /** 是否有裙楼 */
    UPROPERTY(BlueprintReadOnly)
    bool bHasPodium;

    /** 外墙颜色变体索引 */
    UPROPERTY(BlueprintReadOnly)
    int32 FacadeColorIndex;

    FBuildingVariant()
        : Name(TEXT("Default"))
        , BaseWidth(20.0f)
        , BaseDepth(20.0f)
        , FloorCount(5)
        , BuildingType(ECityDistrictType::Residential)
        , bHasRoofFeature(false)
        , bHasPodium(false)
        , FacadeColorIndex(0)
    {}
};

/** 建筑实例数据 */
USTRUCT(BlueprintType)
struct CITYGENERATOR_API FBuildingInstance
{
    GENERATED_BODY()

    /** 世界位置 */
    UPROPERTY(BlueprintReadOnly)
    FVector WorldLocation;

    /** 旋转角度 */
    UPROPERTY(BlueprintReadOnly)
    float RotationYaw;

    /** 缩放 */
    UPROPERTY(BlueprintReadOnly)
    FVector Scale;

    /** 使用的变体索引 */
    UPROPERTY(BlueprintReadOnly)
    int32 VariantIndex;

    /** 所在区块ID */
    UPROPERTY(BlueprintReadOnly)
    int32 BlockID;

    FBuildingInstance()
        : WorldLocation(FVector::ZeroVector)
        , RotationYaw(0.0f)
        , Scale(FVector::OneVector)
        , VariantIndex(0)
        , BlockID(-1)
    {}
};

/** 建筑生成器 - 程序化生成建筑变体和放置 */
UCLASS(BlueprintType)
class CITYGENERATOR_API UBuildingGenerator : public UObject
{
    GENERATED_BODY()

public:
    /** 初始化建筑变体库 */
    UFUNCTION(BlueprintCallable, Category = "City Generation")
    void InitializeVariants(const FCityGenerationParameters& Params);

    /** 在城市区块中放置建筑 */
    UFUNCTION(BlueprintCallable, Category = "City Generation")
    void PlaceBuildings(const FCityGenerationParameters& Params,
                       const TArray<FCityBlock>& Blocks);

    /** 获取所有建筑变体 */
    UFUNCTION(BlueprintCallable, Category = "City Generation")
    const TArray<FBuildingVariant>& GetVariants() const { return Variants; }

    /** 获取所有建筑实例 */
    UFUNCTION(BlueprintCallable, Category = "City Generation")
    const TArray<FBuildingInstance>& GetBuildingInstances() const { return BuildingInstances; }

    /** 获取建筑统计 */
    UFUNCTION(BlueprintCallable, Category = "City Generation")
    void GetBuildingStats(int32& OutTotalBuildings, float& OutAverageFloors, 
                         float& OutMaxFloors) const;

    /** 重置 */
    UFUNCTION(BlueprintCallable, Category = "City Generation")
    void Reset();

private:
    /** 生成商业建筑变体 */
    void GenerateCommercialVariants(const FCityGenerationParameters& Params);

    /** 生成住宅建筑变体 */
    void GenerateResidentialVariants(const FCityGenerationParameters& Params);

    /** 生成工业建筑变体 */
    void GenerateIndustrialVariants(const FCityGenerationParameters& Params);

    /** 在单个区块中放置建筑 */
    void PlaceBuildingsInBlock(const FCityBlock& Block, const FCityGenerationParameters& Params);

    /** 选择一个合适的建筑变体 */
    int32 SelectVariantForBlock(const FCityBlock& Block, const FCityGenerationParameters& Params);

    /** 建筑变体库 */
    UPROPERTY()
    TArray<FBuildingVariant> Variants;

    /** 建筑实例 */
    UPROPERTY()
    TArray<FBuildingInstance> BuildingInstances;

    /** 随机数生成器 */
    FRandomStream RandomStream;
};
