// Copyright Epic Games, Inc. All Rights Reserved.

#include "MatterTransformationDefinitionFactory.h"
#include "MatterDefinition.h"
#include "Extensions/MatterCoreExtension.h"
#include "Extensions/MatterTransformationExtension.h"
#include "AssetToolsModule.h"
#include "IAssetTools.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

// Access to sibling factories
#include "MatterDefinitionFactory.h"
#include "MatterRefineryDefinitionFactory.h"

//=============================================================================
// CONSTRUCTOR
//=============================================================================

UMatterTransformationDefinitionFactory::UMatterTransformationDefinitionFactory()
{
	SupportedClass = UMatterDefinition::StaticClass();
	bCreateNew = false; // Hidden from menu - delegates handle creation automatically
	bEditAfterNew = true;
}

//=============================================================================
// FACTORY OVERRIDES
//=============================================================================

UObject* UMatterTransformationDefinitionFactory::FactoryCreateNew(
	UClass* InClass,
	UObject* InParent,
	FName InName,
	EObjectFlags Flags,
	UObject* Context,
	FFeedbackContext* Warn)
{
	if (GenerationMode == EMatterTransformationGenerationMode::Manual)
	{
		// Create a blank definition with the extension
		UMatterDefinition* NewDefinition = NewObject<UMatterDefinition>(InParent, InClass, InName, Flags);
		if (NewDefinition)
		{
			UMatterTransformationExtension* Ext = NewObject<UMatterTransformationExtension>(NewDefinition, UMatterTransformationExtension::StaticClass(), NAME_None, RF_Transactional);
			NewDefinition->Extensions.Add(Ext);
		}
		return NewDefinition;
	}
	else
	{
		return ProcessGeneration(InClass, InParent, InName, Flags);
	}
}

uint32 UMatterTransformationDefinitionFactory::GetMenuCategories() const
{
	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
	return AssetTools.RegisterAdvancedAssetCategory(FName("Matter"), FText::FromString(TEXT("Matter Transformation")));
}

FText UMatterTransformationDefinitionFactory::GetDisplayName() const
{
	return FText::FromString(TEXT("Transformation Rules (Batch)"));
}

FString UMatterTransformationDefinitionFactory::GetDefaultNewAssetName() const
{
	return TEXT("MD_TransformationRules");
}

//=============================================================================
// GENERATION LOGIC
//=============================================================================

UObject* UMatterTransformationDefinitionFactory::ProcessGeneration(UClass* InClass, UObject* InParent, FName InName, EObjectFlags Flags)
{
	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	UMatterDefinition* LastProcessedAsset = nullptr;

	// GENERATE TRANSFORMATION RULES
	// We scan for "Raw" form assets (Ore, Log, Stone) and attach TransformationRules to them.
	
	TArray<FAssetData> AssetList;
	AssetRegistryModule.Get().GetAssetsByClass(UMatterDefinition::StaticClass()->GetClassPathName(), AssetList, true);

	for (const FAssetData& AssetData : AssetList)
	{
		UMatterDefinition* MatterDef = Cast<UMatterDefinition>(AssetData.GetAsset());
		if (!MatterDef) continue;

		// Skip if already has transformation rules
		if (MatterDef->HasExtension<UMatterTransformationExtension>()) continue;

		// Check if it is a RAW material suitable for transformation start
		FString TagStr = MatterDef->MaterialTag.ToString();
		bool bIsRaw = TagStr.Contains(TEXT(".Ore")) || TagStr.Contains(TEXT(".Log")) || TagStr.Contains(TEXT(".Stone")) || TagStr.Contains(TEXT(".Rock"));
		
		// Alternatively check the Form name via CoreExtension if needed, but Tag is faster here.
		if (!bIsRaw) continue;

		// Generate Rules
		TArray<FTransformationStep> Steps;
		GenerateTransformationSteps(MatterDef->MaterialTag, Steps);

		if (Steps.Num() > 0)
		{
			// Generate Intermediate Assets (Step 1 of Transformation)
			// e.g. MDT_Iron_Nugget
			if (Steps.Num() >= 1)
			{
				CreateIntermediateAsset(MatterDef, Steps[0].FormTag, InParent);
			}

			// Modify existing asset
			MatterDef->Modify();
			
			UMatterTransformationExtension* TransExt = NewObject<UMatterTransformationExtension>(
				MatterDef, UMatterTransformationExtension::StaticClass(), NAME_None, RF_Transactional
			);
			TransExt->TransformationSteps = Steps;
			
			MatterDef->Extensions.Add(TransExt);
			
			// Mark dirty to save
			MatterDef->MarkPackageDirty();
			LastProcessedAsset = MatterDef;
		}
	}

	return LastProcessedAsset;
}

UMatterDefinition* UMatterTransformationDefinitionFactory::CreateIntermediateAsset(UMatterDefinition* SourceDef, const FGameplayTag& FormTag, UObject* InParent)
{
	if (!SourceDef) return nullptr;

	// Extract Material Name
	FString SourceTagStr = SourceDef->MaterialTag.ToString();
	// Material.Metal.Iron.Ore -> Iron
	TArray<FString> Segments;
	SourceTagStr.ParseIntoArray(Segments, TEXT("."), true);
	if (Segments.Num() < 2) return nullptr;
	FString MaterialName = Segments.Last(1); // Second to last is Material Name (Iron) if Last is Ore

	// Determine Form Name from Tag
	FString FormNameStr = FormTag.GetTagName().ToString(); // Form.Industrial.Nugget
	FString FormName = FormNameStr.RightChop(FormNameStr.Find(TEXT("."), ESearchCase::IgnoreCase, ESearchDir::FromEnd) + 1);

	FString AssetName = FString::Printf(TEXT("MDT_%s_%s"), *MaterialName, *FormName);
	
	// Always use base Matter folder structure
	FString PackagePath = FString::Printf(TEXT("/Game/Matter/%s/%s"), *MaterialName, *AssetName);
	
	if (FPackageName::DoesPackageExist(PackagePath)) return nullptr;

	UPackage* AssetPackage = CreatePackage(*PackagePath);
	if (!AssetPackage) return nullptr;
	
	AssetPackage->FullyLoad();
	
	UMatterDefinition* NewDef = NewObject<UMatterDefinition>(
		AssetPackage, UMatterDefinition::StaticClass(), FName(*AssetName), RF_Public | RF_Standalone | RF_Transactional
	);
	
	if (NewDef)
	{
		// New Tag: Material.Metal.Iron.Nugget
		// Construct by replacing last segment of source
		int32 LastDotIndex;
		if (SourceTagStr.FindLastChar('.', LastDotIndex))
		{
			FString NewTagStr = SourceTagStr.Left(LastDotIndex) + TEXT(".") + FormName;
			NewDef->MaterialTag = FGameplayTag::RequestGameplayTag(FName(*NewTagStr), false);
		}
		
		UMatterCoreExtension* SourceCore = SourceDef->GetExtension<UMatterCoreExtension>();
		UMatterCoreExtension* NewCore = NewObject<UMatterCoreExtension>(NewDef);
		
		if (SourceCore)
		{
			// Copy basic physics but adjust for intermediate form
			NewCore->PhysicalInfo = SourceCore->PhysicalInfo;
			NewCore->PhysicalInfo.Mass *= 0.8f; // Nugget/Beam is lighter
			NewCore->PhysicalInfo.MaterialTag = NewDef->MaterialTag;
			
			NewCore->DurabilityRange = SourceCore->DurabilityRange;
			NewCore->BasePriceRange = SourceCore->BasePriceRange;
			NewCore->BasePriceRange.MinValue *= 1.5f; // Value increase
			NewCore->BasePriceRange.MaxValue *= 1.5f;
			
			NewCore->QualityState = SourceCore->QualityState;
		}
		
		NewDef->Extensions.Add(NewCore);
		
		FAssetRegistryModule::AssetCreated(NewDef);
		AssetPackage->MarkPackageDirty();
		
		// Broadcast creation to trigger Refinery generation (Final tier)
		UMatterDefinitionFactory::OnMatterDefinitionCreated.Broadcast(NewDef, true);
		
		return NewDef;
	}
	
	return nullptr;
}

void UMatterTransformationDefinitionFactory::GenerateTransformationSteps(const FGameplayTag& MaterialTag, TArray<FTransformationStep>& OutSteps)
{
	FString TagStr = MaterialTag.ToString(); // e.g. Material.Metal.Iron.Ore
	UE_LOG(LogTemp, Log, TEXT("[TransformationFactory] GenerateTransformationSteps: TagStr = %s"), *TagStr);

	// Determine Category
	FString Domain = TEXT("");
	if (TagStr.Contains(TEXT(".Metal."))) Domain = TEXT("Metal");
	else if (TagStr.Contains(TEXT(".Wood."))) Domain = TEXT("Wood");
	else if (TagStr.Contains(TEXT(".Stone."))) Domain = TEXT("Stone");

	UE_LOG(LogTemp, Log, TEXT("[TransformationFactory] Detected Domain = %s"), *Domain);

	if (Domain.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[TransformationFactory] Domain is empty for tag: %s"), *TagStr);
		return;
	}

	// Build Steps based on Strict 3-State Logic
	// Step 0: Initial State (Implicitly the asset itself, but next step is the first transformation)
	
	// Step 1: Raw -> Intermediate
	FTransformationStep Step1;
	// Form.Industrial.Nugget / Beam / Block
	FString InterForm = (Domain == TEXT("Metal")) ? TEXT("Nugget") : (Domain == TEXT("Wood") ? TEXT("Beam") : TEXT("Block"));
	Step1.FormTag = FGameplayTag::RequestGameplayTag(FName(*FString::Printf(TEXT("Form.Industrial.%s"), *InterForm)));
	Step1.MassLossMultiplier = 0.8f; // Loss during initial processing
	Step1.RequiredAlpha = 0.3f; // Basic purity needed
	OutSteps.Add(Step1);

	// Step 2: Intermediate -> Final
	FTransformationStep Step2;
	// Form.Industrial.Ingot / Plank / Polished
	FString FinalForm = (Domain == TEXT("Metal")) ? TEXT("Ingot") : (Domain == TEXT("Wood") ? TEXT("Plank") : TEXT("Polished"));
	Step2.FormTag = FGameplayTag::RequestGameplayTag(FName(*FString::Printf(TEXT("Form.Industrial.%s"), *FinalForm)));
	Step2.MassLossMultiplier = 0.75f; // Further refinement loss (Net ~0.6 from original)
	Step2.RequiredAlpha = 0.8f; // High purity needed for final form
	OutSteps.Add(Step2);
}
