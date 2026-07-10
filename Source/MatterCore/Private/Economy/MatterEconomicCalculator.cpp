// Copyright Teuku. All Rights Reserved.

#include "Economy/MatterEconomicCalculator.h"
#include "MatterPresets.h"                  // GetRarityPriceMultiplier
#include "Fragments/MatterFragments.h"      // FMatterSharedFragment, FMatterPhysicalFragment, FMatterStatFragment
#include "Extensions/MatterCoreExtension.h" // UMatterCoreExtension (BasePriceRange)
#include "MassEntitySubsystem.h"
#include "MassEntityManager.h"
#include "Engine/World.h"

float UMatterEconomicCalculator::CalculateSellPrice(
	const FStatRange& BasePriceRange,
	float QualityAlpha,
	FGameplayTag RarityTag)
{
	// Design note: the spec references BasePriceRange.Default, but the actual
	// FStatRange struct uses MinValue/MaxValue/Alpha with GetCurrentValue() as
	// the alpha-interpolated value. We use GetCurrentValue() as the semantic
	// equivalent — the price at the current Alpha position. See header for details.
	const float BasePrice = BasePriceRange.GetCurrentValue();
	const float QualityMult = GetQualityPriceMultiplier(QualityAlpha);
	const float RarityMult = MatterPresets::GetRarityPriceMultiplier(RarityTag);
	return BasePrice * QualityMult * RarityMult;
}

float UMatterEconomicCalculator::GetQualityPriceMultiplier(float QualityAlpha)
{
	// Linear: 0.5 (broken) to 2.0 (pristine).
	// At Alpha=0.5 we get 1.25x which is roughly "common/unmodified".
	const float Clamped = FMath::Clamp(QualityAlpha, 0.0f, 1.0f);
	return 0.5f + (Clamped * 1.5f);
}

float UMatterEconomicCalculator::CalculateTotalValue(
	const TArray<FMassEntityHandle>& Items,
	const UWorld* World)
{
	if (!World || Items.Num() == 0)
	{
		return 0.0f;
	}
	UMassEntitySubsystem* MassSys = UWorld::GetSubsystem<UMassEntitySubsystem>(World);
	if (!MassSys)
	{
		return 0.0f;
	}
	FMassEntityManager* EntityManager = &MassSys->GetMutableEntityManager();
	if (!EntityManager)
	{
		return 0.0f;
	}

	float Total = 0.0f;
	for (const FMassEntityHandle& Item : Items)
	{
		if (!EntityManager->IsEntityValid(Item))
		{
			continue;
		}
		// Read the shared fragment (matter definition) to get BasePriceRange.
        const FMatterSharedFragment* Shared = EntityManager->GetSharedFragmentDataPtr<FMatterSharedFragment>(Item);
		if (!Shared || !Shared->GetDefinition())
		{
			continue;
		}
		const UMatterCoreExtension* Core = Shared->GetDefinition()->GetExtension<UMatterCoreExtension>();
		if (!Core)
		{
			continue;
		}
		// Read physical state (mass) and stat (quality + rarity) from the entity.
		// NOTE: physical mass is per-entity mutable state, not a property of the
		// definition. We read it from the FMatterPhysicalFragment view.
		const FMatterPhysicalFragment* Phys = EntityManager->GetFragmentDataPtr<FMatterPhysicalFragment>(Item);
		if (!Phys)
		{
			continue;
		}
		const FMatterStatFragment* Stats = EntityManager->GetFragmentDataPtr<FMatterStatFragment>(Item);
		if (!Stats)
		{
			continue;
		}
		const float Mass = Phys->GetMass();
		const float Alpha = Stats->GetQualityAlpha();
		const FGameplayTag RarityTag = Stats->Quality.RarityTag;
		// Per-entity intrinsic value = (per-unit sell price) * mass.
		const float PerUnitPrice = CalculateSellPrice(Core->BasePriceRange, Alpha, RarityTag);
		Total += PerUnitPrice * Mass;
	}
	return Total;
}

FText UMatterEconomicCalculator::GetQualityLabel(float QualityAlpha)
{
	if (QualityAlpha >= 0.90f) return NSLOCTEXT("MatterEconomic", "Quality_Pristine", "Pristine");
	if (QualityAlpha >= 0.70f) return NSLOCTEXT("MatterEconomic", "Quality_Excellent", "Excellent");
	if (QualityAlpha >= 0.45f) return NSLOCTEXT("MatterEconomic", "Quality_Good", "Good");
	if (QualityAlpha >= 0.20f) return NSLOCTEXT("MatterEconomic", "Quality_Worn", "Worn");
	return NSLOCTEXT("MatterEconomic", "Quality_Broken", "Broken");
}
