// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class MatterRefinery : ModuleRules
{
	public MatterRefinery(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"GameplayTags",
				"MatterCore",
				"MatterEvents",
				"PrimalTypes",
			"MassCore",
			"MassEntity",
			"MassSpawner"
			}
		);
	}
}
