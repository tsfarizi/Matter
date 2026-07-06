// Copyright Teuku. All Rights Reserved.

#include "Extensions/MatterRefineryExtension.h"
#include "MatterDefinition.h"
#include "Extensions/MatterCoreExtension.h"
#include "MatterTagLibrary.h"
#include "MassEntityTemplateRegistry.h"
#include "Fragments/MatterRefineryFragments.h"

FGameplayTag UMatterRefineryExtension::GetRefinementTier() const
{
	// Returns the tier of the first available yield. Tiers should normally
	// be consistent across the table per material.
	for (const TPair<FGameplayTag, FMatterRefiningYield>& Pair : Yields)
	{
		return Pair.Value.RefinementTier;
	}
	return FGameplayTag();
}

bool UMatterRefineryExtension::CanRefine(const UMatterDefinition* Source) const
{
	if (!Source || Yields.Num() == 0)
	{
		return false;
	}
	// F4: key the lookup by the source form tag, not the bare form name. This
	// avoids stale matches if a form name is ever renamed in the tag manager.
	const FName SourceFormName = UMatterTagLibrary::ExtractMaterialName(Source->MaterialTag);
	const FGameplayTag SourceFormTag = UMatterTagLibrary::MakeFormTag(SourceFormName);
	// Reject if source already has a refinery extension (idempotency).
	return !Source->HasExtension<UMatterRefineryExtension>()
		&& SourceFormTag.IsValid()
		&& Yields.Contains(SourceFormTag);
}

UMatterDefinition* UMatterRefineryExtension::CreateRefined(UMatterDefinition* Source) const
{
	if (!CanRefine(Source))
	{
		return nullptr;
	}

	const FName SourceFormName = UMatterTagLibrary::ExtractMaterialName(Source->MaterialTag);
	const FGameplayTag SourceFormTag = UMatterTagLibrary::MakeFormTag(SourceFormName);
	const FMatterRefiningYield& Yield = Yields[SourceFormTag];

	UMatterDefinition* NewDef = NewObject<UMatterDefinition>(GetTransientPackage(), UMatterDefinition::StaticClass(), NAME_None, RF_Transient);

	// Build refined material tag by replacing the form segment.
	NewDef->MaterialTag = UMatterTagLibrary::ReplaceMaterialForm(Source->MaterialTag, Yield.ProducedFormName);

	// Copy + apply yield to the core extension.
	UMatterCoreExtension* NewCore = NewObject<UMatterCoreExtension>(NewDef, UMatterCoreExtension::StaticClass(), NAME_None, RF_Transient);
	if (const UMatterCoreExtension* SourceCore = Source->GetExtension<UMatterCoreExtension>())
	{
		NewCore->CopyFrom(SourceCore);
		// Apply yield-specific overrides after the bulk copy.
		NewCore->PhysicalInfo.Mass *= Yield.ConversionRatio;
		NewCore->PhysicalInfo.MaterialTag = NewDef->MaterialTag;
		NewCore->BasePriceRange.MinValue *= Yield.ValueMultiplier;
		NewCore->BasePriceRange.MaxValue *= Yield.ValueMultiplier;
	}
	NewDef->Extensions.Add(NewCore);

	return NewDef;
}

void UMatterRefineryExtension::Bake(FMassEntityTemplateBuildContext& BuildContext) const
{
	FMatterRefineryFragment& RefineryFragment = BuildContext.AddFragment_GetRef<FMatterRefineryFragment>();
	RefineryFragment.Stability = 1.0f;
	RefineryFragment.ProcessingAlpha = 0.0f;

	// Use the first yield's tier as the canonical tier for this entity.
	const FMatterRefiningYield* FirstYield = nullptr;
	for (const TPair<FGameplayTag, FMatterRefiningYield>& Pair : Yields)
	{
		FirstYield = &Pair.Value;
		break;
	}
	FMatterRefinerySharedFragment SharedData;
	SharedData.EconomicValueMultiplier = FirstYield ? FirstYield->ValueMultiplier : 1.0f;
	SharedData.RefineryExtension = this;
	BuildContext.AddConstSharedFragment(FConstSharedStruct::Make(SharedData));

	BuildContext.AddTag<FMatterRefinableTag>();
}
