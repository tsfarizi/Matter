// Copyright Teuku. All Rights Reserved.

#include "Extensions/MatterTransformationExtension.h"
#include "MatterDefinition.h"
#include "Extensions/MatterCoreExtension.h"
#include "MatterTagLibrary.h"
#include "MassEntityTemplateRegistry.h"
#include "Fragments/MatterTransformationFragments.h"
#include "Fragments/MatterFormFragment.h"

FGameplayTag UMatterTransformationExtension::GetCurrentForm() const
{
	return TransformationSteps.Num() > 0 ? TransformationSteps[0].FormTag : FGameplayTag();
}

bool UMatterTransformationExtension::CanTransform(const UMatterDefinition* Source) const
{
	return Source != nullptr && TransformationSteps.Num() > 0 && !Source->HasExtension<UMatterTransformationExtension>();
}

UMatterDefinition* UMatterTransformationExtension::CreateNextForm(UMatterDefinition* Source) const
{
	if (!CanTransform(Source))
	{
		return nullptr;
	}

	const FTransformationStep& Step = TransformationSteps[0];
	UMatterDefinition* NewDef = NewObject<UMatterDefinition>(GetTransientPackage(), UMatterDefinition::StaticClass(), NAME_None, RF_Transient);

	// Extract the form name (last segment) from the FGameplayTag, e.g. "Nugget" from "Form.Industrial.Nugget".
	const FString FormTagStr = Step.FormTag.ToString();
	int32 LastDotIndex = INDEX_NONE;
	if (!FormTagStr.FindLastChar(TEXT('.'), LastDotIndex))
	{
		return nullptr;
	}
	const FName NewFormName(*FormTagStr.RightChop(LastDotIndex + 1));

	// Build the new material tag by replacing the form segment of the source tag.
	NewDef->MaterialTag = UMatterTagLibrary::ReplaceMaterialForm(Source->MaterialTag, NewFormName);

	// Copy + apply mass multiplier to the core extension.
	UMatterCoreExtension* NewCore = NewObject<UMatterCoreExtension>(NewDef, UMatterCoreExtension::StaticClass(), NAME_None, RF_Transient);
	if (const UMatterCoreExtension* SourceCore = Source->GetExtension<UMatterCoreExtension>())
	{
		NewCore->CopyFrom(SourceCore);
		// Apply step-specific overrides after the bulk copy.
		NewCore->PhysicalInfo.Mass *= Step.MassLossMultiplier;
		NewCore->PhysicalInfo.MaterialTag = NewDef->MaterialTag;
	}
	NewDef->Extensions.Add(NewCore);

	return NewDef;
}

void UMatterTransformationExtension::Bake(FMassEntityTemplateBuildContext& BuildContext) const
{
	BuildContext.AddFragment<FMatterFormFragment>();
}
