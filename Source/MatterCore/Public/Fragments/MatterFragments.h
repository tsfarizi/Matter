// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MassEntityTypes.h"
#include "PrimalTypes.h"
#include "MatterFragments.generated.h"

class UMatterDefinition;

//=============================================================================
// SHARED FRAGMENTS
// Immutable data shared across all entities of the same material type.
// Reduces memory footprint by storing common properties once.
//=============================================================================

/**
 * FMatterSharedFragment
 * References the MatterDefinition Data Asset that defines this material type.
 * All entities of the same material (e.g., all "Iron" items) share this fragment.
 */
USTRUCT()
struct MATTERCORE_API FMatterSharedFragment : public FMassSharedFragment
{
	GENERATED_BODY()

	/** Reference to the MatterDefinition Data Asset */
	UPROPERTY()
	TObjectPtr<const UMatterDefinition> MatterDefinition = nullptr;

	/** Returns true if the definition reference is valid */
	FORCEINLINE bool IsValid() const { return MatterDefinition != nullptr; }
	
	/** Returns the referenced MatterDefinition */
	FORCEINLINE const UMatterDefinition* GetDefinition() const { return MatterDefinition; }
};

//=============================================================================
// UNIQUE FRAGMENTS
// Per-entity mutable state data. Each entity has its own instance.
//=============================================================================

/**
 * FMatterPhysicalFragment
 * Stores mutable physical properties for an individual entity.
 * Contains mass, volume, and material identification that can change at runtime.
 */
USTRUCT()
struct MATTERCORE_API FMatterPhysicalFragment : public FMassFragment
{
	GENERATED_BODY()

	/** Current physical state (mass, volume, material) */
	UPROPERTY()
	FPhysicalInfo PhysicalState;

	// -------------------------------------------------------------------------
	// Mass & Volume Accessors
	// -------------------------------------------------------------------------
	
	FORCEINLINE float GetMass() const { return PhysicalState.Mass; }
	FORCEINLINE float GetVolume() const { return PhysicalState.Volume; }
	
	FORCEINLINE void SetMass(float NewMass) { PhysicalState.Mass = NewMass; }
	FORCEINLINE void SetVolume(float NewVolume) { PhysicalState.Volume = NewVolume; }
	
	// -------------------------------------------------------------------------
	// Material Query Helpers
	// -------------------------------------------------------------------------
	
	/** Returns true if this entity's material matches the specified tag */
	FORCEINLINE bool IsMaterial(const FGameplayTag& Tag) const { return PhysicalState.IsMaterial(Tag); }
	
	/** Returns true if this entity belongs to the specified material category */
	FORCEINLINE bool IsMaterialCategory(const FGameplayTag& CategoryTag) const { return PhysicalState.IsMaterialCategory(CategoryTag); }
};

/**
 * FMatterStatFragment
 * Stores dynamic quality and durability state for an individual entity.
 * Tracks degradation over time and quality-based value multipliers.
 */
USTRUCT()
struct MATTERCORE_API FMatterStatFragment : public FMassFragment
{
	GENERATED_BODY()

	/** Durability as a consumable resource pool (current/maximum) */
	UPROPERTY()
	FResourcePool Durability;

	/** Quality state affecting value and effectiveness (alpha, multiplier, rarity) */
	UPROPERTY()
	FQualityState Quality;

	// -------------------------------------------------------------------------
	// Durability Accessors
	// -------------------------------------------------------------------------
	
	/** Returns current durability as a percentage (0.0 to 1.0) */
	FORCEINLINE float GetDurabilityPercent() const { return Durability.GetPercentage(); }
	
	/** Returns true if durability has reached zero */
	FORCEINLINE bool IsBroken() const { return Durability.IsDepleted(); }
	
	/** Reduces durability by the specified amount. Returns actual damage applied. */
	FORCEINLINE float TakeDamage(float Amount) { return Durability.Consume(Amount); }
	
	/** Restores durability by the specified amount. Returns actual repair applied. */
	FORCEINLINE float Repair(float Amount) { return Durability.Restore(Amount); }
	
	// -------------------------------------------------------------------------
	// Quality Accessors
	// -------------------------------------------------------------------------
	
	/** Returns the quality alpha value (0.0 = lowest, 1.0 = highest) */
	FORCEINLINE float GetQualityAlpha() const { return Quality.Alpha; }
	
	/** Sets the quality alpha value, clamped to valid range */
	FORCEINLINE void SetQualityAlpha(float NewAlpha) { Quality.Alpha = FMath::Clamp(NewAlpha, 0.0f, 1.0f); }
	
	/** Returns the effective quality multiplier based on alpha and base multiplier */
	FORCEINLINE float GetEffectiveMultiplier() const { return Quality.GetEffectiveMultiplier(); }
	
	/** Applies the quality multiplier to a base value and returns the result */
	FORCEINLINE float ApplyQuality(float BaseValue) const { return Quality.ApplyTo(BaseValue); }
};

//=============================================================================
// MASS TAGS
// Zero-size markers for filtering entities in queries and processors.
//=============================================================================

/**
 * FMatterItemTag
 * Marks an entity as a simulated item within the MatterSystem.
 * Used to filter which entities are processed by matter-related processors.
 */
USTRUCT()
struct MATTERCORE_API FMatterItemTag : public FMassTag
{
	GENERATED_BODY()
};

/**
 * FMatterBrokenTag
 * Marks an entity whose durability has been fully depleted.
 * Automatically added by processors when Durability <= 0.
 */
USTRUCT()
struct MATTERCORE_API FMatterBrokenTag : public FMassTag
{
	GENERATED_BODY()
};

/**
 * FMatterProcessedTag
 * Marks an entity that has already been processed in the current frame.
 * Used to prevent double-processing in multi-pass scenarios.
 */
USTRUCT()
struct MATTERCORE_API FMatterProcessedTag : public FMassTag
{
	GENERATED_BODY()
};
