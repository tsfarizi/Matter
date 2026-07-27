// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class MatterComposition : ModuleRules
{
	public MatterComposition(ReadOnlyTargetRules Target) : base(Target)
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
				"MassCommon"
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"Slate",
				"SlateCore"
			}
		);
	}
}
