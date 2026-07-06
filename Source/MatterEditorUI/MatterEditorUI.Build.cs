// Copyright Teuku. All Rights Reserved.

using UnrealBuildTool;

public class MatterEditorUI : ModuleRules
{
	public MatterEditorUI(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"Slate",
			"SlateCore",
			"UnrealEd",
			"MatterCore", // Access to MatterDefinition classes
			"GameplayTags" // For FGameplayTag
		});

		// Private dependencies - including other editor modules
		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"InputCore",
			"EditorStyle",
			"PropertyEditor",
			"AssetTools",
			"AssetRegistry",
			"MatterTransformation", // Runtime module for MDT data structures
			"MatterCoreEditor", // For UMatterDefinitionFactory (One-way dependency)
			"MatterTransformationEditor", // For CreateIntermediateAsset
			"MatterRefineryEditor" // For CreateRefinedAsset
		});

		// Use include path for ALL editor modules to break circular dependencies
		// MatterCoreEditor -> MatterEditorUI -> (Transformation/Refinery)Editor -> MatterCoreEditor
		PublicIncludePathModuleNames.AddRange(new string[]
		{
			// Dependencies moved to PrivateDependencyModuleNames to ensure linking
		});
	}
}
