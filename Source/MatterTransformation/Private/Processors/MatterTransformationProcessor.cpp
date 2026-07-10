// Copyright Teuku. All Rights Reserved.

#include "Processors/MatterTransformationProcessor.h"
#include "Fragments/MatterTransformationFragments.h"
#include "Fragments/MatterFormFragment.h"
#include "Fragments/MatterFragments.h"
#include "Fragments/MatterVisualFragments.h"
#include "Extensions/MatterTransformationExtension.h"
#include "Extensions/MatterCoreExtension.h"
#include "MatterDefinition.h"
#include "MatterTagLibrary.h"
#include "MatterEventSubsystem.h"
#include "MassCommonFragments.h"
#include "MassExecutionContext.h"
#include "MassEntityManager.h"

UMatterTransformationProcessor::UMatterTransformationProcessor()
{
	bAutoRegisterWithProcessingPhases = true;
	ProcessingPhase = EMassProcessingPhase::PostPhysics;
	// Execute after Refinery/Gameplay logic that might add the Request Tag
}

void UMatterTransformationProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	// Reconstruct with EntityManager: this sets bInitialized = true, which is required
	// before AddRequirement can be called. RegisterWithProcessor alone does not initialize.
	TransformationQuery = FMassEntityQuery(EntityManager);

	TransformationQuery.AddRequirement<FMatterFormFragment>(EMassFragmentAccess::ReadWrite);
	TransformationQuery.AddRequirement<FMatterPhysicalFragment>(EMassFragmentAccess::ReadWrite);
	TransformationQuery.AddRequirement<FMatterStatFragment>(EMassFragmentAccess::ReadOnly);
	TransformationQuery.AddRequirement<FMatterVisualFragment>(EMassFragmentAccess::ReadWrite);
	TransformationQuery.AddSharedRequirement<FMatterSharedFragment>(EMassFragmentAccess::ReadOnly);

	// Only process entities requesting transformation
	TransformationQuery.AddTagRequirement<FMatterTransformationRequestTag>(EMassFragmentPresence::All);

	TransformationQuery.RegisterWithProcessor(*this);
}

void UMatterTransformationProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	TransformationQuery.ForEachEntityChunk(Context, [this, &EntityManager](FMassExecutionContext& ChunkContext)
	{
		const TArrayView<FMatterFormFragment> FormFragments = ChunkContext.GetMutableFragmentView<FMatterFormFragment>();
		const TArrayView<FMatterPhysicalFragment> PhysFragments = ChunkContext.GetMutableFragmentView<FMatterPhysicalFragment>();
		const TConstArrayView<FMatterStatFragment> StatFragments = ChunkContext.GetFragmentView<FMatterStatFragment>();
		const TArrayView<FMatterVisualFragment> VisualFragments = ChunkContext.GetMutableFragmentView<FMatterVisualFragment>();
		
		const FMatterSharedFragment& SharedMatter = ChunkContext.GetSharedFragment<FMatterSharedFragment>();
		
		// Access Transformation Rules
		const UMatterDefinition* Def = SharedMatter.GetDefinition();
		const UMatterTransformationExtension* TransExt = Def ? Def->GetExtension<UMatterTransformationExtension>() : nullptr;

		const int32 NumEntities = ChunkContext.GetNumEntities();
		for (int32 i = 0; i < NumEntities; ++i)
		{
			// Always remove the request tag at the end of the loop iteration
			// We defer this removal to ensure we don't process it infinitely
			ChunkContext.Defer().RemoveTag<FMatterTransformationRequestTag>(ChunkContext.GetEntity(i));

			if (!TransExt) continue;

			FMatterFormFragment& FormFrag = FormFragments[i];
			FMatterPhysicalFragment& PhysFrag = PhysFragments[i];
			const FMatterStatFragment& StatFrag = StatFragments[i];
			FMatterVisualFragment& VisualFrag = VisualFragments[i];

			// Find current step index
			int32 CurrentStepIndex = -1;
			for (int32 StepIdx = 0; StepIdx < TransExt->TransformationSteps.Num(); ++StepIdx)
			{
				if (TransExt->TransformationSteps[StepIdx].FormTag == FormFrag.CurrentFormTag)
				{
					CurrentStepIndex = StepIdx;
					break;
				}
			}

			// Determine Target Step (Next Index)
			int32 NextStepIndex = CurrentStepIndex + 1;

			// Validation: Is there a next step?
			if (!TransExt->TransformationSteps.IsValidIndex(NextStepIndex))
			{
				continue; // Max level reached or invalid state
			}

			const FTransformationStep& TargetStep = TransExt->TransformationSteps[NextStepIndex];

			// Validation: Quality Alpha Requirement
			if (StatFrag.GetQualityAlpha() < TargetStep.RequiredAlpha)
			{
				continue; // Not pure enough to transform
			}

			// Apply Transformation
			FormFrag.CurrentFormTag = TargetStep.FormTag;

			// Apply Mass Loss
			float NewMass = PhysFrag.GetMass() * TargetStep.MassLossMultiplier;
			PhysFrag.SetMass(NewMass);

			// Trigger Visual Update
			VisualFrag.bVisualDirty = true;

			// Broadcast form change to game-specific listeners (storage, market, etc.)
			const FMassEntityHandle EntityHandle = ChunkContext.GetEntity(i);
			if (UWorld* World = EntityManager.GetWorld())
			{
				if (UMatterEventSubsystem* EventSys = UMatterEventSubsystem::Get(World))
				{
					EventSys->BroadcastFormChanged(EntityHandle, FormFrag.CurrentFormTag);
				}
			}
		}
	});
}
