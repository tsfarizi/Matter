// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MassEntityTypes.h"
#include "GameplayTagContainer.h"
#include "RefinedSpecFragments.generated.h"

/**
 * FRefinedSpec
 * 
 * Agnostic specification output from refinery processing.
 * Describes WHAT was produced without knowing HOW it will be used.
 * 
 * The game-specific layer (Blacksmith) reads this spec and decides
 * what to create (weapon, armor, potion, tool, etc.)
 * 
 * Lives in MatterCore to avoid circular dependencies between
 * MatterEvents and MatterRefinery.
 */
USTRUCT(BlueprintType)
struct MATTERCORE_API FRefinedSpec
{
	GENERATED_BODY()

	// -----------------------------------------------------------------
	// Identity (What was produced)
	// -----------------------------------------------------------------
	
	/** Form tag of the produced material (Form.Component.Blade, Form.Ingredient.Potion) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spec|Identity")
	FGameplayTag OutputFormTag;

	/** Quality tier (Refinery.Tier.Standard, Refinery.Tier.Premium) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spec|Identity")
	FGameplayTag QualityTier;

	// -----------------------------------------------------------------
	// Physical Properties (What it looks like physically)
	// -----------------------------------------------------------------
	
	/** Output mass after conversion (InputMass * ConversionRatio * Efficiency) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spec|Physical")
	float OutputMass = 0.0f;

	/** Output volume after conversion */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spec|Physical")
	float OutputVolume = 0.0f;

	// -----------------------------------------------------------------
	// Economic Properties (What it's worth)
	// -----------------------------------------------------------------
	
	/** Economic value multiplier from refinement tier */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spec|Economy")
	float ValueMultiplier = 1.0f;

	// -----------------------------------------------------------------
	// Metadata (Game-specific data, optional)
	// -----------------------------------------------------------------
	
	/**
	 * Extensible metadata for game-specific properties.
	 * Key = property name (FName), Value = property value (float).
	 * 
	 * Examples:
	 *   {"Sharpness": 0.8, "Flexibility": 0.3, "HeatResistance": 0.9}
	 *   {"Purity": 0.95, "Concentration": 0.7}
	 * 
	 * The game-specific layer reads these and applies them to
	 * appropriate game components.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spec|Metadata")
	TMap<FName, float> Metadata;
};

/**
 * FMatterRefinedSpecFragment
 * 
 * Fragment that carries the refined spec on an entity.
 * Added by MatterRefineryProcessor when processing completes.
 * Read by game-specific processors to interpret the result.
 */
USTRUCT()
struct MATTERCORE_API FMatterRefinedSpecFragment : public FMassFragment
{
	GENERATED_BODY()

	/** The refined specification */
	UPROPERTY()
	FRefinedSpec Spec;
};

// Opt out of trivially-copyable check because FRefinedSpec contains TMap.
template<>
struct TMassFragmentTraits<FMatterRefinedSpecFragment> final
{
	enum
	{
		AuthorAcceptsItsNotTriviallyCopyable = true
	};
};
