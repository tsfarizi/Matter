// Copyright Teuku. All Rights Reserved.

using UnrealBuildTool;

public class MatterTransformation : ModuleRules
{
	public MatterTransformation(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		
		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"MatterCore",
				"MatterVisual",
				"MatterEvents",
			"MassCore",
			"MassEntity",
			"MassCommon",
				"GameplayTags"
			}
		);
	}
}