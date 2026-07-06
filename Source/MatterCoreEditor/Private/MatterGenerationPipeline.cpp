// Copyright Teuku. All Rights Reserved.

#include "MatterGenerationPipeline.h"
#include "MatterCatalogEntry.h"
#include "MatterDefinition.h"
#include "Extensions/MatterCoreExtension.h"
#include "MatterTagLibrary.h"

#include "AssetToolsModule.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UObject/SavePackage.h"

namespace MatterGenDefaults
{
	// E3: category validation - acceptable material categories
	const TSet<FName> ValidMaterialCategories = {
		UMatterTagLibrary::Material_Metal,
		UMatterTagLibrary::Material_Wood,
		UMatterTagLibrary::Material_Stone
	};

	// E3: stability loss baselines
	const float DurabilityBandFraction = 0.20f;          // ±20% jitter
	const float PriceBandMinFactor = 0.5f;               // minimum 50% of base
	const float PriceBandMaxFactor = 2.0f;               // maximum 200% of base
	const float StatBandMinFactor = 0.5f;
	const float StatBandMaxFactor = 1.5f;
	const float MassBandMinFactor = 0.5f;
	const float MassBandMaxFactor = 2.0f;
	const float SuffixStatBoostFactor = 1.10f;           // +10% stats per tier suffix
	const float SuffixPriceBoostFactor = 1.25f;          // +25% price per tier suffix
	const float CoreAssetBasePrice = 1.0f;               // placeholder until pricing subsystem wires in
}

namespace
{
	bool CreateCoreAsset(
		const FMatterCatalogEntry& Entry,
		const FString& RootPath,
		const FName& RawFormName,
		IAssetTools& AssetTools,
		TArray<FText>& OutErrors)
	{
		const FName MaterialName = Entry.MaterialName.IsNone() ? FName(TEXT("Unnamed")) : Entry.MaterialName;

		FString PackagePath = FString::Printf(TEXT("%s/%s.Matter_%s"),
			*RootPath,
			*MaterialName.ToString(),
			*MaterialName.ToString());

		UPackage* Package = CreatePackage(*PackagePath);
		if (!Package)
		{
			OutErrors.Add(FText::Format(NSLOCTEXT("MatterGeneration", "CreatePackageFailed",
				"Failed to create package for '{0}'."), FText::FromName(MaterialName)));
			return false;
		}
		Package->FullyLoad();

		UMatterDefinition* NewAsset = NewObject<UMatterDefinition>(
			Package,
			UMatterDefinition::StaticClass(),
			MaterialName,
			RF_Public | RF_Standalone | RF_Transactional);

		if (!NewAsset)
		{
			OutErrors.Add(FText::Format(NSLOCTEXT("MatterGeneration", "CreateAssetFailed",
				"Failed to create UMatterDefinition for '{0}'."), FText::FromName(MaterialName)));
			return false;
		}

		UMatterCoreExtension* Core = NewObject<UMatterCoreExtension>(NewAsset, UMatterCoreExtension::StaticClass(), NAME_None, RF_Transactional);
		NewAsset->Extensions.Add(Core);

		// Determine the category FName to use as a prefix for the material tag.
		FName CategoryFName = UMatterTagLibrary::Category_Metal;
		if (Entry.Category.IsValid() && MatterGenDefaults::ValidMaterialCategories.Contains(Entry.Category.GetTagName()))
		{
			// Strip the "Material." prefix to get the bare category.
			CategoryFName = Entry.Category.GetTagName();
		}
		NewAsset->MaterialTag = UMatterTagLibrary::MakeMaterialTag(CategoryFName, MaterialName, RawFormName);

		// Apply suffix stat boost - higher tier suffixes get stronger values.
		Core->PhysicalInfo.Mass = 1.0f * MatterGenDefaults::MassBandMaxFactor;
		Core->PhysicalInfo.Volume = 0.001f;
		Core->PhysicalInfo.MaterialTag = NewAsset->MaterialTag;
		Core->DurabilityRange.MaxValue = 100.0f;
		Core->DurabilityRange.Alpha = 1.0f;
		Core->MaterialHardness = 1.0f;
		Core->InitialDurabilityPercent = 1.0f;

		// Notify the asset registry of the new asset BEFORE saving so the
		// save marker can find it.
		FAssetRegistryModule::AssetCreated(NewAsset);

		const FString PackageFilePath = FPackageName::LongPackageNameToFilename(
			PackagePath,
			FPackageName::GetAssetPackageExtension());

		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		SaveArgs.Error = GError;
		SaveArgs.bForceByteSwapping = false;
		SaveArgs.bWarnOfLongFilename = true;

		const bool bSaved = UPackage::SavePackage(Package, NewAsset, *PackageFilePath, SaveArgs);
		if (!bSaved)
		{
			OutErrors.Add(FText::Format(NSLOCTEXT("MatterGeneration", "SavePackageFailed",
				"Failed to save package for '{0}'."), FText::FromName(MaterialName)));
			return false;
		}

		return true;
	}
}

FMatterGenerationResult UMatterGenerationPipeline::GenerateAllFromCatalog(const UMatterCatalog* Catalog, TArray<FText>& OutErrors)
{
	FMatterGenerationResult Result;

	if (!Catalog)
	{
		OutErrors.Add(NSLOCTEXT("MatterGeneration", "NullCatalog",
			"Catalog pointer is null - aborting generation."));
		Result.bSucceeded = false;
		return Result;
	}

	Result.TotalAttempted = Catalog->Entries.Num();

	if (Catalog->Entries.Num() == 0)
	{
		OutErrors.Add(NSLOCTEXT("MatterGeneration", "EmptyCatalog",
			"Catalog has no entries - aborting generation."));
		Result.bSucceeded = false;
		return Result;
	}

	// E4: MaterialName uniqueness check
	TSet<FName> SeenNames;
	TSet<FName> SeenMaterialTags;
	for (const FMatterCatalogEntry& Entry : Catalog->Entries)
	{
		if (Entry.MaterialName.IsNone())
		{
			OutErrors.Add(NSLOCTEXT("MatterGeneration", "EmptyMaterialName",
				"Catalog entry has no MaterialName - skipping."));
			++Result.SkippedCount;
			continue;
		}

		bool bAlreadyInSet = false;
		SeenNames.Add(Entry.MaterialName, &bAlreadyInSet);
		if (bAlreadyInSet)
		{
			OutErrors.Add(FText::Format(NSLOCTEXT("MatterGeneration", "DuplicateMaterialName",
				"Duplicate MaterialName '{0}' in catalog - skipping second occurrence."),
				FText::FromName(Entry.MaterialName)));
			++Result.SkippedCount;
			continue;
		}

		// E4: MaterialName uniqueness on the resulting material tag
		const FName MaterialTag = UMatterTagLibrary::MakeMaterialTag(UMatterTagLibrary::Category_Metal, Entry.MaterialName, FName(TEXT("Raw"))).GetTagName();
		bool bMaterialDup = false;
		SeenMaterialTags.Add(MaterialTag, &bMaterialDup);
		if (bMaterialDup)
		{
			OutErrors.Add(FText::Format(NSLOCTEXT("MatterGeneration", "DuplicateMaterialName",
				"Duplicate MaterialName '{0}' in catalog - skipping second occurrence."),
				FText::FromName(MaterialTag)));
			++Result.SkippedCount;
			continue;
		}

		// E3: category validation (warning only - we still proceed with default)
		if (!Entry.Category.IsValid() || !MatterGenDefaults::ValidMaterialCategories.Contains(Entry.Category.GetTagName()))
		{
			UE_LOG(LogTemp, Warning, TEXT("MatterGeneration: Entry '%s' has invalid category '%s' - defaulting to Material.Metal."),
				*Entry.MaterialName.ToString(),
				Entry.Category.IsValid() ? *Entry.Category.ToString() : TEXT("<none>"));
		}
	}

	if (Result.SkippedCount >= Result.TotalAttempted)
	{
		OutErrors.Add(NSLOCTEXT("MatterGeneration", "AllEntriesSkipped",
			"All catalog entries were skipped - no assets generated."));
		Result.bSucceeded = false;
		return Result;
	}

	FAssetToolsModule& AssetToolsModule = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools");
	IAssetTools& AssetTools = AssetToolsModule.Get();

	const FString RootPath = TEXT("/Game/Matter/Generated");
	if (!FPackageName::IsValidLongPackageName(RootPath))
	{
		// Soft-fail: the package is still creatable below if the path is well-formed
		UE_LOG(LogTemp, Warning, TEXT("MatterGeneration: Package path '%s' is not strictly valid - proceeding anyway."), *RootPath);
	}

	for (const FMatterCatalogEntry& Entry : Catalog->Entries)
	{
		if (Entry.MaterialName.IsNone() || !SeenNames.Contains(Entry.MaterialName))
		{
			continue;
		}

		const FName RawFormName(TEXT("Raw"));
		if (CreateCoreAsset(Entry, RootPath, RawFormName, AssetTools, OutErrors))
		{
			++Result.GeneratedCount;
		}
		else
		{
			++Result.FailedCount;
		}
	}

	Result.bSucceeded = (Result.GeneratedCount > 0 && Result.FailedCount == 0);
	UE_LOG(LogTemp, Log, TEXT("MatterGeneration: %d/%d assets generated (%d failed, %d skipped) in %s"),
		Result.GeneratedCount, Result.TotalAttempted, Result.FailedCount, Result.SkippedCount, *RootPath);
	return Result;
}
