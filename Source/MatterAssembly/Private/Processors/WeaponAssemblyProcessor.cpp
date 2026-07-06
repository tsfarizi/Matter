// Copyright Teuku. All Rights Reserved.

#include "Processors/WeaponAssemblyProcessor.h"
#include "Fragments/WeaponAssemblyFragments.h"
#include "Fragments/MatterFragments.h"
#include "MassCommonFragments.h"
#include "MassExecutionContext.h"
#include "MassEntityManager.h"
#include "MatterDefinition.h"
#include "MatterTagLibrary.h"
#include "Extensions/MatterCoreExtension.h"
#include "Extensions/MatterAssemblyExtension.h"

UWeaponAssemblyProcessor::UWeaponAssemblyProcessor()
{
	bAutoRegisterWithProcessingPhases = true;
	ExecutionOrder.ExecuteAfter.Add(FName("MatterRefineryProcessor"));
	ProcessingPhase = EMassProcessingPhase::PrePhysics; 
}

void UWeaponAssemblyProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	if (!bQueryConfigured)
	{
		WeaponQuery.AddRequirement<FWeaponAssemblyFragment>(EMassFragmentAccess::ReadWrite);
		WeaponQuery.AddTagRequirement<FWeaponTag>(EMassFragmentPresence::All);
		WeaponQuery.RegisterWithProcessor(*this);
		bQueryConfigured = true;
	}

	WeaponQuery.ForEachEntityChunk(Context, [this, &EntityManager](FMassExecutionContext& ChunkContext)
	{
		const TArrayView<FWeaponAssemblyFragment> AssemblyFragments = ChunkContext.GetMutableFragmentView<FWeaponAssemblyFragment>();
		
		const int32 NumEntities = ChunkContext.GetNumEntities();
		for (int32 i = 0; i < NumEntities; ++i)
		{
			FWeaponAssemblyFragment& Assembly = AssemblyFragments[i];
			FMassEntityHandle WeaponEntity = ChunkContext.GetEntity(i);

			// --- Task 5: Keamanan Handle ---
			// Validate Parts Existence
			if (!EntityManager.IsEntityValid(Assembly.HeadPart) || !EntityManager.IsEntityValid(Assembly.HiltPart))
			{
				ChunkContext.Defer().RemoveTag<FWeaponTag>(WeaponEntity);
				continue;
			}

			// Access Head Data
			const FMatterPhysicalFragment* HeadPhys = EntityManager.GetFragmentDataPtr<FMatterPhysicalFragment>(Assembly.HeadPart);
			const FMatterStatFragment* HeadStats = EntityManager.GetFragmentDataPtr<FMatterStatFragment>(Assembly.HeadPart);
			const FMatterSharedFragment* HeadShared = EntityManager.GetSharedFragmentDataPtr<FMatterSharedFragment>(Assembly.HeadPart);

			// Access Hilt Data
			const FMatterPhysicalFragment* HiltPhys = EntityManager.GetFragmentDataPtr<FMatterPhysicalFragment>(Assembly.HiltPart);
			const FMatterSharedFragment* HiltShared = EntityManager.GetSharedFragmentDataPtr<FMatterSharedFragment>(Assembly.HiltPart);

			// Strict Data Validation
			if (!HeadPhys || !HeadStats || !HeadShared || !HeadShared->IsValid() || !HiltPhys || !HiltShared || !HiltShared->IsValid())
			{
				ChunkContext.Defer().RemoveTag<FWeaponTag>(WeaponEntity);
				continue;
			}

			const UMatterDefinition* HeadDef = HeadShared->GetDefinition();
			const UMatterDefinition* HiltDef = HiltShared->GetDefinition();

			// Retrieve Extensions
			const UMatterAssemblyExtension* AssemblyExt = HeadDef->GetExtension<UMatterAssemblyExtension>();
			const UMatterCoreExtension* CoreExt = HeadDef->GetExtension<UMatterCoreExtension>();

			if (!AssemblyExt || !CoreExt)
			{
				// Material missing required extensions for weapon assembly
				ChunkContext.Defer().RemoveTag<FWeaponTag>(WeaponEntity);
				continue;
			}

			// --- Task 3: Logika Validasi Perakitan (Assembly Gate) ---
			
			const FAssemblyRule* Rule = AssemblyExt->AllowedForms.Find(Assembly.FormTag);
			
			if (!Rule || !Rule->bIsAllowed)
			{
				// Identity Check Failed: This material cannot be this form.
				ChunkContext.Defer().RemoveTag<FWeaponTag>(WeaponEntity);
				continue;
			}

			float TotalMass = HeadPhys->GetMass() + HiltPhys->GetMass();

			// Mass Requirement Check
			if (TotalMass < Rule->MassRequirement)
			{
				// Not enough material to form a valid weapon
				ChunkContext.Defer().RemoveTag<FWeaponTag>(WeaponEntity);
				continue;
			}

			// --- Task 1: Integrasi Statistik Murni ---
			
			// 1. Get Quality Alpha from actual fragment state
			float HeadQualityAlpha = HeadStats->GetQualityAlpha();

			// 2. Get Hardness from Core Extension (Intrinsic Property)
			float MaterialHardness = CoreExt->MaterialHardness;

			// 3. Calculate Damage
			Assembly.CalculatedDamage = HeadPhys->GetMass() * HeadQualityAlpha * MaterialHardness;

			// --- Task 2: Validasi Trait & Durabilitas ---
			
			float BaseDurability = 100.0f; 
			float DurabilityPenalty = 0.0f;

			// Check for Brittle Trait in the Assembly Rules/Traits
			if (Rule->TraitTags.HasTag(FGameplayTag::RequestGameplayTag(UMatterTagLibrary::Trait_Material_Brittle)))
			{
				const UMatterAssemblyExtension* HiltAssemblyExt = HiltDef->GetExtension<UMatterAssemblyExtension>();
				bool bHasDamping = false;

				if (HiltAssemblyExt)
				{
					// Check Hilt's Assembly traits for the "Hilt" form.
					const FAssemblyRule* HiltRule = HiltAssemblyExt->AllowedForms.Find(FGameplayTag::RequestGameplayTag(UMatterTagLibrary::Form_Component_Hilt));
					if (HiltRule && HiltRule->TraitTags.HasTag(FGameplayTag::RequestGameplayTag(UMatterTagLibrary::Trait_VibrationDamping)))
					{
						bHasDamping = true;
					}
				}

				if (!bHasDamping)
				{
					DurabilityPenalty += 0.4f; // 40% penalty for brittle material on rigid hilt
				}
			}

			// Apply Penalty
			Assembly.CalculatedDurability = BaseDurability * (1.0f - DurabilityPenalty);
		}
	});
}
