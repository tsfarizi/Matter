// Copyright Epic Games, Inc. All Rights Reserved.

#include "MatterDefinitionFactory.h"
#include "MatterDefinition.h"
#include "Extensions/MatterCoreExtension.h"
#include "AssetToolsModule.h"
#include "IAssetTools.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

// Define delegates
UMatterDefinitionFactory::FOnMatterDefinitionCreated UMatterDefinitionFactory::OnMatterDefinitionCreated;
UMatterDefinitionFactory::FOnConfigureFactory UMatterDefinitionFactory::OnConfigureFactory;

//=============================================================================
// CONSTRUCTOR
//=============================================================================

UMatterDefinitionFactory::UMatterDefinitionFactory()
{
	SupportedClass = UMatterDefinition::StaticClass();
	bCreateNew = true;
	bEditAfterNew = true;
}

//=============================================================================
// FACTORY CONFIGURATION
//=============================================================================

bool UMatterDefinitionFactory::ConfigureProperties()
{
	// Optional legacy hook: if a delegate was bound by an external module,
	// let it run its own configuration flow. The current plugin doesn't bind
	// anything here, so we fall through to the default "accept settings and
	// proceed" behavior.
	if (OnConfigureFactory.IsBound())
	{
		return OnConfigureFactory.Execute(this);
	}

	// Fallback: just proceed with default settings.
	return true;
}

//=============================================================================
// FACTORY OVERRIDES
//=============================================================================

UObject* UMatterDefinitionFactory::FactoryCreateNew(
	UClass* InClass,
	UObject* InParent,
	FName InName,
	EObjectFlags Flags,
	UObject* Context,
	FFeedbackContext* Warn)
{
	// Handle batch generation modes
	if (GenerationMode == EMatterCoreGenerationMode::BatchCoreOnly || 
		GenerationMode == EMatterCoreGenerationMode::GenerateAllTiers)
	{
		UMatterDefinition* FirstAsset = nullptr;
		
		// Determine output directory from parent package or use default
		FString BasePath = TEXT("/Game/MatterDefinitions");
		if (InParent)
		{
			BasePath = FPackageName::GetLongPackagePath(InParent->GetOutermost()->GetName());
		}
		
		// Get all preset data with form permutations
		TArray<FMatterDefinitionData> AllPresets = GetAllPresetsWithForms();
		
		for (const FMatterDefinitionData& PresetData : AllPresets)
		{
			// Generate asset name with "MD_" prefix (e.g., "MD_Iron_Ore")
			FString AssetName = FString::Printf(TEXT("MD_%s"), *PresetData.GetAssetName());
			
			// Build unique package path for this asset: BasePath/MaterialName/AssetName
			FString SubFolder = PresetData.MaterialName.ToString();
			FString PackagePath = BasePath / SubFolder / AssetName;
			
			// Create the package container
			UPackage* AssetPackage = CreatePackage(*PackagePath);
			if (!AssetPackage)
			{
				continue;
			}
			
			AssetPackage->FullyLoad();
			
			// Create the MatterDefinition object within its own package
			UMatterDefinition* NewDefinition = NewObject<UMatterDefinition>(
				AssetPackage,
				InClass,
				FName(*AssetName),
				RF_Public | RF_Standalone | RF_Transactional
			);
			
			if (NewDefinition)
			{
				// Configure the definition with preset data
				NewDefinition->MaterialTag = PresetData.MaterialTag;
				
				// Create and attach the core extension with physics/economy data
				UMatterCoreExtension* CoreExtension = NewObject<UMatterCoreExtension>(
					NewDefinition,
					UMatterCoreExtension::StaticClass(),
					NAME_None,
					RF_Transactional
				);
				
				if (CoreExtension)
				{
					ApplyPresetToExtension(CoreExtension, PresetData);
					NewDefinition->Extensions.Add(CoreExtension);
				}
				
				// Register with asset registry for Content Browser visibility
				FAssetRegistryModule::AssetCreated(NewDefinition);
				AssetPackage->MarkPackageDirty();
				
				// Track first asset for return value
				if (!FirstAsset)
				{
					FirstAsset = NewDefinition;
				}
				
				// If GenerateAllTiers mode, trigger next tier generation
				if (GenerationMode == EMatterCoreGenerationMode::GenerateAllTiers)
				{
					// Broadcast for automatic tier generation
					UE_LOG(LogTemp, Log, TEXT("[MatterCore] Broadcasting creation of %s for auto-tier generation"), *AssetName);
					OnMatterDefinitionCreated.Broadcast(NewDefinition, true);
				}
			}
		}
		
		return FirstAsset;
	}
	else // Manual Mode
	{
		// Single asset creation mode
		UMatterDefinition* NewDefinition = NewObject<UMatterDefinition>(InParent, InClass, InName, Flags);
		
		if (NewDefinition)
		{
			FMatterDefinitionData PresetData;
			
			// Priority: If ManualTagSelect is valid, use it. Otherwise fall back to Preset.
			if (ManualTagSelect.IsValid())
			{
				// We need to construct data from the tag if possible, or just set the tag and use defaults
				// For simplicity, we use the Preset defaults but override the Tag/Name
				PresetData = GetPresetData(PresetType); // Get defaults (e.g. Iron physics)
				
				// Override with selected tag
				PresetData.MaterialTag = ManualTagSelect;
				
				// Try to extract name from tag: Material.Metal.Copper.Ore -> Copper
				FString TagStr = ManualTagSelect.ToString();
				TArray<FString> Parts;
				TagStr.ParseIntoArray(Parts, TEXT("."), true);
				if (Parts.Num() >= 2)
				{
					// Assuming format Material.Category.Name.Form
					// But we just use the name provided in InName usually
				}
			}
			else
			{
				PresetData = GetPresetData(PresetType);
			}

			NewDefinition->MaterialTag = PresetData.MaterialTag;
			
			// Create and attach core extension
			UMatterCoreExtension* CoreExtension = NewObject<UMatterCoreExtension>(
				NewDefinition,
				UMatterCoreExtension::StaticClass(),
				NAME_None,
				RF_Transactional
			);
			
			if (CoreExtension)
			{
				ApplyPresetToExtension(CoreExtension, PresetData);
				NewDefinition->Extensions.Add(CoreExtension);
			}

			// Handle Next Stage Generation via Delegate (Decoupled)
			if (NewDefinition)
			{
				OnMatterDefinitionCreated.Broadcast(NewDefinition, bGenerateNextStage);
			}
		}
		
		return NewDefinition;
	}
}

uint32 UMatterDefinitionFactory::GetMenuCategories() const
{
	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
	return AssetTools.RegisterAdvancedAssetCategory(FName("Matter"), FText::FromString(TEXT("Matter")));
}

FText UMatterDefinitionFactory::GetDisplayName() const
{
	return FText::FromString(TEXT("Matter Definition"));
}

FString UMatterDefinitionFactory::GetDefaultNewAssetName() const
{
	FMatterDefinitionData PresetData = GetPresetData(PresetType);
	return FString::Printf(TEXT("MD_%s"), *PresetData.GetAssetName());
}

//=============================================================================
// FORM DEFINITIONS
// Defines strict 3-state forms for each material category
//=============================================================================

namespace MatterForms
{
	// Metal Forms (Raw -> Intermediate -> Final)
	static const FName Metal_Raw(TEXT("Ore"));
	static const FName Metal_Inter(TEXT("Nugget"));
	static const FName Metal_Final(TEXT("Ingot"));
	
	// Wood Forms (Raw -> Intermediate -> Final)
	static const FName Wood_Raw(TEXT("Log"));
	static const FName Wood_Inter(TEXT("Beam"));
	static const FName Wood_Final(TEXT("Plank"));
	
	// Stone Forms (Raw -> Intermediate -> Final)
	static const FName Stone_Raw(TEXT("Stone"));
	static const FName Stone_Inter(TEXT("Block"));
	static const FName Stone_Final(TEXT("Polished"));
	
	// Form tag helpers
	static FGameplayTag GetFormTag(const FName& FormName)
	{
		// E.g., Form.Raw.Ore, Form.Industrial.Ingot
		// Mapping:
		// Raw Forms -> Form.Raw
		// Inter/Final -> Form.Industrial
		
		FString Domain = TEXT("Industrial");
		if (FormName == Metal_Raw || FormName == Wood_Raw || FormName == Stone_Raw)
		{
			Domain = TEXT("Raw");
		}
		
		return FGameplayTag::RequestGameplayTag(FName(*FString::Printf(TEXT("Form.%s.%s"), *Domain, *FormName.ToString())), true);
	}
}

//=============================================================================
// PRESET DATA RETRIEVAL WITH FORM PERMUTATIONS
//=============================================================================

TArray<FMatterDefinitionData> UMatterDefinitionFactory::GetAllPresetsWithForms()
{
	TArray<FMatterDefinitionData> AllPresets;
	
	// Strict 3-state Arrays
	// Core ONLY generates RAW forms. Intermediate (Transformation) and Final (Refinery) are handled elsewhere.
	static const TArray<FName> MetalForms = { MatterForms::Metal_Raw };
	static const TArray<FName> WoodForms =  { MatterForms::Wood_Raw };
	static const TArray<FName> StoneForms = { MatterForms::Stone_Raw };
	
	// Generate metal permutations
	for (uint8 i = static_cast<uint8>(EMatterPresetType::Iron); i <= static_cast<uint8>(EMatterPresetType::Platinum); ++i)
	{
		EMatterPresetType MetalType = static_cast<EMatterPresetType>(i);
		for (const FName& Form : MetalForms)
		{
			AllPresets.Add(CreateMaterialDataWithForm(MetalType, Form));
		}
	}
	
	// Generate wood permutations
	for (uint8 i = static_cast<uint8>(EMatterPresetType::Oak); i <= static_cast<uint8>(EMatterPresetType::Cadamba); ++i)
	{
		EMatterPresetType WoodType = static_cast<EMatterPresetType>(i);
		for (const FName& Form : WoodForms)
		{
			AllPresets.Add(CreateMaterialDataWithForm(WoodType, Form));
		}
	}
	
	// Generate stone permutations
	for (uint8 i = static_cast<uint8>(EMatterPresetType::Granite); i <= static_cast<uint8>(EMatterPresetType::Obsidian); ++i)
	{
		EMatterPresetType StoneType = static_cast<EMatterPresetType>(i);
		for (const FName& Form : StoneForms)
		{
			AllPresets.Add(CreateMaterialDataWithForm(StoneType, Form));
		}
	}
	
	return AllPresets;
}

FMatterDefinitionData UMatterDefinitionFactory::CreateMaterialDataWithForm(EMatterPresetType InPresetType, const FName& FormName)
{
	UE_LOG(LogTemp, Log, TEXT("[MatterFactory] === CreateMaterialDataWithForm START ==="));
	UE_LOG(LogTemp, Log, TEXT("[MatterFactory] Input: PresetType=%d, FormName=%s"), static_cast<uint8>(InPresetType), *FormName.ToString());
	
	FMatterDefinitionData Data = GetPresetData(InPresetType);
	UE_LOG(LogTemp, Log, TEXT("[MatterFactory] GetPresetData returned: MaterialName=%s, MaterialTag=%s"), 
		*Data.MaterialName.ToString(), *Data.MaterialTag.ToString());
	
	Data.FormName = FormName;
	Data.FormTag = MatterForms::GetFormTag(FormName);
	UE_LOG(LogTemp, Log, TEXT("[MatterFactory] Form set: FormName=%s, FormTag=%s"), 
		*FormName.ToString(), *Data.FormTag.ToString());
	
	FString BaseTag = Data.MaterialTag.GetTagName().ToString();
	UE_LOG(LogTemp, Log, TEXT("[MatterFactory] BaseTag before stripping: %s"), *BaseTag);
	
	int32 LastDotIndex;
	if (BaseTag.FindLastChar('.', LastDotIndex))
	{
		BaseTag = BaseTag.Left(LastDotIndex);
		UE_LOG(LogTemp, Log, TEXT("[MatterFactory] BaseTag after stripping form: %s"), *BaseTag);
	}
	
	FString NewTag = FString::Printf(TEXT("%s.%s"), *BaseTag, *FormName.ToString());
	UE_LOG(LogTemp, Log, TEXT("[MatterFactory] Constructed NewTag string: %s"), *NewTag);
	
	// CRITICAL: Use 'true' to create tag if it doesn't exist
	// This is necessary because Stone tags might not be registered yet
	Data.MaterialTag = FGameplayTag::RequestGameplayTag(FName(*NewTag), true);
	UE_LOG(LogTemp, Log, TEXT("[MatterFactory] Final MaterialTag after RequestGameplayTag: %s"), *Data.MaterialTag.ToString());
	
	if (!Data.MaterialTag.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("[MatterFactory] CRITICAL: MaterialTag is INVALID after RequestGameplayTag!"));
	}
	
	if (FormName == MatterForms::Metal_Inter || FormName == MatterForms::Wood_Inter || FormName == MatterForms::Stone_Inter)
	{
		Data.PhysicalInfo.Mass *= 0.8f;
		Data.BasePriceRange.MinValue *= 1.5f;
		Data.BasePriceRange.MaxValue *= 1.5f;
		UE_LOG(LogTemp, Log, TEXT("[MatterFactory] Applied INTERMEDIATE modifiers (80%% mass, 150%% value)"));
	}
	else if (FormName == MatterForms::Metal_Final || FormName == MatterForms::Wood_Final || FormName == MatterForms::Stone_Final)
	{
		Data.PhysicalInfo.Mass *= 0.6f;
		Data.BasePriceRange.MinValue *= 2.0f;
		Data.BasePriceRange.MaxValue *= 2.0f;
		UE_LOG(LogTemp, Log, TEXT("[MatterFactory] Applied FINAL modifiers (60%% mass, 200%% value)"));
	}
	else
	{
		UE_LOG(LogTemp, Log, TEXT("[MatterFactory] Form is RAW - no modifiers applied"));
	}
	
	UE_LOG(LogTemp, Log, TEXT("[MatterFactory] === CreateMaterialDataWithForm COMPLETE ==="));
	UE_LOG(LogTemp, Log, TEXT("[MatterFactory] Return: MaterialTag=%s, MaterialName=%s"), 
		*Data.MaterialTag.ToString(), *Data.MaterialName.ToString());
	
	return Data;
}

//=============================================================================
// PRESET DATA RETRIEVAL (Base materials)
//=============================================================================

FMatterDefinitionData UMatterDefinitionFactory::GetPresetData(EMatterPresetType InPresetType)
{
	switch (InPresetType)
	{
	// -------------------------------------------------------------------------
	// METALS - Dense materials with high durability
	// -------------------------------------------------------------------------
	case EMatterPresetType::Iron:
		return CreateMaterialData(
			FName("Iron"),
			FGameplayTag::RequestGameplayTag(FName("Material.Metal.Iron.Ore"), true),
			1.0f, 0.001f,
			MatterPresets::DURABILITY_METAL_BASE,
			MatterPresets::PRICE_IRON,
			FGameplayTag::RequestGameplayTag(FName("Rarity.Common"), true)
		);
		
	case EMatterPresetType::Steel:
		return CreateMaterialData(
			FName("Steel"),
			FGameplayTag::RequestGameplayTag(FName("Material.Metal.Steel.Ore"), true),
			1.0f, 0.001f,
			MatterPresets::DURABILITY_METAL_BASE * 1.5f,
			MatterPresets::PRICE_STEEL,
			FGameplayTag::RequestGameplayTag(FName("Rarity.Uncommon"), true)
		);
		
	case EMatterPresetType::Bronze:
		return CreateMaterialData(
			FName("Bronze"),
			FGameplayTag::RequestGameplayTag(FName("Material.Metal.Bronze.Ore"), true),
			1.0f, 0.001f,
			MatterPresets::DURABILITY_METAL_BASE * 0.8f,
			MatterPresets::PRICE_BRONZE,
			FGameplayTag::RequestGameplayTag(FName("Rarity.Common"), true)
		);
		
	case EMatterPresetType::Silver:
		return CreateMaterialData(
			FName("Silver"),
			FGameplayTag::RequestGameplayTag(FName("Material.Metal.Silver.Ore"), true),
			1.0f, 0.001f,
			MatterPresets::DURABILITY_METAL_BASE * 0.7f,
			MatterPresets::PRICE_SILVER,
			FGameplayTag::RequestGameplayTag(FName("Rarity.Rare"), true)
		);
		
	case EMatterPresetType::Gold:
		return CreateMaterialData(
			FName("Gold"),
			FGameplayTag::RequestGameplayTag(FName("Material.Metal.Gold.Ore"), true),
			1.0f, 0.001f,
			MatterPresets::DURABILITY_METAL_BASE * 0.5f,
			MatterPresets::PRICE_GOLD,
			FGameplayTag::RequestGameplayTag(FName("Rarity.Epic"), true)
		);
		
	case EMatterPresetType::Platinum:
		return CreateMaterialData(
			FName("Platinum"),
			FGameplayTag::RequestGameplayTag(FName("Material.Metal.Platinum.Ore"), true),
			1.2f, 0.001f,
			MatterPresets::DURABILITY_METAL_BASE * 0.8f,
			MatterPresets::PRICE_PLATINUM,
			FGameplayTag::RequestGameplayTag(FName("Rarity.Legendary"), true)
		);

	// -------------------------------------------------------------------------
	// WOODS - Organic materials with variable density
	// -------------------------------------------------------------------------
	case EMatterPresetType::Oak:
		return CreateMaterialData(
			FName("Oak"),
			FGameplayTag::RequestGameplayTag(FName("Material.Wood.Oak.Log"), true),
			0.5f, 0.001f,
			MatterPresets::DURABILITY_WOOD_BASE,
			MatterPresets::PRICE_OAK,
			FGameplayTag::RequestGameplayTag(FName("Rarity.Common"), true)
		);
		
	case EMatterPresetType::Ash:
		return CreateMaterialData(
			FName("Ash"),
			FGameplayTag::RequestGameplayTag(FName("Material.Wood.Ash.Log"), true),
			0.5f, 0.001f,
			MatterPresets::DURABILITY_WOOD_BASE * 0.9f,
			MatterPresets::PRICE_ASH,
			FGameplayTag::RequestGameplayTag(FName("Rarity.Common"), true)
		);
		
	case EMatterPresetType::Yew:
		return CreateMaterialData(
			FName("Yew"),
			FGameplayTag::RequestGameplayTag(FName("Material.Wood.Yew.Log"), true),
			0.4f, 0.001f,
			MatterPresets::DURABILITY_WOOD_BASE * 1.2f,
			MatterPresets::PRICE_YEW,
			FGameplayTag::RequestGameplayTag(FName("Rarity.Uncommon"), true)
		);
		
	case EMatterPresetType::Ebony:
		return CreateMaterialData(
			FName("Ebony"),
			FGameplayTag::RequestGameplayTag(FName("Material.Wood.Ebony.Log"), true),
			0.8f, 0.001f,
			MatterPresets::DURABILITY_WOOD_BASE * 2.0f,
			MatterPresets::PRICE_EBONY,
			FGameplayTag::RequestGameplayTag(FName("Rarity.Epic"), true)
		);
		
	case EMatterPresetType::Teak:
		return CreateMaterialData(
			FName("Teak"),
			FGameplayTag::RequestGameplayTag(FName("Material.Wood.Teak.Log"), true),
			0.55f, 0.001f,
			MatterPresets::DURABILITY_WOOD_BASE * 1.8f,
			MatterPresets::PRICE_TEAK,
			FGameplayTag::RequestGameplayTag(FName("Rarity.Rare"), true)
		);
		
	case EMatterPresetType::Cadamba:
		return CreateMaterialData(
			FName("Cadamba"),
			FGameplayTag::RequestGameplayTag(FName("Material.Wood.Cadamba.Log"), true),
			0.3f, 0.001f,
			MatterPresets::DURABILITY_WOOD_BASE * 0.5f,
			MatterPresets::PRICE_CADAMBA,
			FGameplayTag::RequestGameplayTag(FName("Rarity.Common"), true)
		);

	// -------------------------------------------------------------------------
	// STONES - Heavy materials with varying hardness
	// -------------------------------------------------------------------------
	case EMatterPresetType::Granite:
		return CreateMaterialData(
			FName("Granite"),
			FGameplayTag::RequestGameplayTag(FName("Material.Stone.Granite.Rock"), true),
			2.0f, 0.001f,
			MatterPresets::DURABILITY_STONE_BASE,
			MatterPresets::PRICE_GRANITE,
			FGameplayTag::RequestGameplayTag(FName("Rarity.Common"), true)
		);
		
	case EMatterPresetType::Marble:
		return CreateMaterialData(
			FName("Marble"),
			FGameplayTag::RequestGameplayTag(FName("Material.Stone.Marble.Rock"), true),
			2.0f, 0.001f,
			MatterPresets::DURABILITY_STONE_BASE * 0.8f,
			MatterPresets::PRICE_MARBLE,
			FGameplayTag::RequestGameplayTag(FName("Rarity.Uncommon"), true)
		);
		
	case EMatterPresetType::Obsidian:
		return CreateMaterialData(
			FName("Obsidian"),
			FGameplayTag::RequestGameplayTag(FName("Material.Stone.Obsidian.Rock"), true),
			1.5f, 0.001f,
			MatterPresets::DURABILITY_STONE_BASE * 0.5f,
			MatterPresets::PRICE_OBSIDIAN,
			FGameplayTag::RequestGameplayTag(FName("Rarity.Rare"), true)
		);

	// -------------------------------------------------------------------------
	// CUSTOM - Empty template for designer-defined materials
	// -------------------------------------------------------------------------
	case EMatterPresetType::Custom:
	default:
		FMatterDefinitionData EmptyData;
		EmptyData.MaterialName = FName("Custom");
		return EmptyData;
	}
}

TArray<FMatterDefinitionData> UMatterDefinitionFactory::GetAllPresets()
{
	TArray<FMatterDefinitionData> Presets;
	
	for (uint8 i = 0; i < static_cast<uint8>(EMatterPresetType::Custom); ++i)
	{
		Presets.Add(GetPresetData(static_cast<EMatterPresetType>(i)));
	}
	
	return Presets;
}

//=============================================================================
// INTERNAL HELPERS
//=============================================================================

void UMatterDefinitionFactory::ApplyPresetToExtension(
	UMatterCoreExtension* Extension,
	const FMatterDefinitionData& PresetData)
{
	if (!Extension)
	{
		return;
	}
	
	// Physical properties
	Extension->PhysicalInfo = PresetData.PhysicalInfo;
	
	// Durability configuration
	Extension->DurabilityRange = PresetData.DurabilityRange;
	Extension->InitialDurabilityPercent = 1.0f;
	
	// Economy configuration
	Extension->BasePriceRange = PresetData.BasePriceRange;
	Extension->QualityState = PresetData.QualityState;
	Extension->InitialQualityAlpha = 1.0f;
}

FMatterDefinitionData UMatterDefinitionFactory::CreateMaterialData(
	FName Name, const FGameplayTag& Tag,
	float Mass, float Volume,
	float BaseDurability, float BasePrice,
	const FGameplayTag& RarityTag)
{
	FMatterDefinitionData Data;
	Data.MaterialName = Name;
	Data.MaterialTag = Tag;
	
	// Extract form from tag (last segment)
	FString TagString = Tag.GetTagName().ToString();
	int32 LastDotIndex;
	if (TagString.FindLastChar('.', LastDotIndex))
	{
		Data.FormName = FName(*TagString.RightChop(LastDotIndex + 1));
		Data.FormTag = MatterForms::GetFormTag(Data.FormName);
	}
	
	// Physical properties
	Data.PhysicalInfo.Mass = Mass;
	Data.PhysicalInfo.Volume = Volume;
	Data.PhysicalInfo.MaterialTag = Tag;
	
	// Durability range with +/- 20% variance from base
	// Alpha = 0.5 (BaseDurability is exactly in the middle)
	Data.DurabilityRange = FStatRange(BaseDurability * 0.8f, BaseDurability * 1.2f, 0.5f);
	
	// Price range with 50%-200% variance from base
	// Alpha = 0.33... (BasePrice is at 1/3 of the total range)
	// Min = 0.5P, Max = 2.0P. Range = 1.5P.
	// Value = P. Offset = P - 0.5P = 0.5P.
	// Alpha = 0.5P / 1.5P = 1/3.
	Data.BasePriceRange = FStatRange(BasePrice * 0.5f, BasePrice * 2.0f, 0.333f);
	
	// Quality defaults
	Data.QualityState.RarityTag = RarityTag;
	Data.QualityState.Alpha = 0.5f;
	Data.QualityState.QualityMultiplier = 1.0f;
	
	return Data;
}

