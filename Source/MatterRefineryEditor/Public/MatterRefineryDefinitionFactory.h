// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Factories/Factory.h"
#include "MatterDefinitionData.h"
#include "MatterPresets.h"
#include "MatterRefineryDefinitionFactory.generated.h"

// Forward declarations
class UMatterDefinition;
class UMatterCoreExtension;
class UMatterRefineryExtension;

/**
 * EMatterRefineryPresetType
 * Enum for selecting refined material preset
 */
UENUM(BlueprintType)
enum class EMatterRefineryPresetType : uint8
{
	// Custom (no preset, empty)
	Custom			UMETA(DisplayName = "Custom Refined Material")
};

/**
 * FMatterRefineryDefinitionData
 * Data struct for refined material definitions
 */
USTRUCT(BlueprintType)
struct MATTERREFINERYEDITOR_API FMatterRefineryDefinitionData
{
	GENERATED_BODY()

	/** Base material data (physics, economy) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Base")
	FMatterDefinitionData BaseData;

	// -------------------------------------------------------------------------
	// Refinery Properties
	// -------------------------------------------------------------------------

	/** Refinement tier (e.g., Refinery.Tier.Ingot) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Refinery")
	FGameplayTag RefinementTier;

	/** Stability threshold for processing */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Refinery")
	float StabilityThreshold = 0.5f;

	/** Conversion ratio (input vs output mass) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Refinery")
	float ConversionRatio = 0.8f;

	/** Economic value multiplier based on tier */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Refinery")
	float TierValueMultiplier = 1.5f;

	/** Returns asset name (e.g., Iron_Ingot) */
	FString GetAssetName() const
	{
		return BaseData.GetAssetName();
	}

	FMatterRefineryDefinitionData() = default;
};

/**
 * Generation Mode for Matter Refinery
 */
UENUM(BlueprintType)
enum class EMatterRefineryGenerationMode : uint8
{
	/** Create a single asset manually */
	Manual					UMETA(DisplayName = "Manual / Single Definition"),
	
	/** Scan existing Intermediate assets and generate corresponding Refinery assets */
	GenerateRefineryAssets	UMETA(DisplayName = "Generate Refinery Assets (Batch)")
};

/**
 * UMatterRefineryDefinitionFactory
 * Factory for creating MatterDefinition assets with RefineryExtension.
 */
UCLASS(HideCategories=Object)
class MATTERREFINERYEDITOR_API UMatterRefineryDefinitionFactory : public UFactory
{
	GENERATED_BODY()

public:
	UMatterRefineryDefinitionFactory();

	//=========================================================================
	// FACTORY CONFIGURATION
	//=========================================================================

	/** Generation mode selection */
	UPROPERTY(EditAnywhere, Category = "Refinery Definition")
	EMatterRefineryGenerationMode GenerationMode = EMatterRefineryGenerationMode::GenerateRefineryAssets;

	/** Preset type for single material creation */
	UPROPERTY(EditAnywhere, Category = "Refinery Definition", meta = (EditCondition = "GenerationMode == EMatterRefineryGenerationMode::Manual"))
	EMatterRefineryPresetType PresetType = EMatterRefineryPresetType::Custom;

	//=========================================================================
	// UFACTORY OVERRIDES
	//=========================================================================

	virtual UObject* FactoryCreateNew(
		UClass* InClass,
		UObject* InParent,
		FName InName,
		EObjectFlags Flags,
		UObject* Context,
		FFeedbackContext* Warn
	) override;

	virtual uint32 GetMenuCategories() const override;
	virtual FText GetDisplayName() const override;
	virtual FString GetDefaultNewAssetName() const override;

	//=========================================================================
	// PRESET DATA HELPERS
	//=========================================================================

	/** Get preset data by type */
	static FMatterRefineryDefinitionData GetPresetData(EMatterRefineryPresetType InPresetType);

	/** Get all refinery presets by scanning existing MatterCore definitions */
	static TArray<FMatterRefineryDefinitionData> GetAllPresets();

	/** 
	 * Helper to create a refined asset (Ingot/Plank) from a source definition (Ore/Log or Nugget/Beam).
	 * Static to allow chaining from Core/Transformation factories.
	 */
	static UMatterDefinition* CreateRefinedAsset(UMatterDefinition* SourceDef, UObject* InParent);

private:
	/** Apply preset data to extensions */
	static void ApplyPresetToExtensions(
		UMatterCoreExtension* CoreExtension,
		UMatterRefineryExtension* RefineryExtension,
		const FMatterRefineryDefinitionData& PresetData);

	/** Generate refined data from a source definition based on its tags */
	static bool CreateRefinedDataFromDefinition(
		const UMatterDefinition* SourceDefinition,
		FMatterRefineryDefinitionData& OutData);
};
