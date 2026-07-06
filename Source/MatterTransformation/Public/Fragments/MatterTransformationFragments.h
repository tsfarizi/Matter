// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MassEntityTypes.h"
#include "GameplayTagContainer.h"
#include "MatterTransformationFragments.generated.h"

// FMatterFormFragment has moved to MatterCore/Public/Fragments/MatterFormFragment.h
// (was here before; promoted to core so the visual plugin can read it
// without creating a circular dependency.)

/**
 * Tag component to request a transformation attempt.
 * Added by gameplay systems (e.g., a hammer hit or furnace tick) to trigger the processor.
 */
USTRUCT(BlueprintType)
struct MATTERTRANSFORMATION_API FMatterTransformationRequestTag : public FMassTag
{
	GENERATED_BODY()
};
