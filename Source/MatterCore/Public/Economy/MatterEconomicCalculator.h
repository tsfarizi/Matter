// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "GameplayTagContainer.h"
#include "PrimalTypes.h"             // FStatRange
#include "MatterEconomicCalculator.generated.h"

class UWorld;
struct FMassEntityHandle;

/**
 * UMatterEconomicCalculator
 *
 * Stateless static utility for computing matter-related economic values.
 * Lives in MatterCore because the formulas describe INTRINSIC properties
 * of matter (base price + quality + rarity). Game-specific market
 * dynamics (supply/demand, NPC willingness-to-pay, customer boards) are
 * the responsibility of BlacksmithMarket (Phase 5) and MUST NOT be
 * implemented here.
 *
 * All methods are pure functions — no state, no side effects, no events.
 * Any plugin (economy, market, UI, customer evaluation) can call them
 * without coupling to any other plugin.
 */
UCLASS()
class MATTERCORE_API UMatterEconomicCalculator : public UObject
{
	GENERATED_BODY()

public:
	/**
	 * Final intrinsic sell price for a single matter instance.
	 * Formula: BasePrice * QualityMultiplier * RarityMultiplier
	 *
	 *   - BasePrice = BasePriceRange.GetCurrentValue() (the alpha-interpolated value
	 *     between MinValue and MaxValue; "Default" in the spec is interpreted
	 *     as the value at the current Alpha position, which is what GetCurrentValue() returns)
	 *   - QualityMultiplier: linear from 0.5 (broken) to 2.0 (pristine)
	 *     0.0  -> 0.50x
	 *     0.5  -> 1.25x (neutral)
	 *     1.0  -> 2.00x (pristine)
	 *   - RarityMultiplier: from MatterPresets::GetRarityPriceMultiplier
	 *     Common=1.0, Uncommon=1.5, Rare=2.5, Epic=5.0, Legendary=10.0
	 *
	 * Does NOT include market volatility or supply/demand modifiers
	 * (those are Phase 5's concern). Does NOT include a buy/sell spread
	 * (the Economy plugin computes BuyPrice = SellPrice * 1.1 as markup).
	 *
	 * @param BasePriceRange  the definition's base price range; current value at Alpha is used
	 * @param QualityAlpha    0.0 (broken) to 1.0 (pristine)
	 * @param RarityTag       e.g., Rarity.Common, Rarity.Legendary
	 * @return                final price in currency units
	 */
	UFUNCTION(BlueprintCallable, Category = "Matter|Economy")
	static float CalculateSellPrice(
		const FStatRange& BasePriceRange,
		float QualityAlpha,
		FGameplayTag RarityTag);

	/**
	 * Quality multiplier only (without base price or rarity applied).
	 * Useful for UI tooltips that show "this item is worth 2x normal".
	 */
	UFUNCTION(BlueprintCallable, Category = "Matter|Economy")
	static float GetQualityPriceMultiplier(float QualityAlpha);

	/**
	 * Mass-weighted total intrinsic value of a collection of matter entities.
	 * Each entity's value is BasePriceRange.GetCurrentValue() * Mass * Quality * Rarity.
	 * Used for storage valuation, batch sell, insurance estimates.
	 *
	 * NOTE: This is a pure calculator — it does NOT spawn, despawn, or
	 *       modify entities. The caller passes a list of entity handles
	 *       and we read their shared fragments to compute the total.
	 */
	UFUNCTION(BlueprintCallable, Category = "Matter|Economy")
	static float CalculateTotalValue(
		const TArray<FMassEntityHandle>& Items,
		const UWorld* World);

	/**
	 * Localized quality label for UI display. Pure function, no enum.
	 * Alpha bands:
	 *   0.00 - 0.20  -> "Broken"
	 *   0.20 - 0.45  -> "Worn"
	 *   0.45 - 0.70  -> "Good"
	 *   0.70 - 0.90  -> "Excellent"
	 *   0.90 - 1.00  -> "Pristine"
	 */
	UFUNCTION(BlueprintCallable, Category = "Matter|Economy")
	static FText GetQualityLabel(float QualityAlpha);
};
