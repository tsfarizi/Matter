// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MassEntityTraitBase.h"
#include "MassEntityTemplateRegistry.h"
#include "MassRepresentationTypes.h"
#include "Fragments/MatterVisualFragments.h"
#include "Fragments/MatterFragments.h"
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

		// 3. Add the shared fragment that carries the per-entity UMatterDefinition*.
		// The value is zero-initialized at bake time; the actual definition is
		// filled in by the entity spawner (which has access to the catalog / spawn
		// request payload). UMatterVisualProcessor reads this fragment to look up
		// the per-definition UMatterVisualExtension and resolve the visual chain.
		BuildContext.AddConstSharedFragment(FConstSharedStruct::Make(FMatterSharedFragment()));

		// 4. Configure Parameters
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
