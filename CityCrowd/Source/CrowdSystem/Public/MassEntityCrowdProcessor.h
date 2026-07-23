#pragma once

#include "CoreMinimal.h"
#include "MassEntityQuery.h"
#include "MassProcessor.h"
#include "MassEntityCrowdProcessor.generated.h"

/**
 * CityCrowd 的 Mass 实体数据碎片。
 *
 * 该碎片不依赖实验性 MassCrowd 内部类型，因而可稳定用于 UE 5.8。
 * 在编辑器中把它加入 Mass Entity Config 后，处理器会自动参与实体更新。
 */
USTRUCT()
struct CROWDSYSTEM_API FMassCityCrowdFragment : public FMassFragment
{
    GENERATED_BODY()

    /** 行人期望移动速度（cm/s） */
    float DesiredSpeed = 140.0f;

    /** 角色职业索引，由日程系统解释 */
    uint8 Profession = 0;

    /** 当前活动状态，由日程系统解释 */
    uint8 ActivityState = 0;

    /** 是否参与本帧模拟 */
    bool bIsActive = true;

    /** 用于分帧更新的累计时间 */
    float SimulationTime = 0.0f;
};

/**
 * 基础 Mass 人群处理器。
 *
 * 使用公开稳定的 MassEntity 接口处理 FMassCityCrowdFragment；不触碰
 * MassCrowd 插件的内部模板 API。这样既保留 Mass ECS 架构，也避免不同
 * UE 小版本中实验性模板构建 API 的编译断裂。
 */
UCLASS()
class CROWDSYSTEM_API UMassEntityCrowdProcessor : public UMassProcessor
{
    GENERATED_BODY()

public:
    UMassEntityCrowdProcessor();

protected:
    virtual void ConfigureQueries() override;
    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
    FMassEntityQuery EntityQuery;
};
