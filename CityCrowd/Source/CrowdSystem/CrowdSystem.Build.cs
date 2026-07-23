using UnrealBuildTool;

public class CrowdSystem : ModuleRules
{
    public CrowdSystem(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        // 仅声明当前模块实际直接使用的引擎模块。
        // MassAI/MassCrowd/MassNavigation 仍由 .uproject 启用，供编辑器资产和后续 Trait 配置使用。
        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "AIModule",
            "NavigationSystem",
            "GameplayTasks",
            "MassEntity",
            "MassCommon",
            "CityGenerator"
        });

        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "Slate",
            "SlateCore"
        });
    }
}
