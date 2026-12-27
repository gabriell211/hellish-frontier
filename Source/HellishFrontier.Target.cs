using UnrealBuildTool;

public class HellishFrontierTarget : TargetRules
{
    public HellishFrontierTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("HellishFrontier");
    }
}
