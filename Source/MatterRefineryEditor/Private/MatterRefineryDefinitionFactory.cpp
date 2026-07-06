// Copyright Epic Games, Inc. All Rights Reserved.

#include "MatterRefineryDefinitionFactory.h"
#include "MatterDefinition.h"
#include "Extensions/MatterCoreExtension.h"
#include "Extensions/MatterRefineryExtension.h"
#include "AssetToolsModule.h"
#include "IAssetTools.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UObject/Package.h"
#include "MatterDefinitionFactory.h" // Access to Core Factory for helpers

//=============================================================================
// CONSTRUCTOR
//=============================================================================

UMatterRefineryDefinitionFactory::UMatterRefineryDefinitionFactory()
{
	SupportedClass = UMatterDefinition::StaticClass();
	bCreateNew = false; // Hidden from menu - delegates handle creation automatically
	bEditAfterNew = true;
}

//=============================================================================
// FACTORY OVERRIDES
//=============================================================================

UObject* UMatterRefineryDefinitionFactory::FactoryCreateNew(
	UClass* InClass,
	UObject* InParent,
	FName InName,
	EObjectFlags Flags,
	UObject* Context,
	FFeedbackContext* Warn)
{
	// Batch Refinery Generation Mode
	if (GenerationMode == EMatterRefineryGenerationMode::GenerateRefineryAssets)
	{
		UMatterDefinition* FirstAsset = nullptr;
		
		FString BasePath = TEXT("/Game/MatterDefinitions/Refined");
		if (InParent)
		{
			BasePath = FPackageName::GetLongPackagePath(InParent->GetOutermost()->GetName());
			// If parent is not already "Refined", subfolder it
			if (!BasePath.EndsWith(TEXT("/Refined")))
			{
				BasePath /= TEXT("Refined");
			}
		}
		
		// Force refresh asset registry to find all intermediate assets
		FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
		AssetRegistryModule.Get().ScanPathsSynchronous({ "/Game" }, true);
		
		TArray<FMatterRefineryDefinitionData> AllPresets = GetAllPresets();
		
		for (const FMatterRefineryDefinitionData& PresetData : AllPresets)
		{
			FString AssetName = FString::Printf(TEXT("MDR_%s"), *PresetData.GetAssetName());
			FString SubFolder = PresetData.BaseData.MaterialName.ToString();
			FString PackagePath = BasePath / SubFolder / AssetName;
			
			if (FPackageName::DoesPackageExist(PackagePath)) continue;

			UPackage* AssetPackage = CreatePackage(*PackagePath);
			if (!AssetPackage) continue;
			
			AssetPackage->FullyLoad();
			
			UMatterDefinition* NewDefinition = NewObject<UMatterDefinition>(
				AssetPackage,
				InClass,
				FName(*AssetName),
				RF_Public | RF_Standalone | RF_Transactional
			);
			
			if (NewDefinition)
			{
				NewDefinition->MaterialTag = PresetData.BaseData.MaterialTag;
				
				UMatterCoreExtension* CoreExtension = NewObject<UMatterCoreExtension>(NewDefinition);
				UMatterRefineryExtension* RefineryExtension = NewObject<UMatterRefineryExtension>(NewDefinition);
				
				if (CoreExtension && RefineryExtension)
				{
					ApplyPresetToExtensions(CoreExtension, RefineryExtension, PresetData);
					NewDefinition->Extensions.Add(CoreExtension);
					NewDefinition->Extensions.Add(RefineryExtension);
				}
				
				FAssetRegistryModule::AssetCreated(NewDefinition);
				AssetPackage->MarkPackageDirty();
				
				if (!FirstAsset) FirstAsset = NewDefinition;
			}
		}
		
		return FirstAsset;
	}
	else // Manual Mode
	{
		// Single asset creation (Custom or Fallback)
		FMatterRefineryDefinitionData PresetData = GetPresetData(PresetType);
		
		if (PresetData.BaseData.MaterialName.IsNone())
		{
			PresetData.BaseData.MaterialName = InName;
		}

		UMatterDefinition* NewDefinition = NewObject<UMatterDefinition>(InParent, InClass, InName, Flags);
		
		if (NewDefinition)
		{
			NewDefinition->MaterialTag = PresetData.BaseData.MaterialTag;
			
			UMatterCoreExtension* CoreExtension = NewObject<UMatterCoreExtension>(NewDefinition);
			UMatterRefineryExtension* RefineryExtension = NewObject<UMatterRefineryExtension>(NewDefinition);
			
			if (CoreExtension && RefineryExtension)
			{
				ApplyPresetToExtensions(CoreExtension, RefineryExtension, PresetData);
				NewDefinition->Extensions.Add(CoreExtension);
				NewDefinition->Extensions.Add(RefineryExtension);
			}
		}
		
		return NewDefinition;
	}
}

UMatterDefinition* UMatterRefineryDefinitionFactory::CreateRefinedAsset(UMatterDefinition* SourceDef, UObject* InParent)
{
	if (!SourceDef) return nullptr;
	
	// Check if already refined
	if (SourceDef->HasExtension<UMatterRefineryExtension>()) return nullptr;

	FMatterRefineryDefinitionData RefinedData;
	if (!CreateRefinedDataFromDefinition(SourceDef, RefinedData)) return nullptr;

	FString AssetName = FString::Printf(TEXT("MDR_%s"), *RefinedData.GetAssetName());
	
	// Always use base Matter folder structure
	FString MaterialName = RefinedData.BaseData.MaterialName.ToString();
	FString PackagePath = FString::Printf(TEXT("/Game/Matter/%s/%s"), *MaterialName, *AssetName);
	
	if (FPackageName::DoesPackageExist(PackagePath)) return nullptr;

	UPackage* AssetPackage = CreatePackage(*PackagePath);
	if (!AssetPackage) return nullptr;
	
	AssetPackage->FullyLoad();
	
	UMatterDefinition* NewDefinition = NewObject<UMatterDefinition>(
		AssetPackage,
		UMatterDefinition::StaticClass(),
		FName(*AssetName),
		RF_Public | RF_Standalone | RF_Transactional
	);
	
	if (NewDefinition)
	{
		NewDefinition->MaterialTag = RefinedData.BaseData.MaterialTag;
		
		UMatterCoreExtension* CoreExtension = NewObject<UMatterCoreExtension>(NewDefinition);
		UMatterRefineryExtension* RefineryExtension = NewObject<UMatterRefineryExtension>(NewDefinition);
		
		if (CoreExtension && RefineryExtension)
		{
			ApplyPresetToExtensions(CoreExtension, RefineryExtension, RefinedData);
			NewDefinition->Extensions.Add(CoreExtension);
			NewDefinition->Extensions.Add(RefineryExtension);
		}
		
		FAssetRegistryModule::AssetCreated(NewDefinition);
		AssetPackage->MarkPackageDirty();
		
		return NewDefinition;
	}
	
	return nullptr;
}

uint32 UMatterRefineryDefinitionFactory::GetMenuCategories() const
{
	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
	return AssetTools.RegisterAdvancedAssetCategory(FName("Matter"), FText::FromString(TEXT("Refined Matter")));
}

FText UMatterRefineryDefinitionFactory::GetDisplayName() const
{
	return FText::FromString(TEXT("Refined Matter Definition"));
}

FString UMatterRefineryDefinitionFactory::GetDefaultNewAssetName() const
{
	return TEXT("MDR_RefinedMaterial");
}

//=============================================================================
// PRESET DATA
//=============================================================================

FMatterRefineryDefinitionData UMatterRefineryDefinitionFactory::GetPresetData(EMatterRefineryPresetType InPresetType)
{
	// Default to empty custom data
	FMatterRefineryDefinitionData EmptyData;
	EmptyData.BaseData.MaterialName = FName("Custom");
	EmptyData.BaseData.FormName = FName("Refined");
	return EmptyData;
}

TArray<FMatterRefineryDefinitionData> UMatterRefineryDefinitionFactory::GetAllPresets()
{
	TArray<FMatterRefineryDefinitionData> Presets;
	
	// Scan Asset Registry for all UMatterDefinition assets
	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	TArray<FAssetData> AssetList;
	
	AssetRegistryModule.Get().GetAssetsByClass(UMatterDefinition::StaticClass()->GetClassPathName(), AssetList, true);
	
	for (const FAssetData& AssetData : AssetList)
	{
		UMatterDefinition* MatterDef = Cast<UMatterDefinition>(AssetData.GetAsset());
		if (!MatterDef)
		{
			continue;
		}
		
		FMatterRefineryDefinitionData RefinedData;
		if (CreateRefinedDataFromDefinition(MatterDef, RefinedData))
		{
			Presets.Add(RefinedData);
		}
	}
	
	return Presets;
}

//=============================================================================
// INTERNAL HELPERS
//=============================================================================

void UMatterRefineryDefinitionFactory::ApplyPresetToExtensions(
	UMatterCoreExtension* CoreExtension,
	UMatterRefineryExtension* RefineryExtension,
	const FMatterRefineryDefinitionData& PresetData)
{
	if (CoreExtension)
	{
		CoreExtension->PhysicalInfo = PresetData.BaseData.PhysicalInfo;
		CoreExtension->DurabilityRange = PresetData.BaseData.DurabilityRange;
		CoreExtension->InitialDurabilityPercent = 1.0f;
		CoreExtension->BasePriceRange = PresetData.BaseData.BasePriceRange;
		CoreExtension->QualityState = PresetData.BaseData.QualityState;
		CoreExtension->InitialQualityAlpha = 1.0f;
	}
	
	if (RefineryExtension)
	{
		RefineryExtension->RefinementTier = PresetData.RefinementTier;
		RefineryExtension->FormTag = PresetData.BaseData.FormTag;
		RefineryExtension->StabilityThreshold = PresetData.StabilityThreshold;
		RefineryExtension->ConversionRatio = PresetData.ConversionRatio;
		RefineryExtension->TierValueMultiplier = PresetData.TierValueMultiplier;
	}
}

bool UMatterRefineryDefinitionFactory::CreateRefinedDataFromDefinition(
	const UMatterDefinition* SourceDefinition,
	FMatterRefineryDefinitionData& OutData)
{
	if (!SourceDefinition)
	{
		return false;
	}
	
	// Check if this is already a refined material or invalid
	// We skip if it has a Refinery Extension to avoid infinite recursion/re-refining
	if (SourceDefinition->HasExtension<UMatterRefineryExtension>())
	{
		return false;
	}

	// Get the Core Extension to access physical properties
	const UMatterCoreExtension* CoreExt = SourceDefinition->GetExtension<UMatterCoreExtension>();
	if (!CoreExt)
	{
		return false;
	}
	
	FGameplayTag SourceTag = SourceDefinition->MaterialTag;
	FString TagString = SourceTag.ToString();
	
	// Determine Refined Form based on Source Tag
	// We process INTERMEDIATE forms (Nugget, Beam, Block) to create FINAL forms (Ingot, Plank, Polished)
	FName RefinedFormName;
	FGameplayTag RefinementTierTag;
	float ValueMultiplier = 1.0f;
	float ConversionRatio = 1.0f;
	float StabilityThreshold = 0.5f;

	// Check if source is an intermediate material type
	bool bIsIntermediate = TagString.Contains(TEXT(".Nugget")) || 
						   TagString.Contains(TEXT(".Beam")) || 
						   TagString.Contains(TEXT(".Block"));

	if (!bIsIntermediate)
	{
		// Not an intermediate form, cannot refine
		return false;
	}

	// Tag analysis: e.g. Material.Metal.Iron.Nugget -> Ingot
	if (SourceTag.MatchesTag(FGameplayTag::RequestGameplayTag(FName("Material.Metal"))))
	{
		RefinedFormName = FName("Ingot");
		RefinementTierTag = FGameplayTag::RequestGameplayTag(FName("Refinery.Tier.Ingot"), false);
		ValueMultiplier = 2.0f;
		ConversionRatio = 0.75f; // Net 0.6 from Raw (0.8 * 0.75)
		StabilityThreshold = 0.8f;
	}
	else if (SourceTag.MatchesTag(FGameplayTag::RequestGameplayTag(FName("Material.Wood"))))
	{
		RefinedFormName = FName("Plank");
		RefinementTierTag = FGameplayTag::RequestGameplayTag(FName("Refinery.Tier.Plank"), false);
		ValueMultiplier = 1.5f;
		ConversionRatio = 0.9f;
		StabilityThreshold = 0.6f;
	}
	else if (SourceTag.MatchesTag(FGameplayTag::RequestGameplayTag(FName("Material.Stone"))))
	{
		RefinedFormName = FName("Polished");
		RefinementTierTag = FGameplayTag::RequestGameplayTag(FName("Refinery.Tier.Polished"), false);
		ValueMultiplier = 1.8f;
		ConversionRatio = 0.8f;
		StabilityThreshold = 0.7f;
	}
	else
	{
		// Not a supported material type
		return false;
	}
	
	// Extract Material Name from tag
	// Material.Metal.Iron.Nugget -> Iron
	TArray<FString> TagSegments;
	TagString.ParseIntoArray(TagSegments, TEXT("."), true);
	if (TagSegments.Num() < 3)
	{
		return false;
	}
	
	// For tag Material.Metal.Iron.Nugget: [Material, Metal, Iron, Nugget]
	// Material name is at index 2
	FString MaterialNameStr = TagSegments[2];
	FName MaterialName = FName(*MaterialNameStr);

	// Construct Refined Data
	OutData.BaseData.MaterialName = MaterialName;
	OutData.BaseData.FormName = RefinedFormName;
	
	// New Tag: Material.Metal.Iron.Ingot (replace Nugget with Ingot)
	int32 LastDotIndex;
	if (TagString.FindLastChar('.', LastDotIndex))
	{
		FString NewTagString = TagString.Left(LastDotIndex) + TEXT(".") + RefinedFormName.ToString();
		OutData.BaseData.MaterialTag = FGameplayTag::RequestGameplayTag(FName(*NewTagString), false);
	}
	
	// Form Tag: Form.Industrial.Ingot
	OutData.BaseData.FormTag = FGameplayTag::RequestGameplayTag(
		FName(*FString::Printf(TEXT("Form.Industrial.%s"), *RefinedFormName.ToString())), false);
	
	// Copy Physics/Economy from Source
	OutData.BaseData.PhysicalInfo = CoreExt->PhysicalInfo;
	OutData.BaseData.PhysicalInfo.MaterialTag = OutData.BaseData.MaterialTag; // Update material tag to refined one
	OutData.BaseData.PhysicalInfo.Mass *= ConversionRatio; // Further mass reduction
	
	OutData.BaseData.DurabilityRange = CoreExt->DurabilityRange;
	OutData.BaseData.BasePriceRange = CoreExt->BasePriceRange;
	
	// Apply Value Multiplier to Price (relative to intermediate, not raw)
	OutData.BaseData.BasePriceRange.MinValue *= ValueMultiplier;
	OutData.BaseData.BasePriceRange.MaxValue *= ValueMultiplier;
	
	OutData.BaseData.QualityState = CoreExt->QualityState;
	
	// Refinery Params
	OutData.RefinementTier = RefinementTierTag;
	OutData.StabilityThreshold = StabilityThreshold;
	OutData.ConversionRatio = ConversionRatio;
	OutData.TierValueMultiplier = ValueMultiplier;

	return true;
}
