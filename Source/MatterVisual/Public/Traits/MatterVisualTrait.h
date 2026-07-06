// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MassEntityTraitBase.h"
#include "MassEntityTemplateRegistry.h"
#include "MassRepresentationTypes.h"
#include "Fragments/MatterVisualFragments.h"
#include "MassRepresentationFragments.h"
#include "MassActorSubsystem.h"
#include "MatterVisualTrait.generated.h"

/**
 * Trait that adds procedural visual capabilities to a Matter entity.
 * Automatically adds the Visual Fragment and configures Mass Representation to use an Actor/Component.
 */
UCLASS(meta = (DisplayName = "Matter Visual"))
class MATTERVISUAL_API UMatterVisualTrait : public UMassEntityTraitBase
{
	GENERATED_BODY()

public:
	virtual void BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const override
	{
		// 1. Add the Visual Bridge Fragment
		BuildContext.AddFragment<FMatterVisualFragment>();

		// 2. Add Representation Fragments required for visual spawning
		BuildContext.AddFragment<FMassRepresentationFragment>();
		BuildContext.AddFragment<FMassRepresentationLODFragment>();
		
		// 3. Configure Parameters
		// We use High Res representation (Actor/Component) to allow Dynamic Material manipulation
		// Note: In a large-scale simulation, we would switch to ISMs and use CustomPrimitiveData,
		// but for this detailed procedural interaction, Components are requested.
		
		FMassRepresentationParameters Params;
		Params.LODRepresentation[EMassLOD::High] = EMassRepresentationType::StaticMeshInstance; // Using ISMs for efficiency where possible
		Params.LODRepresentation[EMassLOD::Medium] = EMassRepresentationType::StaticMeshInstance;
		Params.LODRepresentation[EMassLOD::Low] = EMassRepresentationType::None;
		
		// Note: The specific Static Mesh is driven by the Processor, so we might start with a placeholder here
		// or rely on the Processor to instantiate the correct ISM index/mesh.
		
		BuildContext.AddConstSharedFragment(FConstSharedStruct::Make(Params));
	}
};
