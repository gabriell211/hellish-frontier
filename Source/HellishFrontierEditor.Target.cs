using UnrealBuildTool;

public class HellishFrontierEditorTarget : TargetRules
{
    public HellishFrontierEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("HellishFrontier");
        ExtraModuleNames.Add("SerraEditor");
    }
}
