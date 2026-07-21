#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CityGenerationParameters.h"
#include "CityGeneratorManager.generated.h"

class URoadNetworkGenerator;
class UDistrictPartitioner;
class UBuildingGenerator;

/** 城市生成进度代理 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCityGenerationProgress, int32, Step, const FString&, StepName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCityGenerationComplete, bool, bSuccess);

/** 城市生成管理器 - 整合道路、区域、建筑生成 */
UCLASS(BlueprintType)
class CITYGENERATOR_API ACityGeneratorManager : public AActor
{
    GENERATED_BODY()

public:
    ACityGeneratorManager();

    /** 生成完整城市 */
    UFUNCTION(BlueprintCallable, Category = "City Generation", CallInEditor = true)
    void GenerateCity();

    /** 仅生成道路网络 */
    UFUNCTION(BlueprintCallable, Category = "City Generation")
    void GenerateRoadsOnly();

    /** 仅生成区域划分 */
    UFUNCTION(BlueprintCallable, Category = "City Generation")
    void GenerateDistrictsOnly();

    /** 仅生成建筑 */
    UFUNCTION(BlueprintCallable, Category = "City Generation")
    void GenerateBuildingsOnly();

    /** 清除所有生成内容 */
    UFUNCTION(BlueprintCallable, Category = "City Generation")
    void ClearAll();

    /** 获取生成参数 */
    UFUNCTION(BlueprintCallable, Category = "City Generation")
    FCityGenerationParameters GetParameters() const { return GenerationParams; }

    /** 获取生成统计 */
    UFUNCTION(BlueprintCallable, Category = "City Generation")
    FString GetGenerationReport() const;

    /** 城市生成参数 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City Generation")
    FCityGenerationParameters GenerationParams;

    /** 是否在BeginPlay时自动生成 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City Generation")
    bool bAutoGenerateOnPlay = true;

    /** 生成进度事件 */
    UPROPERTY(BlueprintAssignable, Category = "City Generation")
    FOnCityGenerationProgress OnGenerationProgress;

    /** 生成完成事件 */
    UPROPERTY(BlueprintAssignable, Category = "City Generation")
    FOnCityGenerationComplete OnGenerationComplete;

protected:
    virtual void BeginPlay() override;

    /** 使用程序化网格渲染道路 */
    void RenderRoads();

    /** 使用程序化网格渲染建筑 */
    void RenderBuildings();

    /** 道路网络生成器 */
    UPROPERTY()
    URoadNetworkGenerator* RoadGenerator;

    /** 区域划分器 */
    UPROPERTY()
    UDistrictPartitioner* DistrictPartitioner;

    /** 建筑生成器 */
    UPROPERTY()
    UBuildingGenerator* BuildingGenerator;

    /** 道路网格组件 */
    UPROPERTY()
    class UProceduralMeshComponent* RoadMeshComponent;

    /** 建筑网格组件 */
    UPROPERTY()
    class UProceduralMeshComponent* BuildingMeshComponent;

    /** 道具网格组件 */
    UPROPERTY()
    class UProceduralMeshComponent* PropsMeshComponent;

private:
    /** 创建程序化建筑网格 */
    void GenerateBuildingMesh(const struct FBuildingInstance& Instance, 
                              const struct FBuildingVariant& Variant,
                              TArray<FVector>& OutVertices,
                              TArray<int32>& OutTriangles,
                              TArray<FVector>& OutNormals,
                              TArray<FVector2D>& OutUVs);

    /** 创建道路网格 */
    void GenerateRoadMesh(const struct FRoadSegment& Road,
                         TArray<FVector>& OutVertices,
                         TArray<int32>& OutTriangles,
                         TArray<FVector>& OutNormals);

    /** 创建十字路口网格 */
    void GenerateIntersectionMesh(const FVector2D& Location, float Width,
                                  TArray<FVector>& OutVertices,
                                  TArray<int32>& OutTriangles,
                                  TArray<FVector>& OutNormals);

    /** 创建简单建筑box网格 */
    void CreateBoxMesh(const FVector& Location, const FVector& Size,
                      TArray<FVector>& OutVertices,
                      TArray<int32>& OutTriangles,
                      TArray<FVector>& OutNormals,
                      TArray<FVector2D>& OutUVs);
};
