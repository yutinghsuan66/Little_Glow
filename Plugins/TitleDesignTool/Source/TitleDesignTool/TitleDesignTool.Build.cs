using UnrealBuildTool;

public class TitleDesignTool : ModuleRules
{
    public TitleDesignTool(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "UMG", "UMGEditor", "UnrealEd", "Slate", "SlateCore", "MovieScene", "MovieSceneTracks", "BlueprintGraph", "AnimGraph", "AnimGraphRuntime" });
    }
}
