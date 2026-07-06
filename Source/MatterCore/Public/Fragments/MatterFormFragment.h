// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MassEntityTypes.h"
#include "GameplayTagContainer.h"
#include "MatterFormFragment.generated.h"

/**
 * Fragment to store the current form/state of the matter entity.
 * This is mutable and evolves through the transformation process.
 *
 * Lives in MatterCore (not MatterTransformation) so the visual plugin
 * can read it without creating a MatterVisual -> MatterTransformation
 * circular dependency. The transformation plugin is the primary
 * writer; the visual plugin is a reader.
 */
USTRUCT(BlueprintType)
struct MATTERCORE_API FMatterFormFragment : public FMassFragment
{
	GENERATED_BODY()

	/** Current form tag (e.g., Form.Raw.Ore) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "State")
	FGameplayTag CurrentFormTag;
};
