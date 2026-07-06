// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

/**
 * MatterPresets
 * Constants and helper functions for material presets.
 * Contains real-world densities, base prices, and durability values.
 */
namespace MatterPresets
{
	// =========================================================================
	// DENSITY CONSTANTS (kg/m³)
	// Based on real-world material densities
	// =========================================================================
	
	// Metals
	constexpr float DENSITY_IRON     = 7874.0f;   // Common
	constexpr float DENSITY_STEEL    = 7850.0f;   // Uncommon (alloy)
	constexpr float DENSITY_BRONZE   = 8800.0f;   // Common (copper-tin)
	constexpr float DENSITY_SILVER   = 10490.0f;  // Rare
	constexpr float DENSITY_GOLD     = 19300.0f;  // Epic
	constexpr float DENSITY_PLATINUM = 21450.0f;  // Legendary (heaviest common metal)

	// Woods
	constexpr float DENSITY_OAK      = 700.0f;    // Common hardwood
	constexpr float DENSITY_ASH      = 670.0f;    // Common flexible
	constexpr float DENSITY_YEW      = 600.0f;    // Uncommon
	constexpr float DENSITY_EBONY    = 1200.0f;   // Epic (sinks in water)
	constexpr float DENSITY_TEAK     = 650.0f;    // Rare (water-resistant, durable)
	constexpr float DENSITY_CADAMBA  = 400.0f;    // Common (lightweight, fast-growing)

	// Stones
	constexpr float DENSITY_GRANITE  = 2750.0f;   // Common
	constexpr float DENSITY_MARBLE   = 2700.0f;   // Uncommon
	constexpr float DENSITY_OBSIDIAN = 2400.0f;   // Rare

	// =========================================================================
	// BASE PRICE CONSTANTS (currency units)
	// Relative pricing based on rarity and utility
	// =========================================================================
	
	// Metals
	constexpr float PRICE_IRON       = 10.0f;
	constexpr float PRICE_STEEL      = 25.0f;
	constexpr float PRICE_BRONZE     = 15.0f;
	constexpr float PRICE_SILVER     = 100.0f;
	constexpr float PRICE_GOLD       = 500.0f;
	constexpr float PRICE_PLATINUM   = 800.0f;    // Legendary - rarer than gold

	// Woods
	constexpr float PRICE_OAK        = 5.0f;
	constexpr float PRICE_ASH        = 5.0f;
	constexpr float PRICE_YEW        = 15.0f;
	constexpr float PRICE_EBONY      = 200.0f;
	constexpr float PRICE_TEAK       = 80.0f;     // Rare - premium shipbuilding wood
	constexpr float PRICE_CADAMBA    = 3.0f;      // Common - lightweight, soft wood

	// Stones
	constexpr float PRICE_GRANITE    = 8.0f;
	constexpr float PRICE_MARBLE     = 30.0f;
	constexpr float PRICE_OBSIDIAN   = 80.0f;

	// =========================================================================
	// DURABILITY CONSTANTS (base maximum values)
	// Category-based durability scaling
	// =========================================================================
	
	constexpr float DURABILITY_METAL_BASE = 100.0f;
	constexpr float DURABILITY_WOOD_BASE  = 50.0f;
	constexpr float DURABILITY_STONE_BASE = 150.0f;

	// =========================================================================
	// RARITY MULTIPLIER FUNCTIONS
	// =========================================================================

	/**
	 * Returns a price multiplier based on rarity tier.
	 * Common=1.0, Uncommon=1.5, Rare=2.5, Epic=5.0, Legendary=10.0
	 */
	FORCEINLINE float GetRarityPriceMultiplier(const FGameplayTag& RarityTag)
	{
		static const FGameplayTag CommonTag = FGameplayTag::RequestGameplayTag(FName("Rarity.Common"), false);
		static const FGameplayTag UncommonTag = FGameplayTag::RequestGameplayTag(FName("Rarity.Uncommon"), false);
		static const FGameplayTag RareTag = FGameplayTag::RequestGameplayTag(FName("Rarity.Rare"), false);
		static const FGameplayTag EpicTag = FGameplayTag::RequestGameplayTag(FName("Rarity.Epic"), false);
		static const FGameplayTag LegendaryTag = FGameplayTag::RequestGameplayTag(FName("Rarity.Legendary"), false);

		if (RarityTag == LegendaryTag) return 10.0f;
		if (RarityTag == EpicTag) return 5.0f;
		if (RarityTag == RareTag) return 2.5f;
		if (RarityTag == UncommonTag) return 1.5f;
		return 1.0f; // Common or unknown
	}

	/**
	 * Returns a durability multiplier based on rarity tier.
	 * Common=1.0, Uncommon=1.25, Rare=1.5, Epic=2.0, Legendary=3.0
	 */
	FORCEINLINE float GetRarityDurabilityMultiplier(const FGameplayTag& RarityTag)
	{
		static const FGameplayTag CommonTag = FGameplayTag::RequestGameplayTag(FName("Rarity.Common"), false);
		static const FGameplayTag UncommonTag = FGameplayTag::RequestGameplayTag(FName("Rarity.Uncommon"), false);
		static const FGameplayTag RareTag = FGameplayTag::RequestGameplayTag(FName("Rarity.Rare"), false);
		static const FGameplayTag EpicTag = FGameplayTag::RequestGameplayTag(FName("Rarity.Epic"), false);
		static const FGameplayTag LegendaryTag = FGameplayTag::RequestGameplayTag(FName("Rarity.Legendary"), false);

		if (RarityTag == LegendaryTag) return 3.0f;
		if (RarityTag == EpicTag) return 2.0f;
		if (RarityTag == RareTag) return 1.5f;
		if (RarityTag == UncommonTag) return 1.25f;
		return 1.0f; // Common or unknown
	}
}
