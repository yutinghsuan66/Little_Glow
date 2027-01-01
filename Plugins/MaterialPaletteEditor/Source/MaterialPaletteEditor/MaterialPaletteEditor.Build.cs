using UnrealBuildTool;

public class MaterialPaletteEditor : ModuleRules
{
    public MaterialPaletteEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.NoPCHs;
        PrivateDependencyModuleNames.AddRange(new string[] {
            "Core", "CoreUObject", "Engine", "UnrealEd", "AssetRegistry",
            "Slate", "SlateCore", "InputCore", "ToolMenus", "MaterialEditor",
            "MeshDescription", "StaticMeshDescription", "RenderCore", "RHI",
            "AppFramework", "ContentBrowser"
        });
    }
}
