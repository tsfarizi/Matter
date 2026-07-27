// Copyright Teuku. All Rights Reserved.

using UnrealBuildTool;

public class MatterEvents : ModuleRules
{
	public MatterEvents(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"MassEntity",
				"GameplayTags",
				"MatterCore"  // For FRefinedSpec type
			}
		);
	}
}
