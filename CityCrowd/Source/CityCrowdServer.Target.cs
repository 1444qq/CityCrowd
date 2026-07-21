using UnrealBuildTool;

public class CityCrowdServerTarget : TargetRules
{
    public CityCrowdServerTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Server;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
        ExtraModuleNames.AddRange(new string[] { "CityCrowd", "CityGenerator", "CrowdSystem" });
    }
}
