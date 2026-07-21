#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NavMeshGenerator.generated.h"

class UNavigationSystemV1;
class ARecastNavMesh;

/** 导航网格生成器 - 为程序化城市自动生成NavMesh */
UCLASS(BlueprintType)
class CROWDSYSTEM_API ANavMeshGenerator : public AActor
{
    GENERATED_BODY()

public:
    ANavMeshGenerator();

    /** 为当前场景生成导航网格 */
    UFUNCTION(BlueprintCallable, Category = "Navigation")
    void GenerateNavMesh();

    /** 重建导航网格 */
    UFUNCTION(BlueprintCallable, Category = "Navigation")
    void RebuildNavMesh();

    /** 检查导航网格是否就绪 */
    UFUNCTION(BlueprintCallable, Category = "Navigation")
    bool IsNavMeshReady() const;

    /** 导航网格代理半径 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation|Agent")
    float AgentRadius = 35.0f;

    /** 导航网格代理高度 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation|Agent")
    float AgentHeight = 180.0f;

    /** 单元格大小 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation|Cell")
    float CellSize = 19.0f;

    /** 单元格高度 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation|Cell")
    float CellHeight = 10.0f;

    /** 行走面最大坡度（度） */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation|Walkable")
    float WalkableSlopeAngle = 45.0f;

    /** 最大爬升高度 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation|Walkable")
    float MaxClimbHeight = 40.0f;

    /** 生成后是否自动绘制导航网格 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Navigation|Debug")
    bool bDrawNavMesh = false;

protected:
    virtual void BeginPlay() override;

private:
    /** 获取导航系统 */
    UNavigationSystemV1* GetNavigationSystem() const;

    /** 是否已生成 */
    bool bNavMeshGenerated = false;
};
