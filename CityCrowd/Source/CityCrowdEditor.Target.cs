using UnrealBuildTool;

public class CityCrowdEditorTarget : TargetRules
{
    public CityCrowdEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
        ExtraModuleNames.AddRange(new string[] { "CityCrowd", "CityGenerator", "CrowdSystem" });
    }
}
