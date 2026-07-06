// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "MatterExtension.generated.h"

struct FMassEntityTemplateBuildContext;

/**
 * UMatterExtension
 * Abstract base class for modular extension system on MatterDefinition.
 * 
 * Each extension is responsible for registering its specific fragments
 * and tags to the entity template during the baking process.
 * 
 * This design allows adding new features (Audio, Visual, Radiation, etc.)
 * without modifying core MatterSystem code.
 * 
 * UCLASS Decorators:
 * - Abstract: Cannot be instantiated directly
 * - EditInlineNew: Can be created inline within Data Assets
 * - DefaultToInstanced: Each reference is a unique instance
 */
UCLASS(Abstract, EditInlineNew, DefaultToInstanced, BlueprintType)
class MATTERCORE_API UMatterExtension : public UObject
{
	GENERATED_BODY()

public:
	/**
	 * Bakes extension data into the entity template.
	 * Override in subclasses to register specific fragments and tags.
	 * 
	 * @param BuildContext The entity template build context
	 */
	virtual void Bake(FMassEntityTemplateBuildContext& BuildContext) const 
		PURE_VIRTUAL(UMatterExtension::Bake, );

	/**
	 * Returns a display name for the editor UI.
	 * Override to provide a more descriptive name.
	 */
	virtual FText GetDisplayName() const
	{
		return FText::FromString(GetClass()->GetName());
	}
};
