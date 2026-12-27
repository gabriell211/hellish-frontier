using UnrealBuildTool;

public class SerraEditor : ModuleRules
{
    public SerraEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "HellishFrontier", "AssetRegistry", "MeshDescription",
            "StaticMeshDescription", "UnrealEd", "Json", "ImageCore", "ImageWrapper"
        });
    }
}
