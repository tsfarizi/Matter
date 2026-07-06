// Copyright Epic Games, Inc. All Rights Reserved.

#include "Extensions/MatterCoreExtension.h"
#include "MassEntityTemplateRegistry.h"
#include "Fragments/MatterFragments.h"

void UMatterCoreExtension::CopyFrom(const UMatterCoreExtension* Source)
{
	if (!Source)
	{
		return;
	}
	PhysicalInfo            = Source->PhysicalInfo;
	MaterialHardness        = Source->MaterialHardness;
	DurabilityRange         = Source->DurabilityRange;
	BasePriceRange          = Source->BasePriceRange;
	QualityState            = Source->QualityState;
	InitialDurabilityPercent = Source->InitialDurabilityPercent;
	InitialQualityAlpha     = Source->InitialQualityAlpha;
}

void UMatterCoreExtension::Bake(FMassEntityTemplateBuildContext& BuildContext) const
{
	// === 1. Register Physical Fragment ===
	FMatterPhysicalFragment& PhysicalFragment = BuildContext.AddFragment_GetRef<FMatterPhysicalFragment>();
	PhysicalFragment.PhysicalState = PhysicalInfo;

	// === 2. Register Stat Fragment ===
	FMatterStatFragment& StatFragment = BuildContext.AddFragment_GetRef<FMatterStatFragment>();
	
	// --- Durability Setup using MatterPresets ---
	float BaseDurabilityMax = MatterPresets::DURABILITY_METAL_BASE; // Default
	
	// Check material type and assign appropriate durability preset
	const FGameplayTag& MaterialTag = PhysicalInfo.MaterialTag;
	
	static const FGameplayTag MetalTag = FGameplayTag::RequestGameplayTag(FName("Material.Metal"), false);
	static const FGameplayTag WoodTag = FGameplayTag::RequestGameplayTag(FName("Material.Wood"), false);
	static const FGameplayTag StoneTag = FGameplayTag::RequestGameplayTag(FName("Material.Stone"), false);
	
	if (MaterialTag.MatchesTag(MetalTag))
	{
		BaseDurabilityMax = MatterPresets::DURABILITY_METAL_BASE;
	}
	else if (MaterialTag.MatchesTag(WoodTag))
	{
		BaseDurabilityMax = MatterPresets::DURABILITY_WOOD_BASE;
	}
	else if (MaterialTag.MatchesTag(StoneTag))
	{
		BaseDurabilityMax = MatterPresets::DURABILITY_STONE_BASE;
	}
	
	// Apply rarity multiplier
	const float RarityMultiplier = MatterPresets::GetRarityDurabilityMultiplier(QualityState.RarityTag);
	BaseDurabilityMax *= RarityMultiplier;
	
	// Calculate current durability based on InitialDurabilityPercent
	const float CurrentDurability = BaseDurabilityMax * InitialDurabilityPercent;
	
	// Setup ResourcePool
	StatFragment.Durability = FResourcePool(
		CurrentDurability,
		BaseDurabilityMax,
		FGameplayTag::RequestGameplayTag(FName("Resource.Durability"), false)
	);
	
	// --- Quality Setup ---
	StatFragment.Quality = QualityState;
	StatFragment.Quality.Alpha = InitialQualityAlpha;

	// === 3. Register Item Tag ===
	// Setiap entitas dengan CoreExtension otomatis memiliki identitas sistem
	BuildContext.AddTag<FMatterItemTag>();
	
	// Add broken tag if starting with zero durability
	if (InitialDurabilityPercent <= 0.0f)
	{
		BuildContext.AddTag<FMatterBrokenTag>();
	}
}
