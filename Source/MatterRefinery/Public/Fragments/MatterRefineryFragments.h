// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MassEntityTypes.h"
#include "GameplayTagContainer.h" 
#include "MatterRefineryFragments.generated.h"

class UMatterRefineryExtension;

//=============================================================================
// UNIQUE FRAGMENTS
// Per-entity mutable state data for refinery processing.
//=============================================================================

/**
 * FMatterProcessingInputFragment
 * Transient input data for active processing interactions.
 * Represents the external force/tool currently acting on the material.
 */
USTRUCT()
struct MATTERREFINERY_API FMatterProcessingInputFragment : public FMassFragment
{
	GENERATED_BODY()

	/**
	 * Intensity of the processing (0.0 - 1.0+).
	 * Determines how fast ProcessingAlpha increases per second.
	 */
	UPROPERTY()
	float ProcessingPower = 1.0f;

	/**
	 * Ability to mitigate stability loss during processing.
	 * Higher values reduce the amount of Stability lost per tick.
	 */
	UPROPERTY()
	float StabilityPreservation = 0.0f;

	/**
	 * Tag identifying the type of tool/process being applied.
	 * Used to validate if the tool matches the required process (e.g., Hammer vs Heater).
	 */
	UPROPERTY()
	FGameplayTag ToolTypeTag;
};

/**
 * FMatterRefineryFragment
 * Stores dynamic processing state for an individual entity.
 * Contains stability and processing progress that change during refinement.
 */
USTRUCT()
struct MATTERREFINERY_API FMatterRefineryFragment : public FMassFragment
{
	GENERATED_BODY()

	/**
	 * Material resistance to processing stress (0.0 - 1.0).
	 * This value interacts with temperature, pressure, or processing energy.
	 * Initialized to 1.0 (maximum stability) by default.
	 */
	UPROPERTY()
	float Stability = 1.0f;

	/**
	 * Refinement progress or shape change (0.0 - 1.0).
	 * 0.0 = unprocessed, 1.0 = processing complete.
	 */
	UPROPERTY()
	float ProcessingAlpha = 0.0f;

	// -------------------------------------------------------------------------
	// Accessors
	// -------------------------------------------------------------------------

	/** Returns true if material stability is below the given threshold */
	FORCEINLINE bool IsUnstable(float Threshold) const { return Stability < Threshold; }

	/** Returns true if processing has completed */
	FORCEINLINE bool IsProcessingComplete() const { return ProcessingAlpha >= 1.0f; }

	/** Returns the remaining stability as a percentage */
	FORCEINLINE float GetStabilityPercent() const { return FMath::Clamp(Stability, 0.0f, 1.0f); }

	/** Reduces stability by the specified amount. Returns actual reduction applied. */
	FORCEINLINE float ReduceStability(float Amount)
	{
		const float OldStability = Stability;
		Stability = FMath::Max(0.0f, Stability - Amount);
		return OldStability - Stability;
	}

	/** Advances processing progress by the specified amount. Returns actual progress applied. */
	FORCEINLINE float AdvanceProcessing(float Amount)
	{
		const float OldAlpha = ProcessingAlpha;
		ProcessingAlpha = FMath::Min(1.0f, ProcessingAlpha + Amount);
		return ProcessingAlpha - OldAlpha;
	}
};

//=============================================================================
// SHARED FRAGMENTS
// Immutable data shared across all entities of the same refinery configuration.
//=============================================================================

/**
 * FMatterRefinerySharedFragment
 * Stores global data for refinery materials of the same type.
 * Reduces memory footprint by sharing common properties.
 */
USTRUCT()
struct MATTERREFINERY_API FMatterRefinerySharedFragment : public FMassSharedFragment
{
	GENERATED_BODY()

	/**
	 * Economic value multiplier based on RefinementTier.
	 * Higher tier refinements yield higher economic value.
	 */
	UPROPERTY()
	float EconomicValueMultiplier = 1.0f;

	/**
	 * Cached reference to the extension for processor access.
	 * Allows processors to query static properties without asset lookup.
	 */
	UPROPERTY()
	TObjectPtr<const UMatterRefineryExtension> RefineryExtension = nullptr;

	// -------------------------------------------------------------------------
	// Accessors
	// -------------------------------------------------------------------------

	/** Returns true if the extension reference is valid */
	FORCEINLINE bool IsValid() const { return RefineryExtension != nullptr; }

	/** Returns the referenced RefineryExtension */
	FORCEINLINE const UMatterRefineryExtension* GetExtension() const { return RefineryExtension; }

	/** Applies the economic multiplier to a base value */
	FORCEINLINE float ApplyEconomicMultiplier(float BaseValue) const { return BaseValue * EconomicValueMultiplier; }
};

//=============================================================================
// MASS TAGS
// Zero-size markers for filtering entities in queries and processors.
//=============================================================================

/**
 * FMatterRefineryProcessingTag
 * Marks an entity that is currently undergoing refinery processing.
 * Used to filter entities being actively processed.
 */
USTRUCT()
struct MATTERREFINERY_API FMatterRefineryProcessingTag : public FMassTag
{
	GENERATED_BODY()
};

/**
 * FMatterRefineryCompleteTag
 * Marks an entity whose processing has been completed.
 * Automatically added by processors when ProcessingAlpha >= 1.0.
 */
USTRUCT()
struct MATTERREFINERY_API FMatterRefineryCompleteTag : public FMassTag
{
	GENERATED_BODY()
};

/**
 * FMatterRefinableTag
 * Marks an entity that can be processed by refinery processors.
 * This is a generic marker - actual filtering by FormTag or RefinementTier
 * should be done via data in FMatterRefinerySharedFragment (data-driven approach).
 */
USTRUCT()
struct MATTERREFINERY_API FMatterRefinableTag : public FMassTag
{
	GENERATED_BODY()
};

// NOTE: FRefinedSpec and FMatterRefinedSpecFragment have been moved to
// MatterCore/Public/Fragments/RefinedSpecFragments.h to avoid circular
// dependencies between MatterEvents and MatterRefinery.
