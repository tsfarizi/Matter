// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MatterExtension.h"
#include "GameplayTagContainer.h"
#include "Fragments/RefinedSpecFragments.h"  // For FRefinedSpec (in MatterCore)
#include "MatterRefineryExtension.generated.h"

class UMatterDefinition;

/**
 * FMatterRefiningYield
 * Per-source-form yield produced by a refinery extension. Designers fill
 * one entry per source form (e.g. "Form.Raw.Ore" -> ore -> ingot at 0.8
 * mass ratio, value 1.5x). The key of the parent Yields TMap identifies
 * which source form triggers this yield.
 */
USTRUCT(BlueprintType)
struct MATTERREFINERY_API FMatterRefiningYield
{
	GENERATED_BODY()

	/** Industrial tier of the produced material (e.g. Refinery.Tier.Ingot). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Refinery",
		meta = (Categories = "Refinery.Tier"))
	FGameplayTag RefinementTier;

	/** Form name of the produced material (e.g. "Ingot", "Plank"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Refinery")
	FName ProducedFormName;

	/** Mass conversion ratio (output mass = input mass * ConversionRatio). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Refinery",
		meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ConversionRatio = 0.8f;

	/** Economic value multiplier (output price = input price * ValueMultiplier). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Refinery",
		meta = (ClampMin = "0.0"))
	float ValueMultiplier = 1.0f;
};

/**
 * UMatterRefineryExtension
 * Extension module for material processing and refinement.
 *
 * This extension handles:
 * - FMatterRefineryFragment: Dynamic processing state (Stability, ProcessingAlpha)
 * - FMatterRefinerySharedFragment: Shared economic multipliers
 * - FormTag as Mass Tag: For economic processor filtering
 *
 * Properties are focused on physical processing aspects without magical elements.
 */
UCLASS(meta = (DisplayName = "Refinery Extension"))
class MATTERREFINERY_API UMatterRefineryExtension : public UMatterExtension
{
	GENERATED_BODY()

public:
	// -------------------------------------------------------------------------
	// Refinement Classification
	// -------------------------------------------------------------------------

	/**
	 * Industrial tier of processed material.
	 * Defines the processing tier (e.g., Refinery.Tier.Ore, Refinery.Tier.Ingot)
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Refinery|Classification",
		meta = (Categories = "Refinery.Tier"))
	FGameplayTag RefinementTier;

	/**
	 * Physical form of the material.
	 * Defines the physical form (e.g., Refinery.Form.Plank, Refinery.Form.Ingot, Refinery.Form.Bar)
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Refinery|Classification",
		meta = (Categories = "Refinery.Form"))
	FGameplayTag FormTag;

	// -------------------------------------------------------------------------
	// Processing Parameters
	// -------------------------------------------------------------------------

	/**
	 * Material stability threshold against processing stress.
	 * Materials below this stability threshold may fail or produce lower quality output.
	 * Range: 0.0 (no threshold) to 1.0 (maximum threshold)
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Refinery|Processing",
		meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	float StabilityThreshold = 0.5f;

	/**
	 * Natural stability loss rate per second during processing.
	 * Determines how vulnerable the material is to degradation when being worked on.
	 * Default: 0.1 (10% loss per second at full intensity without preservation).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Refinery|Processing",
		meta = (ClampMin = "0.0", UIMin = "0.0"))
	float BaseStabilityLoss = 0.1f;

	/**
	 * Output efficiency ratio (Input Mass vs Output Mass).
	 * 1.0 = 100% efficiency (no loss), 0.5 = 50% efficiency (half output).
	 * Range: 0.0 to 1.0
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Refinery|Processing",
		meta = (ClampMin = "0.0", ClampMax = "1.0", UIMin = "0.0", UIMax = "1.0"))
	float ConversionRatio = 0.8f;

	// -------------------------------------------------------------------------
	// Economic Properties
	// -------------------------------------------------------------------------

	/**
	 * Economic value multiplier based on refinement tier.
	 * Higher tiers typically command higher economic value.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Refinery|Economy",
		meta = (ClampMin = "0.1", UIMin = "0.1"))
	float TierValueMultiplier = 1.0f;

	// -------------------------------------------------------------------------
	// Yields
	// -------------------------------------------------------------------------

	/**
	 * Per-source-form yield table. Keyed by the source material's form tag
	 * (e.g. Form.Raw.Ore), value carries the produced form name and
	 * conversion/value multipliers. Designers can add one entry per
	 * supported source form; the runtime uses this map to look up the
	 * correct yield when refining a specific material.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Refinery|Yields",
		meta = (Categories = "Form"))
	TMap<FGameplayTag, FMatterRefiningYield> Yields;

	// -------------------------------------------------------------------------
	// Output Configuration
	// -------------------------------------------------------------------------

	/**
	 * Output form tag for the refined product.
	 * This is what the spec will contain as OutputFormTag.
	 * 
	 * Examples:
	 *   - Form.Component.Blade (for weapon crafting)
	 *   - Form.Ingredient.PotionBase (for alchemy)
	 *   - Form.Armor.Plate (for armor crafting)
	 *   - Form.Component.Handle (for tool crafting)
	 * 
	 * The game-specific layer reads this and decides what to create.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Refinery|Output")
	FGameplayTag OutputFormTag;

	/**
	 * Optional metadata template for the refined product.
	 * Key-value pairs that will be included in FRefinedSpec::Metadata.
	 * 
	 * Examples:
	 *   {"Sharpness": 0.8, "Flexibility": 0.3}
	 *   {"Purity": 0.95, "Concentration": 0.7}
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Refinery|Output")
	TMap<FName, float> OutputMetadataTemplate;

	/**
	 * Optional soft reference to the material definition produced by this
	 * refinery. Soft ref so a tier asset can reference the next tier's
	 * definition without forcing it to load.
	 * 
	 * DEPRECATED: Use OutputFormTag instead. This property is kept for
	 * backward compatibility and will be removed in a future version.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Refinery|Runtime",
		meta = (DisplayName = "Refined Result (soft ref)", DeprecatedProperty))
	TSoftObjectPtr<UMatterDefinition> RefinedResult;

	// -------------------------------------------------------------------------
	// Runtime Helpers
	// -------------------------------------------------------------------------

	/**
	 * Returns the refinement tier of the first available yield. Tiers
	 * should normally be consistent across the table per material.
	 */
	UFUNCTION(BlueprintCallable, Category = "Refinery")
	FGameplayTag GetRefinementTier() const;

	/**
	 * Returns true if Source can be refined by this extension. Checks that
	 * Source is non-null, has no refinery extension of its own
	 * (idempotency), and that its form tag exists in the Yields map.
	 */
	UFUNCTION(BlueprintCallable, Category = "Refinery")
	bool CanRefine(const UMatterDefinition* Source) const;

	/**
	 * Builds a refined UMatterDefinition from Source. Returns nullptr if
	 * Source cannot be refined. The returned definition is transient;
	 * callers (editor pipeline) decide how to persist it.
	 */
	UFUNCTION(BlueprintCallable, Category = "Refinery")
	UMatterDefinition* CreateRefined(UMatterDefinition* Source) const;

	/**
	 * Builds a FRefinedSpec from the current extension configuration.
	 * Called by MatterRefineryProcessor when processing completes.
	 * 
	 * @param InputMass       Mass of the input material
	 * @param InputVolume     Volume of the input material
	 * @param QualityAlpha    Quality alpha of the input material (0.0-1.0)
	 * @param EfficiencyBonus Efficiency bonus from processing (1.0+)
	 * @return                The refined specification
	 */
	FRefinedSpec BuildRefinedSpec(float InputMass, float InputVolume, 
								   float QualityAlpha, float EfficiencyBonus) const
	{
		FRefinedSpec Spec;
		Spec.OutputFormTag = OutputFormTag;
		Spec.QualityTier = RefinementTier;
		Spec.OutputMass = InputMass * QualityAlpha * ConversionRatio * EfficiencyBonus;
		Spec.OutputVolume = InputVolume * ConversionRatio;
		Spec.ValueMultiplier = TierValueMultiplier;
		Spec.Metadata = OutputMetadataTemplate;
		return Spec;
	}

	// -------------------------------------------------------------------------
	// Extension Interface
	// -------------------------------------------------------------------------

	/** Bakes extension data into the entity template */
	virtual void Bake(FMassEntityTemplateBuildContext& BuildContext) const override;

	virtual FText GetDisplayName() const override
	{
		return FText::FromString(TEXT("Refinery (Processing & Economy)"));
	}
};
