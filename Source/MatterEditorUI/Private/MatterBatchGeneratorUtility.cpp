// Copyright Teuku. All Rights Reserved.

#include "MatterBatchGeneratorUtility.h"
#include "MaterialEnumHelper.h"
#include "MatterDefinitionFactory.h"
#include "MatterTransformationDefinitionFactory.h"
#include "MatterRefineryDefinitionFactory.h"
#include "MatterDefinition.h"
#include "Extensions/MatterCoreExtension.h"
#include "Extensions/MatterTransformationExtension.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Modules/ModuleManager.h"
#include "HAL/PlatformProcess.h"

void UMatterBatchGeneratorUtility::GenerateAllTiers(const TSet<FName>& SelectedMaterials)
{
	if (SelectedMaterials.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[MatterBatchGenerator] No materials selected"));
		return;
	}

	EnsureModulesLoaded();
	UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] Starting GenerateAllTiers for %d materials"), SelectedMaterials.Num());
	UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] === PHASE 1: Creating all MD (Core) assets ==="));
	
	// Phase 1: Create all MD (Core) assets
	TMap<FName, UMatterDefinition*> CoreAssets;
	for (const FName& MaterialName : SelectedMaterials)
	{
		EMatterPresetType PresetType;
		if (!FMaterialEnumHelper::NameToPresetType(MaterialName, PresetType))
		{
			UE_LOG(LogTemp, Warning, TEXT("[MatterBatchGenerator] Unknown material: %s"), *MaterialName.ToString());
			continue;
		}

		UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] Processing MD for: %s"), *MaterialName.ToString());

		UMatterDefinition* CoreDef = CreateCoreAsset(PresetType);
		if (!CoreDef)
		{
			UE_LOG(LogTemp, Error, TEXT("[MatterBatchGenerator] Failed to create Core for %s"), *MaterialName.ToString());
			continue;
		}
		
		CoreAssets.Add(MaterialName, CoreDef);
		UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] ✓ MD created: %s (Tag: %s)"), *MaterialName.ToString(), *CoreDef->MaterialTag.ToString());
	}
	
	UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] === PHASE 2: Creating all MDT (Transformation) assets ==="));
	
	// Phase 2: Create all MDT (Transformation) assets
	TMap<FName, UMatterDefinition*> TransformAssets;
	for (const auto& Pair : CoreAssets)
	{
		const FName& MaterialName = Pair.Key;
		UMatterDefinition* CoreDef = Pair.Value;
		
		UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] Processing MDT for: %s"), *MaterialName.ToString());
		
		UMatterDefinition* TransformDef = CreateTransformationAsset(CoreDef);
		if (!TransformDef)
		{
			UE_LOG(LogTemp, Error, TEXT("[MatterBatchGenerator] Failed to create Transformation for %s"), *MaterialName.ToString());
			continue;
		}
		
		TransformAssets.Add(MaterialName, TransformDef);
		UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] ✓ MDT created: %s"), *MaterialName.ToString());
	}
	
	UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] === PHASE 3: Creating all MDR (Refinery) assets ==="));
	
	// Phase 3: Create all MDR (Refinery) assets
	for (const auto& Pair : TransformAssets)
	{
		const FName& MaterialName = Pair.Key;
		UMatterDefinition* TransformDef = Pair.Value;
		
		UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] Processing MDR for: %s"), *MaterialName.ToString());
		
		UMatterDefinition* RefineryDef = CreateRefineryAsset(TransformDef);
		if (!RefineryDef)
		{
			UE_LOG(LogTemp, Error, TEXT("[MatterBatchGenerator] Failed to create Refinery for %s"), *MaterialName.ToString());
			continue;
		}
		
		UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] ✓ MDR created: %s"), *MaterialName.ToString());
		UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] ✓ Complete 3-tier pipeline for %s"), *MaterialName.ToString());
	}

	UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] === GenerateAllTiers COMPLETE ==="));
	UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] Summary: %d MD, %d MDT, %d MDR assets created"), 
		CoreAssets.Num(), TransformAssets.Num(), TransformAssets.Num());
}

void UMatterBatchGeneratorUtility::GenerateCoreOnly(const TSet<FName>& SelectedMaterials)
{
	if (SelectedMaterials.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[MatterBatchGenerator] No materials selected"));
		return;
	}

	UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] Starting GenerateCoreOnly for %d materials"), SelectedMaterials.Num());

	for (const FName& MaterialName : SelectedMaterials)
	{
		EMatterPresetType PresetType;
		if (!FMaterialEnumHelper::NameToPresetType(MaterialName, PresetType))
		{
			UE_LOG(LogTemp, Warning, TEXT("[MatterBatchGenerator] Unknown material: %s"), *MaterialName.ToString());
			continue;
		}

		UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] Creating Core for: %s"), *MaterialName.ToString());

		UMatterDefinition* CoreDef = CreateCoreAsset(PresetType);
		if (!CoreDef)
		{
			UE_LOG(LogTemp, Error, TEXT("[MatterBatchGenerator] Failed to create Core for %s"), *MaterialName.ToString());
			continue;
		}

		UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] ✓ Core created for %s"),  *MaterialName.ToString());
	}

	UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] GenerateCoreOnly complete!"));
}

void UMatterBatchGeneratorUtility::EnsureModulesLoaded()
{
	FModuleManager& ModuleManager = FModuleManager::Get();

	if (!ModuleManager.IsModuleLoaded("MatterTransformationEditor"))
	{
		ModuleManager.LoadModule("MatterTransformationEditor");
		UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] Loaded MatterTransformationEditor module"));
	}

	if (!ModuleManager.IsModuleLoaded("MatterRefineryEditor"))
	{
		ModuleManager.LoadModule("MatterRefineryEditor");
		UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] Loaded MatterRefineryEditor module"));
	}

	FPlatformProcess::Sleep(0.05f);
}

bool UMatterBatchGeneratorUtility::NameToPresetType(const FName& MaterialName, EMatterPresetType& OutPresetType)
{
	return FMaterialEnumHelper::NameToPresetType(MaterialName, OutPresetType);
}

UMatterDefinition* UMatterBatchGeneratorUtility::CreateCoreAsset(EMatterPresetType PresetType)
{
	FName FormName;
	
	// Determine category and form by enum range
	uint8 EnumValue = static_cast<uint8>(PresetType);
	if (EnumValue >= static_cast<uint8>(EMatterPresetType::Iron) && 
		EnumValue <= static_cast<uint8>(EMatterPresetType::Platinum))
	{
		FormName = TEXT("Ore");
	}
	else if (EnumValue >= static_cast<uint8>(EMatterPresetType::Oak) && 
			 EnumValue <= static_cast<uint8>(EMatterPresetType::Cadamba))
	{
		FormName = TEXT("Log");
	}
	else if (EnumValue >= static_cast<uint8>(EMatterPresetType::Granite) && 
			 EnumValue <= static_cast<uint8>(EMatterPresetType::Obsidian))
	{
		FormName = TEXT("Stone");
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[MatterBatchGenerator] Unknown preset type"));
		return nullptr;
	}

	FMatterDefinitionData Data = UMatterDefinitionFactory::CreateMaterialDataWithForm(PresetType, FormName);
	
	UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] CreateCoreAsset: Data.MaterialTag = %s"), *Data.MaterialTag.ToString());
	UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] CreateCoreAsset: Data.MaterialName = %s"), *Data.MaterialName.ToString());

	FString MaterialPath = FString::Printf(TEXT("/Game/Matter/%s"), *Data.MaterialName.ToString());
	FString AssetName = FString::Printf(TEXT("MD_%s_%s"), *Data.MaterialName.ToString(), *FormName.ToString());
	FString PackageName = FString::Printf(TEXT("%s/%s"), *MaterialPath, *AssetName);

	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	FAssetData ExistingAsset = AssetRegistryModule.Get().GetAssetByObjectPath(FSoftObjectPath(*FString::Printf(TEXT("%s.%s"), *PackageName, *AssetName)));
	if (ExistingAsset.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("[MatterBatchGenerator] Asset already exists: %s"), *AssetName);
		return Cast<UMatterDefinition>(ExistingAsset.GetAsset());
	}

	UPackage* Package = CreatePackage(*PackageName);
	if (!Package)
	{
		UE_LOG(LogTemp, Error, TEXT("[MatterBatchGenerator] Failed to create package: %s"), *PackageName);
		return nullptr;
	}

	UMatterDefinition* NewDefinition = NewObject<UMatterDefinition>(Package, *AssetName, RF_Public | RF_Standalone);
	if (!NewDefinition)
	{
		UE_LOG(LogTemp, Error, TEXT("[MatterBatchGenerator] Failed to create asset object"));
		return nullptr;
	}

	UMatterCoreExtension* Extension = NewObject<UMatterCoreExtension>(NewDefinition, TEXT("MatterCore"), RF_Public | RF_Transactional);
	NewDefinition->Extensions.Add(Extension);

	NewDefinition->MaterialTag = Data.MaterialTag;
	UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] AFTER assignment: NewDefinition->MaterialTag = %s"), *NewDefinition->MaterialTag.ToString());
	Extension->PhysicalInfo = Data.PhysicalInfo;
	Extension->DurabilityRange = Data.DurabilityRange;
	Extension->BasePriceRange = Data.BasePriceRange;
	Extension->QualityState = Data.QualityState;

	FAssetRegistryModule::AssetCreated(NewDefinition);
	Package->MarkPackageDirty();

	UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] Created Core: %s"), *AssetName);

	return NewDefinition;
}

UMatterDefinition* UMatterBatchGeneratorUtility::CreateTransformationAsset(UMatterDefinition* CoreDef)
{
	if (!CoreDef)
	{
		return nullptr;
	}

	UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] CreateTransformationAsset: CoreDef MaterialTag = %s"), *CoreDef->MaterialTag.ToString());

	TArray<FTransformationStep> Steps;
	UMatterTransformationDefinitionFactory::GenerateTransformationSteps(CoreDef->MaterialTag, Steps);

	UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] GenerateTransformationSteps returned %d steps"), Steps.Num());

	if (Steps.Num() > 0)
	{
		UE_LOG(LogTemp, Log, TEXT("[MatterBatchGenerator] Step[0] FormTag = %s"), *Steps[0].FormTag.ToString());
		return UMatterTransformationDefinitionFactory::CreateIntermediateAsset(CoreDef, Steps[0].FormTag, nullptr);
	}
	
	UE_LOG(LogTemp, Warning, TEXT("[MatterBatchGenerator] Could not determine transformation steps for %s (Tag: %s)"), 
		*CoreDef->GetName(), *CoreDef->MaterialTag.ToString());
	return nullptr;
}

UMatterDefinition* UMatterBatchGeneratorUtility::CreateRefineryAsset(UMatterDefinition* TransformDef)
{
	if (!TransformDef)
	{
		return nullptr;
	}

	return UMatterRefineryDefinitionFactory::CreateRefinedAsset(TransformDef, nullptr);
}
