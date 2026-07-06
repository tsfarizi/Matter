// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class MatterTransformationEditor : ModuleRules
{
	public MatterTransformationEditor(ReadOnlyTargetRules Target) : base(Target)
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
				"MatterTransformation",
				"PrimalTypes",
				"GameplayTags",
				"UnrealEd",
				"AssetTools"
			}
		);
		
		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"Slate",
				"SlateCore",
				// Private dependency to sibling editor modules to access their headers
				"MatterCoreEditor", 
				"MatterRefineryEditor"
			}
		);
	}
}