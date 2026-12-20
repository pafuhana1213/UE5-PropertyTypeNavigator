// Copyright 2026 pafuhana1213. All Rights Reserved.

using UnrealBuildTool;

public class PropertyTypeNavigator : ModuleRules
{
	public PropertyTypeNavigator(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"CoreUObject",
				"Engine",
				"InputCore",
				"Slate",
				"SlateCore",
				"PropertyEditor",
				"UnrealEd",
				"ContentBrowser",
				"AssetRegistry",
				"ToolMenus",
				"DeveloperSettings",
			}
		);
	}
}
