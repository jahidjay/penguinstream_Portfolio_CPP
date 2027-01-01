// Copyright (c) PenguinGraphAligner contributors. MIT License.

using UnrealBuildTool;

public class PenguinGraphAligner : ModuleRules
{
	public PenguinGraphAligner(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"DeveloperSettings"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate",
			"SlateCore",
			"InputCore",
			"UnrealEd",
			"ToolMenus",
			"Kismet",
			"GraphEditor",
			"BlueprintGraph",
			"Settings"
		});
	}
}
