// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class LittleGlow : ModuleRules
{
	public LittleGlow(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput" });

		PrivateDependencyModuleNames.AddRange(new string[] { "MoviePlayer", "RenderCore", "AnimGraphRuntime", "UMG", "Slate", "SlateCore", "Water" });
	}
}
