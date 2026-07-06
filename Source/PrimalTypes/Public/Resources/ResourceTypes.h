// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "ResourceTypes.generated.h"

/**
 * FResourcePool
 * Represents a consumable resource pool (HP, Mana, Stamina, Durability, etc.).
 * Tracks current and maximum values with helper methods for consumption and restoration.
 */
USTRUCT(BlueprintType)
struct PRIMALTYPES_API FResourcePool
{
	GENERATED_BODY()

	/** Current resource value */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource")
	float Current = 100.0f;

	/** Maximum resource value */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource")
	float Maximum = 100.0f;

	/** Resource type identifier tag (e.g., Resource.Health, Resource.Mana, Resource.Durability) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource", meta = (Categories = "Resource"))
	FGameplayTag ResourceTag;

	// -------------------------------------------------------------------------
	// Constructors
	// -------------------------------------------------------------------------
	
	FResourcePool() = default;

	FResourcePool(float InMaximum, FGameplayTag InResourceTag)
		: Current(InMaximum), Maximum(InMaximum), ResourceTag(InResourceTag)
	{
	}

	FResourcePool(float InCurrent, float InMaximum, FGameplayTag InResourceTag)
		: Current(InCurrent), Maximum(InMaximum), ResourceTag(InResourceTag)
	{
	}

	// -------------------------------------------------------------------------
	// State Queries
	// -------------------------------------------------------------------------

	/** Returns the current fill percentage (0.0 to 1.0) */
	FORCEINLINE float GetPercentage() const
	{
		return Maximum > 0.0f ? FMath::Clamp(Current / Maximum, 0.0f, 1.0f) : 0.0f;
	}

	/** Returns true if resource is fully depleted (Current <= 0) */
	FORCEINLINE bool IsDepleted() const
	{
		return Current <= 0.0f;
	}

	/** Returns true if resource is at maximum (Current >= Maximum) */
	FORCEINLINE bool IsFull() const
	{
		return Current >= Maximum;
	}

	/** Returns true if resource type matches the specified tag */
	FORCEINLINE bool IsResourceType(const FGameplayTag& Tag) const
	{
		return ResourceTag.MatchesTag(Tag);
	}

	// -------------------------------------------------------------------------
	// Resource Modification
	// -------------------------------------------------------------------------

	/** 
	 * Consumes resource by the specified amount.
	 * @param Amount Amount to consume
	 * @return Actual amount consumed (may be less if insufficient)
	 */
	FORCEINLINE float Consume(float Amount)
	{
		const float ActualConsumed = FMath::Min(Amount, Current);
		Current = FMath::Max(0.0f, Current - Amount);
		return ActualConsumed;
	}

	/**
	 * Restores resource by the specified amount.
	 * @param Amount Amount to restore
	 * @return Actual amount restored (may be less if near maximum)
	 */
	FORCEINLINE float Restore(float Amount)
	{
		const float SpaceAvailable = Maximum - Current;
		const float ActualRestored = FMath::Min(Amount, SpaceAvailable);
		Current = FMath::Min(Maximum, Current + Amount);
		return ActualRestored;
	}

	/** Sets current value to maximum */
	FORCEINLINE void SetToFull()
	{
		Current = Maximum;
	}

	/** Sets current value to zero */
	FORCEINLINE void SetToEmpty()
	{
		Current = 0.0f;
	}

	/**
	 * Updates the maximum value.
	 * @param NewMaximum New maximum value
	 * @param bMaintainPercentage If true, scales current to maintain same fill percentage
	 */
	FORCEINLINE void SetMaximum(float NewMaximum, bool bMaintainPercentage = false)
	{
		if (bMaintainPercentage && Maximum > 0.0f)
		{
			const float Percentage = GetPercentage();
			Maximum = NewMaximum;
			Current = Maximum * Percentage;
		}
		else
		{
			Maximum = NewMaximum;
			Current = FMath::Min(Current, Maximum);
		}
	}
};

/**
 * FRegenerationRate
 * Configuration for resource pool regeneration over time.
 * Supports delayed regeneration after taking damage.
 */
USTRUCT(BlueprintType)
struct PRIMALTYPES_API FRegenerationRate
{
	GENERATED_BODY()

	/** Amount of resource regenerated per second */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Regeneration")
	float AmountPerSecond = 0.0f;

	/** Delay in seconds before regeneration starts after taking damage */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Regeneration", meta = (ClampMin = "0.0"))
	float DelayAfterDamage = 0.0f;

	/** Whether regeneration is currently active */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Regeneration")
	bool bEnabled = true;

	// -------------------------------------------------------------------------
	// Constructors
	// -------------------------------------------------------------------------
	
	FRegenerationRate() = default;

	FRegenerationRate(float InAmountPerSecond, float InDelayAfterDamage = 0.0f, bool bInEnabled = true)
		: AmountPerSecond(InAmountPerSecond)
		, DelayAfterDamage(InDelayAfterDamage)
		, bEnabled(bInEnabled)
	{
	}

	// -------------------------------------------------------------------------
	// Regeneration Methods
	// -------------------------------------------------------------------------

	/** Calculates regeneration amount for the given delta time */
	FORCEINLINE float GetAmountForDelta(float DeltaTime) const
	{
		return bEnabled ? AmountPerSecond * DeltaTime : 0.0f;
	}

	/** Applies regeneration to a resource pool for the given delta time */
	FORCEINLINE float ApplyTo(FResourcePool& Pool, float DeltaTime) const
	{
		if (!bEnabled || Pool.IsFull())
		{
			return 0.0f;
		}
		return Pool.Restore(GetAmountForDelta(DeltaTime));
	}

	/** Enables or disables regeneration */
	FORCEINLINE void SetEnabled(bool bNewEnabled)
	{
		bEnabled = bNewEnabled;
	}
};
