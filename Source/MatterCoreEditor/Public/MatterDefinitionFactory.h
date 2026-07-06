// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Factories/Factory.h"
#include "MatterDefinitionData.h"
#include "MatterPresets.h"
#include "MatterDefinitionFactory.generated.h"

// Forward declarations
class UMatterDefinition;
class UMatterCoreExtension;

/**
 * EMatterPresetType
 * Enum for selecting material preset when creating new MatterDefinition
 */
UENUM(BlueprintType)
enum class EMatterPresetType : uint8
{
	// Metals
	Iron		UMETA(DisplayName = "Iron"),
	Steel		UMETA(DisplayName = "Steel"),
	Bronze		UMETA(DisplayName = "Bronze"),
	Silver		UMETA(DisplayName = "Silver"),
	Gold		UMETA(DisplayName = "Gold"),
	Platinum	UMETA(DisplayName = "Platinum"),
	
	// Woods
	Oak			UMETA(DisplayName = "Oak"),
	Ash			UMETA(DisplayName = "Ash"),
	Yew			UMETA(DisplayName = "Yew"),
	Ebony		UMETA(DisplayName = "Ebony"),
	Teak		UMETA(DisplayName = "Teak"),
	Cadamba		UMETA(DisplayName = "Cadamba"),
	
	// Stones
	Granite		UMETA(DisplayName = "Granite"),
	Marble		UMETA(DisplayName = "Marble"),
	Obsidian	UMETA(DisplayName = "Obsidian"),
	
	// Custom (no preset, empty)
	Custom		UMETA(DisplayName = "Custom Material")
};

/**
 * Generation Mode for Matter Core
 */
UENUM(BlueprintType)
enum class EMatterCoreGenerationMode : uint8
{
	/** Create a single asset manually (or from selected preset) */
	Manual				UMETA(DisplayName = "Manual / Single Definition"),
	
	/** Generate all Core forms only (Raw: Ore/Log/Stone) */
	BatchCoreOnly		UMETA(DisplayName = "Batch Generate Core Assets Only (Raw Forms)"),
	
	/** Generate complete pipeline: Core + Transformation + Refinery (All 3 Tiers) */
	GenerateAllTiers	UMETA(DisplayName = "Generate All Tiers (Complete Pipeline)")
};

/**
 * UMatterDefinitionFactory
 * Factory class untuk membuat MatterDefinition Data Assets via Content Browser.
 */
UCLASS(HideCategories=Object)
class MATTERCOREEDITOR_API UMatterDefinitionFactory : public UFactory
{
	GENERATED_BODY()

public:
	UMatterDefinitionFactory();

	//=========================================================================
	// FACTORY CONFIGURATION
	//=========================================================================

	/** Generation mode selection */
	UPROPERTY(EditAnywhere, Category = "Matter Definition")
	EMatterCoreGenerationMode GenerationMode = EMatterCoreGenerationMode::GenerateAllTiers;

	/** If true, automatically generates the next tier asset (e.g., Ore -> Nugget) */
	UPROPERTY(EditAnywhere, Category = "Matter Definition|Manual", meta = (EditCondition = "GenerationMode == EMatterCoreGenerationMode::Manual"))
	bool bGenerateNextStage = false;

	/** Select the Material Tag (Must be under Material category) */
	UPROPERTY(EditAnywhere, Category = "Matter Definition|Manual", meta = (EditCondition = "GenerationMode == EMatterCoreGenerationMode::Manual", Categories="Material"))
	FGameplayTag ManualTagSelect;

	/** Preset type untuk material baru (Only used if Manual) */
	UPROPERTY(EditAnywhere, Category = "Matter Definition|Manual", meta = (EditCondition = "GenerationMode == EMatterCoreGenerationMode::Manual"))
	EMatterPresetType PresetType = EMatterPresetType::Iron;

	/** Selected presets for batch generation (populated by UI) */
	TSet<FName> SelectedPresets;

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

	virtual bool ConfigureProperties() override;
	virtual uint32 GetMenuCategories() const override;
	virtual FText GetDisplayName() const override;
	virtual FString GetDefaultNewAssetName() const override;

	//=========================================================================
	// PRESET DATA HELPERS (Static)
	//=========================================================================

	/** Get preset data by type (base material without form) */
	static FMatterDefinitionData GetPresetData(EMatterPresetType InPresetType);

	/** Get all available material presets (base materials only) */
	UFUNCTION(BlueprintCallable, Category = "MatterCore|Presets")
	static TArray<FMatterDefinitionData> GetAllPresets();

	/** Get all presets with form permutations (Material × Form) */
	static TArray<FMatterDefinitionData> GetAllPresetsWithForms();

	/** Create preset data with specific form */
	static FMatterDefinitionData CreateMaterialDataWithForm(EMatterPresetType InPresetType, const FName& FormName);

private:
	/** Apply preset data to MatterCoreExtension */
	static void ApplyPresetToExtension(
		UMatterCoreExtension* Extension,
		const FMatterDefinitionData& PresetData);

	/** Create data for different material types */
	static FMatterDefinitionData CreateMaterialData(
		FName Name, const FGameplayTag& Tag,
		float Mass, float Volume,
		float BaseDurability, float BasePrice,
		const FGameplayTag& RarityTag);
		
public:
	// Delegate called when a new Matter Definition is created manually
	// Params: NewAsset, bGenerateNextTier
	DECLARE_MULTICAST_DELEGATE_TwoParams(FOnMatterDefinitionCreated, UMatterDefinition*, bool);
	static FOnMatterDefinitionCreated OnMatterDefinitionCreated;

	// Delegate for configuring the factory via UI (injected by UI module)
	// Returns: True if configuration was successful (OK clicked), False otherwise
	DECLARE_DELEGATE_RetVal_OneParam(bool, FOnConfigureFactory, UMatterDefinitionFactory*);
	static FOnConfigureFactory OnConfigureFactory;
};
