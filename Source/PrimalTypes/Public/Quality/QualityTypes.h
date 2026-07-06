// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "QualityTypes.generated.h"

/**
 * FQualityState
 * Represents item quality state using an Alpha-centric design.
 * Alpha represents material purity/condition on a 0.0 to 1.0 scale.
 * RarityTag uses GameplayTag for extensibility via plugins/mods.
 * 
 * Example RarityTags: Rarity.Common, Rarity.Rare, Rarity.Legendary, Rarity.Mythic
 */
USTRUCT(BlueprintType)
struct PRIMALTYPES_API FQualityState
{
	GENERATED_BODY()

	/** Material purity/condition (0.0 = damaged/impure, 1.0 = pristine/pure) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quality", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Alpha = 1.0f;

	/** Quality multiplier (can be affected by craftsmanship, enchantments, etc.) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quality", meta = (ClampMin = "0.0"))
	float QualityMultiplier = 1.0f;

	/** Extensible rarity tag (e.g., Rarity.Common, Rarity.Legendary) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quality", meta = (Categories = "Rarity"))
	FGameplayTag RarityTag;

	// -------------------------------------------------------------------------
	// Constructors
	// -------------------------------------------------------------------------
	
	FQualityState() = default;

	FQualityState(float InAlpha, float InQualityMultiplier, FGameplayTag InRarityTag = FGameplayTag())
		: Alpha(InAlpha)
		, QualityMultiplier(InQualityMultiplier)
		, RarityTag(InRarityTag)
	{
	}

	// -------------------------------------------------------------------------
	// Computed Properties
	// -------------------------------------------------------------------------

	/** Returns the effective multiplier (Alpha * QualityMultiplier) */
	FORCEINLINE float GetEffectiveMultiplier() const
	{
		return Alpha * QualityMultiplier;
	}

	/** Applies the quality multiplier to a base value and returns the result */
	FORCEINLINE float ApplyTo(float BaseValue) const
	{
		return BaseValue * GetEffectiveMultiplier();
	}

	// -------------------------------------------------------------------------
	// State Modifiers
	// -------------------------------------------------------------------------

	/** Reduces quality by the specified amount (degrades Alpha) */
	FORCEINLINE void Degrade(float Amount)
	{
		Alpha = FMath::Clamp(Alpha - Amount, 0.0f, 1.0f);
	}

	/** Increases quality by the specified amount (restores Alpha) */
	FORCEINLINE void Restore(float Amount)
	{
		Alpha = FMath::Clamp(Alpha + Amount, 0.0f, 1.0f);
	}

	// -------------------------------------------------------------------------
	// State Queries
	// -------------------------------------------------------------------------

	/** Returns true if quality is at maximum (pristine condition) */
	FORCEINLINE bool IsPristine() const
	{
		return Alpha >= 1.0f;
	}

	/** Returns true if quality is at minimum (completely degraded) */
	FORCEINLINE bool IsBroken() const
	{
		return Alpha <= 0.0f;
	}

	/** Returns true if rarity matches the specified tag */
	FORCEINLINE bool IsRarity(const FGameplayTag& Tag) const
	{
		return RarityTag.MatchesTag(Tag);
	}

	/** Returns true if rarity meets or exceeds the minimum tag (hierarchical match) */
	FORCEINLINE bool HasMinimumRarity(const FGameplayTag& MinTag) const
	{
		return RarityTag.MatchesTag(MinTag);
	}

	// -------------------------------------------------------------------------
	// Static Factory Methods
	// -------------------------------------------------------------------------

	/** Creates a common quality state with specified alpha */
	static FQualityState MakeCommon(float InAlpha = 1.0f)
	{
		return FQualityState(InAlpha, 1.0f, FGameplayTag::RequestGameplayTag(FName("Rarity.Common"), false));
	}

	/** Creates a quality state with tier-based multiplier */
	static FQualityState MakeWithTierMultiplier(FGameplayTag InRarityTag, float TierMultiplier, float InAlpha = 1.0f)
	{
		return FQualityState(InAlpha, TierMultiplier, InRarityTag);
	}
};
