// Copyright Epic Games, Inc. All Rights Reserved.

#include "Traits/MatterTrait.h"
#include "MassEntityTemplateRegistry.h"
#include "MatterDefinition.h"
#include "MatterExtension.h"
#include "Fragments/MatterFragments.h"
#include "StructUtils/InstancedStruct.h"

void UMatterTrait::BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const
{
	// Validate template
	if (!MatterTemplate)
	{
		UE_LOG(LogTemp, Warning, TEXT("UMatterTrait::BuildTemplate - MatterTemplate is null!"));
		return;
	}

	// === 1. Register Shared Fragment (Essence) ===
	// All entities of same type share reference to MatterDefinition
	FMatterSharedFragment SharedFragment;
	SharedFragment.MatterDefinition = MatterTemplate;
	
	FConstSharedStruct SharedFragmentStruct = FConstSharedStruct::Make(SharedFragment);
	BuildContext.AddConstSharedFragment(SharedFragmentStruct);

	// === 2. Polymorphic Extension Baking ===
	// Iterate semua ekstensi dan biarkan masing-masing mendaftarkan fragmentnya
	for (const TObjectPtr<UMatterExtension>& Extension : MatterTemplate->Extensions)
	{
		if (Extension)
		{
			Extension->Bake(BuildContext);
		}
	}
	
	// Trait tidak perlu tahu detail implementasi ekstensi.
	// Setiap ekstensi bertanggung jawab untuk:
	// - Mendaftarkan fragment spesifiknya
	// - Mendaftarkan tag yang diperlukan
	// - Mengatur state awal berdasarkan propertinya
}
