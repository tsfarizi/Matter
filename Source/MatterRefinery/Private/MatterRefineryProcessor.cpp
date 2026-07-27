// Copyright Epic Games, Inc. All Rights Reserved.

#include "MatterRefineryProcessor.h"
#include "Fragments/MatterRefineryFragments.h"
#include "Fragments/MatterFragments.h"
#include "Fragments/MatterFormFragment.h"  // For FMatterFormFragment
#include "Fragments/RefinedSpecFragments.h"  // For FRefinedSpec (in MatterCore)
#include "Extensions/MatterRefineryExtension.h"
#include "Extensions/MatterCoreExtension.h"
#include "MatterDefinition.h"
#include "MatterEventSubsystem.h"
#include "MassCommonFragments.h"
#include "MassExecutionContext.h"
#include "MassEntityManager.h"
#include "MassCommands.h"

/**
 * Deferred command that performs an archetype migration on a single entity:
 * removes the existing FMatterRefinerySharedFragment and FMatterSharedFragment
 * (the entity's "what am I" identity), then re-adds them pointing to the new
 * refinery extension and matter definition (the "what I have become" identity).
 *
 * Implementation note: a single-op same-archetype move (FMassEntityManager::
 * MoveEntityToAnotherArchetype with the same handle + value override) is
 * blocked by the engine — FMassArchetypeData::MoveEntityToAnotherArchetype
 * contains `check(&NewArchetype != this);`. So we use the two-step pattern
 * (RemoveCompositionFromEntity + AddCompositionToEntity_GetDelta) which is
 * the engine's high-level API for atomic shared-fragment swap. The entity
 * passes through an intermediate archetype, but the end state is correct
 * and all other shared fragments (e.g. those added by other plugins) are
 * preserved by AddCompositionToEntity_GetDelta's delta semantics.
 */
struct FMassCommandTransmuteMatter : public FMassBatchedCommand
{
	FMassEntityHandle Entity;
	FConstSharedStruct NewRefinerySharedFragment;
	FConstSharedStruct NewMatterSharedFragment;

	void Add(FMassEntityHandle InEntity, FConstSharedStruct InRefinery, FConstSharedStruct InMatter)
	{
		Entity = InEntity;
		NewRefinerySharedFragment = MoveTemp(InRefinery);
		NewMatterSharedFragment = MoveTemp(InMatter);
	}

	virtual void Run(FMassEntityManager& EntityManager) override
	{
		if (!EntityManager.IsEntityValid(Entity))
		{
			return;
		}
		if (!NewRefinerySharedFragment.IsValid() || !NewMatterSharedFragment.IsValid())
		{
			return;
		}

		// Step 1: remove the two old shared fragment types from the entity's archetype.
		// UE 5.8 unified all bitset access under template Add<T>() — the
		// pre-5.8 GetConstSharedFragmentBitSet() is gone.
		FMassArchetypeCompositionDescriptor ToRemove;
		ToRemove.Add<FMatterRefinerySharedFragment>();
		ToRemove.Add<FMatterSharedFragment>();
		EntityManager.RemoveCompositionFromEntity(Entity, ToRemove);

		// Step 2: re-add them in the new archetype with the new values.
		FMassArchetypeSharedFragmentValues NewSharedValues;
		NewSharedValues.Add(NewRefinerySharedFragment);
		NewSharedValues.Add(NewMatterSharedFragment);
		NewSharedValues.Sort();

		FMassArchetypeCompositionDescriptor ToAdd;
		ToAdd.Add<FMatterRefinerySharedFragment>();
		ToAdd.Add<FMatterSharedFragment>();
		EntityManager.AddCompositionToEntity_GetDelta(Entity, ToAdd, &NewSharedValues);
	}

	virtual void Reset() override
	{
		Entity = FMassEntityHandle();
		NewRefinerySharedFragment = FConstSharedStruct();
		NewMatterSharedFragment = FConstSharedStruct();
	}

	virtual SIZE_T GetAllocatedSize() const override
	{
		return sizeof(*this);
	}

	virtual int32 GetNumOperationsStat() const override
	{
		return 1;
	}
};

UMatterRefineryProcessor::UMatterRefineryProcessor()
{
	bAutoRegisterWithProcessingPhases = true;
	ExecutionFlags = (int32)(EProcessorExecutionFlags::All);
	// Use FName("Simulation") as a safe fallback for UE::Mass::ProcessorGroupNames::Simulation
	ExecutionOrder.ExecuteInGroup = FName(TEXT("Simulation"));
}

void UMatterRefineryProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	// Reconstruct with EntityManager: this sets bInitialized = true, which is required
	// before AddRequirement can be called. RegisterWithProcessor alone does not initialize.
	ProcessingQuery = FMassEntityQuery(EntityManager);

	ProcessingQuery.AddRequirement<FMatterRefineryFragment>(EMassFragmentAccess::ReadWrite);
	ProcessingQuery.AddRequirement<FMatterProcessingInputFragment>(EMassFragmentAccess::ReadOnly);
	// Task 3: Quality & Yield Access
	ProcessingQuery.AddRequirement<FMatterStatFragment>(EMassFragmentAccess::ReadWrite);
	ProcessingQuery.AddRequirement<FMatterPhysicalFragment>(EMassFragmentAccess::ReadWrite);

	ProcessingQuery.AddSharedRequirement<FMatterRefinerySharedFragment>(EMassFragmentAccess::ReadOnly);
	// Task 1: ReadOnly access to FMatterSharedFragment
	ProcessingQuery.AddSharedRequirement<FMatterSharedFragment>(EMassFragmentAccess::ReadOnly);

	ProcessingQuery.RegisterWithProcessor(*this);
}

void UMatterRefineryProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	ProcessingQuery.ForEachEntityChunk(Context, [this, &EntityManager](FMassExecutionContext& Context)
	{
		const float DeltaTime = Context.GetDeltaTimeSeconds();
		
		const int32 NumEntities = Context.GetNumEntities();
		const TConstArrayView<FMatterProcessingInputFragment> InputFragments = Context.GetFragmentView<FMatterProcessingInputFragment>();
		const TArrayView<FMatterRefineryFragment> RefineryFragments = Context.GetMutableFragmentView<FMatterRefineryFragment>();
		const TArrayView<FMatterStatFragment> StatFragments = Context.GetMutableFragmentView<FMatterStatFragment>();
		const TArrayView<FMatterPhysicalFragment> PhysicalFragments = Context.GetMutableFragmentView<FMatterPhysicalFragment>();
		
		const FMatterRefinerySharedFragment& SharedRefinery = Context.GetSharedFragment<FMatterRefinerySharedFragment>();
		const FMatterSharedFragment& SharedMatter = Context.GetSharedFragment<FMatterSharedFragment>();

		if (!SharedRefinery.IsValid() || !SharedMatter.IsValid())
		{
			return;
		}

		const UMatterRefineryExtension* Extension = SharedRefinery.GetExtension();
		
		for (int32 i = 0; i < NumEntities; ++i)
		{
			FMatterRefineryFragment& RefineryFrag = RefineryFragments[i];
			const FMatterProcessingInputFragment& InputFrag = InputFragments[i];
			FMatterStatFragment& StatFrag = StatFragments[i];
			FMatterPhysicalFragment& PhysicalFrag = PhysicalFragments[i];

			// Task 2: Implement Newtonian Processing (Mass Inertia)
			// Calculate processing speed based on individual entity mass.
			// Heavier objects take longer to process (Inverse proportionality).
			const float CurrentMass = PhysicalFrag.GetMass();
			const float AlphaGain = (InputFrag.ProcessingPower * Extension->ConversionRatio) / FMath::Max(CurrentMass, 0.001f) * DeltaTime;
			RefineryFrag.AdvanceProcessing(AlphaGain);

			// 2. Reduce Stability
			// Net Loss = BaseLoss * Intensity * (1.0 - Preservation)
			// Using Data-Driven BaseStabilityLoss from Extension
			const float EffectivePreservation = FMath::Clamp(InputFrag.StabilityPreservation, 0.0f, 1.0f);
			const float StabilityLoss = Extension->BaseStabilityLoss * InputFrag.ProcessingPower * (1.0f - EffectivePreservation) * DeltaTime;
			
			RefineryFrag.ReduceStability(StabilityLoss);

			const FMassEntityHandle Entity = Context.GetEntity(i);

			// Task 3: Implement Failure Logic
			// Check for failure/destruction when stability reaches zero
			if (RefineryFrag.Stability <= 0.0f)
			{
				// Remove input fragment to stop processing loop immediately
				Context.Defer().RemoveFragment<FMatterProcessingInputFragment>(Entity);
				
				// Destroy the entity as it has failed processing
				Context.Defer().DestroyEntity(Entity);
				continue; // Skip further processing for this entity
			}

			// 3. Check for Completion & Transmutation
			if (RefineryFrag.IsProcessingComplete())
			{
				// Remove input fragment to stop processing loop
				Context.Defer().RemoveFragment<FMatterProcessingInputFragment>(Entity);

				// Task 3: Implement Quality & Yield (Alpha Purity)
				
				// Quality Inheritance: Retrieve Alpha (Purity) from FQualityState
				const float OriginalAlpha = StatFrag.GetQualityAlpha();
				const float OriginalMass = PhysicalFrag.GetMass();
				const float OriginalVolume = PhysicalFrag.GetVolume();

				// Yield Calculation: Proportional and Measurable
				// 1. Efficiency Bonus: Derived from StabilityPreservation.
				//    Represents the operator's skill or tool quality in minimizing waste.
				//    0.0 Preservation -> 1.0x multiplier (Base)
				//    1.0 Preservation -> 1.5x multiplier (50% Bonus Yield)
				const float EfficiencyBonus = 1.0f + (InputFrag.StabilityPreservation * 0.5f);

				// 2. Mass Yield: High Alpha & High Mass -> High Result
				//    Formula: Mass * Purity * BaseRatio * Efficiency
				//    Logic: We extract the pure material (Mass * Alpha), apply the process conversion rate,
				//    and then apply the efficiency bonus to minimize slag/waste.
				const float NewMass = OriginalMass * OriginalAlpha * Extension->ConversionRatio * EfficiencyBonus;

				// 3. Quality Yield: Boosted by preservation
				//    We allow the quality to improve relative to the input, rewarding high stability preservation.
				const float NewQuality = FMath::Min(1.0f, OriginalAlpha * EfficiencyBonus);

				// Apply calculated values to the entity
				PhysicalFrag.SetMass(NewMass);
				StatFrag.SetQualityAlpha(NewQuality);

				// Broadcast quality change to game-specific listeners (storage, market, etc.)
				if (UMatterEventSubsystem* EventSys = UMatterEventSubsystem::Get(EntityManager.GetWorld()))
				{
					EventSys->BroadcastQualityChanged(Entity, NewQuality);
				}

				// ✅ NEW: Build FRefinedSpec from Extension
				FRefinedSpec NewSpec = Extension->BuildRefinedSpec(
					OriginalMass, OriginalVolume, OriginalAlpha, EfficiencyBonus);

				// Add FMatterRefinedSpecFragment to entity
				Context.Defer().AddFragment<FMatterRefinedSpecFragment>(Entity);

				// Broadcast refinement completed for game layer to interpret
				if (UMatterEventSubsystem* EventSys = UMatterEventSubsystem::Get(EntityManager.GetWorld()))
				{
					EventSys->BroadcastRefinementCompleted(Entity, NewSpec);
				}

				// TEMPORARY: Keep old transmutation for backward compatibility
				// TODO: Remove in Phase 6 after BlacksmithWorkflow migration
				if (Extension->RefinedResult.IsValid())
				{
					// F2: RefinedResult is a TSoftObjectPtr — resolve on demand so the
					// refinery tree isn't force-loaded with every Core/Transformation asset.
					const UMatterDefinition* NewDefinition = Extension->RefinedResult.LoadSynchronous();

					// Note: Transmutation changes the entity's identity (UMatterDefinition*) but
					// the form tag is read from the new definition's MaterialTag. Listeners that
					// need the new form tag should re-query via EntityManager.GetConstSharedFragment
					// after the deferred command runs (i.e., on the next tick). The Transformation
					// processor handles the form-change broadcast for the common case.

					// Atomic Transmutation - migrate the entity to a new archetype
					// whose shared fragments point to the new refinery extension and
					// matter definition. Both swaps happen in one command so the
					// entity's identity stays consistent across the transition.
					if (NewDefinition && NewDefinition->GetExtension<UMatterRefineryExtension>())
					{
						const UMatterRefineryExtension* NewRefineryExt = NewDefinition->GetExtension<UMatterRefineryExtension>();

						FMatterRefinerySharedFragment NewRefinerySharedFrag;
						NewRefinerySharedFrag.RefineryExtension = NewRefineryExt;
						NewRefinerySharedFrag.EconomicValueMultiplier = NewRefineryExt->TierValueMultiplier;

						FMatterSharedFragment NewMatterSharedFrag;
						NewMatterSharedFrag.MatterDefinition = NewDefinition;

						Context.Defer().PushCommand<FMassCommandTransmuteMatter>(
							Entity,
							FConstSharedStruct::Make(NewRefinerySharedFrag),
							FConstSharedStruct::Make(NewMatterSharedFrag));
					}
					else
					{
						UE_LOG(LogTemp, Warning, TEXT("MatterRefineryProcessor: RefinedResult '%s' could not be loaded or has no UMatterRefineryExtension - cannot transmute entity."),
							*Extension->RefinedResult.ToString());
					}
				}

				// Add complete tag
				Context.Defer().AddTag<FMatterRefineryCompleteTag>(Entity);
			}
		}
	});
}
