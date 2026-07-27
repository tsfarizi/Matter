// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MassEntityTypes.h"
#include "Mass/EntityHandle.h"  // For FMassEntityHandle (UE 5.8 path)
#include "GameplayTagContainer.h"
#include "CompositionFragments.generated.h"

/**
 * FCompositionSlot
 * 
 * Represents one slot in a composition (e.g., blade slot, hilt slot, gem slot).
 * Generic - not tied to any specific game type.
 */
USTRUCT(BlueprintType)
struct MATTERCOMPOSITION_API FCompositionSlot
{
	GENERATED_BODY()

	/**
	 * Role this slot requires (e.g., "Role.Blade", "Role.Hilt", "Role.Handle").
	 * The game-specific layer defines what roles exist.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Composition|Slot")
	FGameplayTag RequiredRole;

	/** Entity assigned to this slot */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Composition|Slot")
	FMassEntityHandle AssignedPart;

	/** Whether this slot must be filled for valid composition */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Composition|Slot")
	bool bIsRequired = true;
};

/**
 * FCompositionFragment
 * 
 * Generic composition state for any assembled entity.
 * Not tied to weapons, armor, or any specific game type.
 */
USTRUCT(BlueprintType)
struct MATTERCOMPOSITION_API FCompositionFragment : public FMassFragment
{
	GENERATED_BODY()

	/** Slots in this composition (blade, hilt, gem, etc.) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Composition")
	TArray<FCompositionSlot> Slots;

	/** What this composition is intended to become */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Composition")
	FGameplayTag IntendedFormTag;

	/**
	 * Calculated statistics (written by game-specific processor).
	 * Key = stat name (FGameplayTag), Value = stat value (float).
	 * 
	 * Examples:
	 *   {Stat.Damage: 50.0, Stat.Durability: 100.0}
	 *   {Stat.Armor: 30.0, Stat.Weight: 15.0}
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Composition")
	TMap<FGameplayTag, float> CalculatedStats;

	/** Whether this composition passed all validation rules */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Composition")
	bool bIsValid = false;

	/** Reason for invalidity (if bIsValid == false) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Composition")
	FName InvalidReason;
};

/**
 * FCompositionTag
 * 
 * Zero-size marker for entities that are compositions.
 */
USTRUCT(BlueprintType)
struct MATTERCOMPOSITION_API FCompositionTag : public FMassTag
{
	GENERATED_BODY()
};

// Opt out of trivially-copyable check because FCompositionFragment contains TArray and TMap.
template<>
struct TMassFragmentTraits<FCompositionFragment> final
{
	enum
	{
		AuthorAcceptsItsNotTriviallyCopyable = true
	};
};
