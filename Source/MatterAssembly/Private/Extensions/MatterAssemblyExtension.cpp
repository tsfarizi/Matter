// Copyright Teuku. All Rights Reserved.

#include "Extensions/MatterAssemblyExtension.h"
#include "MassEntityTemplateRegistry.h"

void UMatterAssemblyExtension::Bake(FMassEntityTemplateBuildContext& BuildContext) const
{
	// Logic to bake assembly rules into the entity template if needed.
	// For now, this extension acts primarily as a data container accessed by processors via the MatterDefinition,
	// or potentially we could bake a fragment that holds these rules for quick runtime access.
	// However, usually "Personality" data might stay on the Definition or be baked into a Shared Fragment.
	// Given the context, we'll leave the implementation open or minimal as the prompt focuses on defining the structure.
}
