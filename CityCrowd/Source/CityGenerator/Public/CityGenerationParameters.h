#pragma once

#include "CoreMinimal.h"
#include "CityGenerationParameters.generated.h"

/** 城市区域类型 */
UENUM(BlueprintType)
enum class ECityDistrictType : uint8
{
    Commercial    UMETA(DisplayName = "商业区"),
    Residential   UMETA(DisplayName = "住宅区"),
    Industrial    UMETA(DisplayName = "工业区"),
    Park          UMETA(DisplayName = "公园"),
    Mixed         UMETA(DisplayName = "混合区"),
    Government    UMETA(DisplayName = "行政区")
};

/** 道路类型 */
UENUM(BlueprintType)
enum class ERoadType : uint8
{
    Highway       UMETA(DisplayName = "主干道"),
    Arterial      UMETA(DisplayName = "次干道"),
    Local         UMETA(DisplayName = "支路"),
    Alley         UMETA(DisplayName = "小巷")
};

/** 城市生成参数 */
USTRUCT(BlueprintType)
struct CITYGENERATOR_API FCityGenerationParameters
{
    GENERATED_BODY()

    /** 城市总宽度（米） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City|Size")
    float CityWidth = 4000.0f;

    /** 城市总长度（米） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City|Size")
    float CityLength = 4000.0f;

    /** 主干道间距（米） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Road|Highway")
    float HighwaySpacing = 800.0f;

    /** 次干道间距（米） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Road|Arterial")
    float ArterialSpacing = 400.0f;

    /** 支路间距（米） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Road|Local")
    float LocalStreetSpacing = 100.0f;

    /** 主干道宽度（米） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Road|Width")
    float HighwayWidth = 30.0f;

    /** 次干道宽度（米） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Road|Width")
    float ArterialWidth = 20.0f;

    /** 支路宽度（米） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Road|Width")
    float LocalStreetWidth = 12.0f;

    /** 人行道宽度（米） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Road|Width")
    float SidewalkWidth = 3.0f;

    /** 商业区建筑密度 (0-1) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "District|Commercial")
    float CommercialDensity = 0.8f;

    /** 住宅区建筑密度 (0-1) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "District|Residential")
    float ResidentialDensity = 0.6f;

    /** 工业区建筑密度 (0-1) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "District|Industrial")
    float IndustrialDensity = 0.5f;

    /** 商业区最小建筑高度（层） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building|Commercial")
    int32 CommercialMinFloors = 5;

    /** 商业区最大建筑高度（层） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building|Commercial")
    int32 CommercialMaxFloors = 50;

    /** 住宅区最小建筑高度（层） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building|Residential")
    int32 ResidentialMinFloors = 3;

    /** 住宅区最大建筑高度（层） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building|Residential")
    int32 ResidentialMaxFloors = 30;

    /** 每层高度（米） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building|General")
    float FloorHeight = 3.5f;

    /** 最大建筑变体数量 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building|Variation")
    int32 MaxBuildingVariants = 20;

    /** 随机种子 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General")
    int32 RandomSeed = 42;

    /** 是否生成地形 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain")
    bool bGenerateTerrain = false;

    /** 地形最大高度变化（米） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain")
    float TerrainMaxHeight = 20.0f;
};
