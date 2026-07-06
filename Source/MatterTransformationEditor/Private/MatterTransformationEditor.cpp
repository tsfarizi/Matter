// Copyright Teuku. All Rights Reserved.

#include "MatterTransformationEditor.h"
#include "Modules/ModuleManager.h"
#include "MatterDefinitionFactory.h"
#include "MatterTransformationDefinitionFactory.h"
#include "MatterDefinition.h"
#include "Extensions/MatterTransformationExtension.h"

#define LOCTEXT_NAMESPACE "FMatterTransformationEditorModule"

void FMatterTransformationEditorModule::StartupModule()
{
	// Bind to Core Factory delegate for automatic tier generation
	if (!UMatterDefinitionFactory::OnMatterDefinitionCreated.IsBoundToObject(this))
	{
		UMatterDefinitionFactory::OnMatterDefinitionCreated.AddRaw(
			this, 
			&FMatterTransformationEditorModule::OnCoreDefinitionCreated
		);
	}
}

void FMatterTransformationEditorModule::ShutdownModule()
{
	// Unbind delegates
	UMatterDefinitionFactory::OnMatterDefinitionCreated.RemoveAll(this);
}

void FMatterTransformationEditorModule::OnCoreDefinitionCreated(UMatterDefinition* NewDefinition, bool bGenerateNextTier)
{
	UE_LOG(LogTemp, Log, TEXT("[MatterTransformation] OnCoreDefinitionCreated called: %s, bGenerate=%d"), 
		NewDefinition ? *NewDefinition->GetName() : TEXT("NULL"), bGenerateNextTier);
	
	if (!NewDefinition || !bGenerateNextTier)
	{
		return;
	}

	// Only process Raw materials (Ore, Log, Stone/Rock)
	FString TagStr = NewDefinition->MaterialTag.ToString();
	bool bIsRaw = TagStr.Contains(TEXT(".Ore")) || 
				  TagStr.Contains(TEXT(".Log")) || 
				  TagStr.Contains(TEXT(".Stone")) || 
				  TagStr.Contains(TEXT(".Rock"));
	
	if (!bIsRaw)
	{
		return;
	}

	// Skip if already has transformation extension
	if (NewDefinition->HasExtension<UMatterTransformationExtension>())
	{
		return;
	}

	// Generate transformation steps
	TArray<FTransformationStep> Steps;
	UMatterTransformationDefinitionFactory::GenerateTransformationSteps(
		NewDefinition->MaterialTag, 
		Steps
	);

	if (Steps.Num() > 0)
	{
		// Create Intermediate Asset (Nugget/Beam/Block)
		if (Steps.Num() >= 1)
		{
			UMatterTransformationDefinitionFactory::CreateIntermediateAsset(
				NewDefinition, 
				Steps[0].FormTag, 
				NewDefinition->GetOutermost()
			);
		}

		// Add Transformation Extension to the Raw material
		NewDefinition->Modify();
		
		UMatterTransformationExtension* TransExt = NewObject<UMatterTransformationExtension>(
			NewDefinition, 
			UMatterTransformationExtension::StaticClass(), 
			NAME_None, 
			RF_Transactional
		);
		
		if (TransExt)
		{
			TransExt->TransformationSteps = Steps;
			NewDefinition->Extensions.Add(TransExt);
			NewDefinition->MarkPackageDirty();
		}
	}
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FMatterTransformationEditorModule, MatterTransformationEditor)
