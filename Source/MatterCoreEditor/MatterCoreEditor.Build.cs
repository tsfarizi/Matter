// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class MatterCoreEditor : ModuleRules
{
	public MatterCoreEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		
		PublicIncludePaths.AddRange(
			new string[] {
			}
		);
			
		PrivateIncludePaths.AddRange(
			new string[] {
			}
		);
		
		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"MatterCore",
				"PrimalTypes",
				"GameplayTags",
				"UnrealEd",
				"AssetTools"
			}
		);
		
		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"CoreUObject",
				"Engine",
				"Slate",
				"SlateCore",
				"UnrealEd",
				"AssetTools",
				"MatterCore",
				"MatterTransformation",
				"MatterRefinery",
				"ContentBrowser",
				"ToolMenus"
				// MatterEditorUI dependency removed to break cycle
			}
		);
	}
}
