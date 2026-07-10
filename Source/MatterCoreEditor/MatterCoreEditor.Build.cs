// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class MatterCoreEditor : ModuleRules
{
	public MatterCoreEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"MatterCore",
			"PrimalTypes",
			"GameplayTags",
			"UnrealEd",
			"AssetTools",
			"EditorSubsystem"  // UEditorSubsystem base class
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate",
			"SlateCore",
			// Pipeline invokes the runtime extension rules for tier derivation.
			"MatterTransformation",
			"MatterRefinery"
			// MatterVisual and MaterialEditor are no longer dependencies:
			// the pipeline no longer auto-generates UMaterialInstanceConstant
			// assets and no longer reads UMatterVisualDeveloperSettings
			// (BaseMaterial was removed in favor of designer-assigned
			// per-extension MaterialInstance soft refs).
		});
	}
}
