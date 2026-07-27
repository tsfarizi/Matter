// Copyright Epic Games, Inc. All Rights Reserved.

#include "Extensions/MatterCompositionExtension.h"

void UMatterCompositionExtension::Bake(FMassEntityTemplateBuildContext& BuildContext) const
{
	// Composition rules are data-only; they don't need to bake anything
	// into the entity template. The UCompositionProcessor reads them
	// directly from the MatterDefinition at runtime.
}
