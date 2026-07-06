// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "MatterBatchGeneratorUtility.generated.h"

// Forward declarations
enum class EMatterPresetType : uint8;
class UMatterDefinition;

/**
 * Utility class for batch generating Matter assets
 * Handles synchronous generation of Core → Transformation → Refinery pipeline
 */
UCLASS()
class MATTEREDITORUI_API UMatterBatchGeneratorUtility : public UObject
{
	GENERATED_BODY()

public:
	/**
	 * Generate complete 3-tier pipeline for selected materials
	 * For each material: Core (MD) → Transformation (MDT) → Refinery (MDR)
	 * 
	 * @param SelectedMaterials Set of material names (e.g., "Iron", "Oak", "Granite")
	 */
	static void GenerateAllTiers(const TSet<FName>& SelectedMaterials);

	/**
	 * Generate only Core assets for selected materials
	 * 
	 * @param SelectedMaterials Set of material names (e.g., "Iron", "Oak", "Granite")
	 */
	static void GenerateCoreOnly(const TSet<FName>& SelectedMaterials);

private:
	/**
	 * Ensure required editor modules are loaded
	 * Loads MatterTransformationEditor and MatterRefineryEditor if not already loaded
	 */
	static void EnsureModulesLoaded();

	/**
	 * Convert material name (FName) to EMatterPresetType enum
	 * 
	 * @param MaterialName Name like "Iron", "Oak", "Granite"
	 * @param OutPresetType Output preset type if found
	 * @return True if conversion successful
	 */
	static bool NameToPresetType(const FName& MaterialName, EMatterPresetType& OutPresetType);

	/**
	 * Create a Core (MD) asset for given material
	 * 
	 * @param PresetType Material preset type
	 * @return Created asset or nullptr on failure
	 */
	static UMatterDefinition* CreateCoreAsset(EMatterPresetType PresetType);

	/**
	 * Create a Transformation (MDT) asset from Core definition
	 * 
	 * @param CoreDef Source core definition
	 * @return Created transformation asset or nullptr on failure
	 */
	static UMatterDefinition* CreateTransformationAsset(UMatterDefinition* CoreDef);

	/**
	 * Create a Refinery (MDR) asset from Transformation definition
	 * 
	 * @param TransformDef Source transformation definition
	 * @return Created refinery asset or nullptr on failure
	 */
	static UMatterDefinition* CreateRefineryAsset(UMatterDefinition* TransformDef);
};
