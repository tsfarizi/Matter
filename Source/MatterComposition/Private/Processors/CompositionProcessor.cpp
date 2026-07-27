// Copyright Epic Games, Inc. All Rights Reserved.

#include "Processors/CompositionProcessor.h"
#include "Fragments/CompositionFragments.h"
#include "Fragments/MatterFragments.h"
#include "Extensions/MatterCompositionExtension.h"
#include "MatterDefinition.h"
#include "MassCommonFragments.h"
#include "MassExecutionContext.h"
#include "MassEntityManager.h"

UCompositionProcessor::UCompositionProcessor()
{
	bAutoRegisterWithProcessingPhases = true;
	ProcessingPhase = EMassProcessingPhase::PrePhysics;
}

void UCompositionProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	CompositionQuery = FMassEntityQuery(EntityManager);

	CompositionQuery.AddRequirement<FCompositionFragment>(EMassFragmentAccess::ReadWrite);
	CompositionQuery.AddTagRequirement<FCompositionTag>(EMassFragmentPresence::All);

	CompositionQuery.RegisterWithProcessor(*this);
}

void UCompositionProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	CompositionQuery.ForEachEntityChunk(Context, [this, &EntityManager](FMassExecutionContext& ChunkContext)
	{
		const int32 NumEntities = ChunkContext.GetNumEntities();
		const TArrayView<FCompositionFragment> CompositionFragments = ChunkContext.GetMutableFragmentView<FCompositionFragment>();

		for (int32 i = 0; i < NumEntities; ++i)
		{
			FCompositionFragment& CompFrag = CompositionFragments[i];
			const FMassEntityHandle Entity = ChunkContext.GetEntity(i);

			// Reset validation state
			CompFrag.bIsValid = true;
			CompFrag.InvalidReason = NAME_None;

			// Get the first part's MatterDefinition to find UMatterCompositionExtension
			const UMatterCompositionExtension* CompExt = nullptr;
			for (const FCompositionSlot& Slot : CompFrag.Slots)
			{
				if (Slot.AssignedPart.IsSet() && EntityManager.IsEntityValid(Slot.AssignedPart))
				{
					const FMatterSharedFragment* SharedMatter = EntityManager.GetSharedFragmentDataPtr<FMatterSharedFragment>(Slot.AssignedPart);
					if (SharedMatter && SharedMatter->IsValid())
					{
						const UMatterDefinition* Def = SharedMatter->GetDefinition();
						if (Def)
						{
							CompExt = Def->GetExtension<UMatterCompositionExtension>();
							if (CompExt)
							{
								break;
							}
						}
					}
				}
			}

			// If no composition extension found, mark as invalid
			if (!CompExt)
			{
				CompFrag.bIsValid = false;
				CompFrag.InvalidReason = FName(TEXT("NoCompositionRules"));
				continue;
			}

			// Validate all required slots are filled
			for (const FCompositionSlot& Slot : CompFrag.Slots)
			{
				if (Slot.bIsRequired && !Slot.AssignedPart.IsSet())
				{
					CompFrag.bIsValid = false;
					CompFrag.InvalidReason = FName(TEXT("MissingRequiredSlot"));
					break;
				}

				if (Slot.AssignedPart.IsSet() && EntityManager.IsEntityValid(Slot.AssignedPart))
				{
					if (!ValidateSlot(Slot.AssignedPart, Slot.RequiredRole, CompExt, EntityManager))
					{
						CompFrag.bIsValid = false;
						CompFrag.InvalidReason = FName(TEXT("SlotValidationFailed"));
						break;
					}
				}
			}

			// Calculate stats if valid
			if (CompFrag.bIsValid)
			{
				CalculateStats(CompFrag, CompExt, EntityManager);
			}
		}
	});
}

bool UCompositionProcessor::ValidateSlot(const FMassEntityHandle& PartEntity,
										 const FGameplayTag& RequiredRole,
										 const UMatterCompositionExtension* CompExt,
										 const FMassEntityManager& EntityManager) const
{
	// Find the role rule for this required role
	const FRoleRule* Rule = CompExt->RoleRules.Find(RequiredRole);
	if (!Rule)
	{
		// No rule defined for this role - assume allowed
		return true;
	}

	if (!Rule->bIsAllowed)
	{
		return false;
	}

	// Get the part's physical properties
	const FMatterPhysicalFragment* PhysFrag = EntityManager.GetFragmentDataPtr<FMatterPhysicalFragment>(PartEntity);
	if (!PhysFrag)
	{
		return false;
	}

	// Check mass requirements
	const float PartMass = PhysFrag->GetMass();
	if (PartMass < Rule->MinMass || PartMass > Rule->MaxMass)
	{
		return false;
	}

	// Check material category
	if (Rule->AllowedMaterialCategories.Num() > 0)
	{
		const FMatterSharedFragment* SharedMatter = EntityManager.GetSharedFragmentDataPtr<FMatterSharedFragment>(PartEntity);
		if (SharedMatter && SharedMatter->IsValid())
		{
			const UMatterDefinition* Def = SharedMatter->GetDefinition();
			if (Def)
			{
				bool bHasValidCategory = false;
				for (const FGameplayTag& AllowedCategory : Rule->AllowedMaterialCategories)
				{
					if (Def->MaterialTag.MatchesTag(AllowedCategory))
					{
						bHasValidCategory = true;
						break;
					}
				}
				if (!bHasValidCategory)
				{
					return false;
				}
			}
		}
	}

	return true;
}

void UCompositionProcessor::CalculateStats(FCompositionFragment& CompFrag,
										   const UMatterCompositionExtension* CompExt,
										   const FMassEntityManager& EntityManager) const
{
	// Clear existing stats
	CompFrag.CalculatedStats.Empty();

	// Apply compatibility rule modifiers
	for (const FCompatibilityRule& CompatRule : CompExt->CompatibilityRules)
	{
		if (!CompatRule.bIsCompatible)
		{
			continue;
		}

		// Check if both roles are present in the composition
		bool bHasRoleA = false;
		bool bHasRoleB = false;

		for (const FCompositionSlot& Slot : CompFrag.Slots)
		{
			if (Slot.RequiredRole == CompatRule.RoleA)
			{
				bHasRoleA = true;
			}
			if (Slot.RequiredRole == CompatRule.RoleB)
			{
				bHasRoleB = true;
			}
		}

		// Apply stat modifiers if both roles are present
		if (bHasRoleA && bHasRoleB)
		{
			for (const auto& StatPair : CompatRule.StatModifiers)
			{
				float& ExistingValue = CompFrag.CalculatedStats.FindOrAdd(StatPair.Key, 0.0f);
				ExistingValue += StatPair.Value;
			}
		}
	}
}
