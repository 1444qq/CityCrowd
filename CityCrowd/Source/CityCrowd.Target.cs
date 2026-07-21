using UnrealBuildTool;

public class CityCrowdTarget : TargetRules
{
    public CityCrowdTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
        ExtraModuleNames.AddRange(new string[] { "CityCrowd", "CityGenerator", "CrowdSystem" });
    }
}
