// Copyright Teuku. All Rights Reserved.

#include "MatterRefineryEditor.h"
#include "Modules/ModuleManager.h"
#include "MatterDefinitionFactory.h"
#include "MatterRefineryDefinitionFactory.h"
#include "MatterDefinition.h"
#include "Extensions/MatterCoreExtension.h"
#include "Extensions/MatterRefineryExtension.h"

#define LOCTEXT_NAMESPACE "FMatterRefineryEditorModule"

void FMatterRefineryEditorModule::StartupModule()
{
	// Bind to Core Factory delegate for automatic tier generation
	if (!UMatterDefinitionFactory::OnMatterDefinitionCreated.IsBoundToObject(this))
	{
		UMatterDefinitionFactory::OnMatterDefinitionCreated.AddRaw(
			this, 
			&FMatterRefineryEditorModule::OnCoreDefinitionCreated
		);
	}
}

void FMatterRefineryEditorModule::ShutdownModule()
{
	// Unbind delegates
	UMatterDefinitionFactory::OnMatterDefinitionCreated.RemoveAll(this);
}

void FMatterRefineryEditorModule::OnCoreDefinitionCreated(UMatterDefinition* NewDefinition, bool bGenerateNextTier)
{
	UE_LOG(LogTemp, Log, TEXT("[MatterRefinery] OnCoreDefinitionCreated called: %s, bGenerate=%d"), 
		NewDefinition ? *NewDefinition->GetName() : TEXT("NULL"), bGenerateNextTier);
	
	if (!NewDefinition || !bGenerateNextTier)
	{
		return;
	}

	// Process both Raw materials AND Intermediate materials
	// Raw: Ore/Log/Stone -> should NOT directly create Refined (Transformation handles Intermediate)
	// Intermediate: Nugget/Beam/Block -> should create Refined (Ingot/Plank/Polished)
	
	FString TagStr = NewDefinition->MaterialTag.ToString();
	
	// Check if this is an Intermediate form (Nugget, Beam, Block)
	bool bIsIntermediate = TagStr.Contains(TEXT(".Nugget")) || 
						   TagStr.Contains(TEXT(".Beam")) || 
						   TagStr.Contains(TEXT(".Block"));
	
	// For Raw materials, skip (Transformation will handle)
	bool bIsRaw = TagStr.Contains(TEXT(".Ore")) || 
				  TagStr.Contains(TEXT(".Log")) || 
				  TagStr.Contains(TEXT(".Stone")) || 
				  TagStr.Contains(TEXT(".Rock"));

	if (bIsRaw)
	{
		// Don't create Refinery from Raw - Transformation handles Intermediate first
		return;
	}

	if (!bIsIntermediate)
	{
		// Not a valid source for refinement
		return;
	}

	// Skip if already has refinery extension
	if (NewDefinition->HasExtension<UMatterRefineryExtension>())
	{
		return;
	}

	// Create the refined asset (Final tier: Ingot/Plank/Polished)
	UMatterDefinition* RefinedAsset = UMatterRefineryDefinitionFactory::CreateRefinedAsset(
		NewDefinition, 
		NewDefinition->GetOutermost()
	);
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FMatterRefineryEditorModule, MatterRefineryEditor)
