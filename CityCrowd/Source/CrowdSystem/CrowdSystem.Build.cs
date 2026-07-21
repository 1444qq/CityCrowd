using UnrealBuildTool;

public class CrowdSystem : ModuleRules
{
    public CrowdSystem(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "AIModule",
            "NavigationSystem",
            "GameplayTasks",
            "MassEntity",
            "MassAI",
            "MassGameplay",
            "MassCrowd",
            "MassNavigation",
            "MassCommon",
            "MassMovement",
            "MassRepresentation",
            "MassLOD",
            "MassActors",
            "MassSpawner",
            "StateTreeModule",
            "GameplayStateTreeModule",
            "StructUtils",
            "ZoneGraph",
            "SmartObjectsModule",
            "GameplayBehaviorsModule",
            "AnimToTexture",
            "CityGenerator"
        });

        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "Slate",
            "SlateCore"
        });
    }
}
