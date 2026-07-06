// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class MatterRefineryEditor : ModuleRules
{
	public MatterRefineryEditor(ReadOnlyTargetRules Target) : base(Target)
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
				"MatterRefinery",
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
				"MatterCoreEditor"
			}
		);
	}
}
