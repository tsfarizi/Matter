// Copyright Teuku. All Rights Reserved.

#include "MatterGenerationSubsystem.h"
#include "MatterCatalogEntry.h"
#include "MatterDefinition.h"
#include "MatterTagLibrary.h"

#include "Extensions/MatterCoreExtension.h"
#include "Extensions/MatterVisualExtension.h"
#include "Extensions/MatterTransformationExtension.h"
#include "Extensions/MatterRefineryExtension.h"

#include "AssetToolsModule.h"
#include "IAssetTools.h"
#include "PackageTools.h"
#include "ScopedTransaction.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

#include "Editor.h"

#define LOCTEXT_NAMESPACE "MatterGenerationSubsystem"

UMatterGenerationSubsystem* UMatterGenerationSubsystem::Get()
{
	if (GEditor)
	{
		return GEditor->GetEditorSubsystem<UMatterGenerationSubsystem>();
	}
	return nullptr;
}

// =============================================================================
// Path / naming helpers
// =============================================================================

FName UMatterGenerationSubsystem::RawFormNameForCategory(const FGameplayTag& Category)
{
	// Build the typed FGameplayTag values from the FName root constants
	// and compare against the category tag. Comparing FGameplayTag ==
	// FName does not compile (no implicit conversion), so we explicitly
	// construct each tag here.
	if (Category == FGameplayTag::RequestGameplayTag(UMatterTagLibrary::Material_Metal, /*ErrorIfNotFound*/ false))
	{
		return UMatterTagLibrary::FormName_Ore;
	}
	if (Category == FGameplayTag::RequestGameplayTag(UMatterTagLibrary::Material_Wood, /*ErrorIfNotFound*/ false))
	{
		return UMatterTagLibrary::FormName_Log;
	}
	if (Category == FGameplayTag::RequestGameplayTag(UMatterTagLibrary::Material_Stone, /*ErrorIfNotFound*/ false))
	{
		return UMatterTagLibrary::FormName_Stone;
	}
	return UMatterTagLibrary::FormName_Raw;
}

FString UMatterGenerationSubsystem::MakeAssetName(FName MaterialName, FName FormName, const TCHAR* Prefix)
{
	return FString::Printf(TEXT("%s_%s_%s"),
		Prefix,
		*MaterialName.ToString(),
		*FormName.ToString());
}

FString UMatterGenerationSubsystem::MakePackagePath(const FString& RootPath, FName MaterialName, const FString& AssetName)
{
	// All generated assets go into a single "Matter" folder under the
	// resolved root. No per-material subdirectories - asset names already
	// include the material name (M_Iron_Ore, M_Iron_Nugget, M_Iron_Ingot).
	return FString::Printf(TEXT("%s/Matter/%s"),
		*RootPath,
		*AssetName);
}

FString UMatterGenerationSubsystem::ResolveRootPath(const UMatterCatalog* Catalog, const FString& Override)
{
	// Priority: caller override > catalog property > default.
	// The returned root is the PARENT of the "Matter" folder - the
	// subsystem always nests generated assets under <root>/Matter/.
	if (!Override.IsEmpty())
	{
		return Override;
	}
	if (Catalog && !Catalog->RootPackagePath.IsEmpty())
	{
		return Catalog->RootPackagePath;
	}
	// Default parent root. With this default, assets land in /Game/Matter/.
	return TEXT("/Game");
}

// =============================================================================
// Asset helpers
// =============================================================================

UMatterVisualExtension* UMatterGenerationSubsystem::CreateVisualExtension(
	UMatterDefinition* Owner,
	const FLinearColor& BaseColor)
{
	UMatterVisualExtension* VisualExt = NewObject<UMatterVisualExtension>(
		Owner, UMatterVisualExtension::StaticClass(), NAME_None, RF_Transactional);

	// Only BaseColor is populated by the pipeline. StaticMesh and
	// MaterialInstance stay null so the designer can fill them in via
	// the details panel; the runtime UMatterVisualProcessor falls back
	// to UMatterVisualSchema::FormMeshDefaults (per-form), then
	// UMatterVisualSchema::RawOreMesh, and the engine default material.
	VisualExt->BaseColor  = BaseColor;
	VisualExt->Metallic   = 0.0f;
	VisualExt->Roughness  = 0.5f;

	return VisualExt;
}

// =============================================================================
// Per-tier creators
// =============================================================================

UMatterDefinition* UMatterGenerationSubsystem::CreateCoreTier(
	const FMatterCatalogEntry& Entry,
	const FString& RootPath,
	IAssetTools& AssetTools,
	TArray<FString>& OutErrors)
{
	if (Entry.MaterialName.IsNone())
	{
		OutErrors.Add(TEXT("Catalog row has empty MaterialName - skipping."));
		return nullptr;
	}
	if (!Entry.Category.IsValid())
	{
		OutErrors.Add(FString::Printf(TEXT("Catalog row '%s' has invalid Category - skipping."),
			*Entry.MaterialName.ToString()));
		return nullptr;
	}

	const FName RawForm = RawFormNameForCategory(Entry.Category);
	const FString AssetName = MakeAssetName(Entry.MaterialName, RawForm, TEXT("M"));
	const FString PackagePath = MakePackagePath(RootPath, Entry.MaterialName, AssetName);

	// IAssetTools handles the CreatePackage + NewObject + AssetCreated dance
	// for us, and emits a meaningful failure if the asset already exists.
	UMatterDefinition* NewDef = Cast<UMatterDefinition>(
		AssetTools.CreateAsset(AssetName, PackagePath, UMatterDefinition::StaticClass(), nullptr));
	if (!NewDef)
	{
		OutErrors.Add(FString::Printf(TEXT("Failed to create Core asset '%s'."), *AssetName));
		return nullptr;
	}

	NewDef->Modify();
	NewDef->MaterialTag = UMatterTagLibrary::MakeMaterialTag(Entry.Category, Entry.MaterialName, RawForm);

	// Build the core extension directly from the catalog row - no magic numbers.
	UMatterCoreExtension* Core = NewObject<UMatterCoreExtension>(
		NewDef, UMatterCoreExtension::StaticClass(), NAME_None, RF_Transactional);
	Core->PhysicalInfo.Mass            = Entry.Mass;
	Core->PhysicalInfo.Volume          = Entry.Volume;
	Core->PhysicalInfo.MaterialTag    = NewDef->MaterialTag;
	Core->MaterialHardness             = Entry.MaterialHardness;
	// +/-20% band centered on the catalog's BaseDurability.
	Core->DurabilityRange              = FStatRange(Entry.BaseDurability * 0.8f, Entry.BaseDurability * 1.2f, 0.5f);
	// 50%-200% price band - the standard matter economic model.
	Core->BasePriceRange               = FStatRange(Entry.BasePrice * 0.5f, Entry.BasePrice * 2.0f, 0.333f);
	Core->QualityState.RarityTag       = Entry.RarityTag;
	Core->QualityState.Alpha           = 0.5f;
	Core->QualityState.QualityMultiplier = 1.0f;
	Core->InitialDurabilityPercent     = 1.0f;
	Core->InitialQualityAlpha          = 1.0f;
	NewDef->Extensions.Add(Core);

	// Attach an empty visual extension carrying only the catalog row's
	// BaseColor. StaticMesh and MaterialInstance are left null for the
	// designer to assign in the details panel. The runtime
	// UMatterVisualProcessor resolves the mesh via
	// UMatterVisualSchema::FormMeshDefaults -> RawOreMesh and the
	// material via the engine default opaque surface.
	UMatterVisualExtension* VisualExt = CreateVisualExtension(NewDef, Entry.BaseColor);
	NewDef->Extensions.Add(VisualExt);

	return NewDef;
}

UMatterDefinition* UMatterGenerationSubsystem::CreateTransformationTier(
	UMatterDefinition* Core,
	const FString& RootPath,
	IAssetTools& AssetTools,
	TArray<FString>& OutErrors)
{
	if (!Core)
	{
		return nullptr;
	}

	// The Transformation extension must be present on the Core tier.
	// If the catalog row didn't ship with one, this tier doesn't exist
	// for this material - that is not an error, it just means the
	// material doesn't transform.
	UMatterTransformationExtension* TransExt = Core->GetExtension<UMatterTransformationExtension>();
	if (!TransExt || !TransExt->CanTransform(Core))
	{
		return nullptr;
	}

	// Delegate to the rule. The extension produces a transient definition;
	// we persist it via IAssetTools below.
	UMatterDefinition* Derived = TransExt->CreateNextForm(Core);
	if (!Derived)
	{
		OutErrors.Add(FString::Printf(TEXT("Transformation rule for '%s' returned null."),
			*Core->MaterialTag.GetTagName().ToString()));
		return nullptr;
	}

	// Derive the asset name from the material tag's last segment (the form name).
	const FName MaterialName = UMatterTagLibrary::ExtractMaterialName(Derived->MaterialTag);
	const FString FormStr = Derived->MaterialTag.ToString();
	int32 LastDot = INDEX_NONE;
	FormStr.FindLastChar(TEXT('.'), LastDot);
	const FName FormName = (LastDot != INDEX_NONE) ? FName(*FormStr.RightChop(LastDot + 1)) : FName(TEXT("Transformation"));

	const FString AssetName = MakeAssetName(MaterialName, FormName, TEXT("M"));
	const FString PackagePath = MakePackagePath(RootPath, MaterialName, AssetName);

	UMatterDefinition* Persisted = Cast<UMatterDefinition>(
		AssetTools.CreateAsset(AssetName, PackagePath, UMatterDefinition::StaticClass(), nullptr));
	if (!Persisted)
	{
		OutErrors.Add(FString::Printf(TEXT("Failed to create Transformation asset '%s'."), *AssetName));
		return nullptr;
	}
	Persisted->Modify();
	Persisted->MaterialTag = Derived->MaterialTag;

	// Move the Core extension from the transient Derived into the persisted
	// asset. The Transformation rule lives on the Core (rules for the path),
	// not on the result.
	if (const UMatterCoreExtension* DerivedCore = Derived->GetExtension<UMatterCoreExtension>())
	{
		UMatterCoreExtension* NewCore = NewObject<UMatterCoreExtension>(
			Persisted, UMatterCoreExtension::StaticClass(), NAME_None, RF_Transactional);
		NewCore->CopyFrom(DerivedCore);
		Persisted->Extensions.Add(NewCore);
	}

	// Also propagate the Transformation extension's rules into the persisted
	// Intermediate asset so a future "regenerate from Intermediate" knows
	// how to continue (Refined tier). The Intermediate is *both* the result
	// of Core -> Intermediate *and* the source for Intermediate -> Refined.
	if (UMatterTransformationExtension* SourceTransExt = Core->GetExtension<UMatterTransformationExtension>())
	{
		UMatterTransformationExtension* NewTransExt = NewObject<UMatterTransformationExtension>(
			Persisted, UMatterTransformationExtension::StaticClass(), NAME_None, RF_Transactional);
		NewTransExt->TransformationSteps = SourceTransExt->TransformationSteps;
		Persisted->Extensions.Add(NewTransExt);
	}

	// Attach an empty visual extension that inherits the source tier's
	// BaseColor. StaticMesh and MaterialInstance are intentionally left
	// null - the derived tier's form is different (e.g. Nugget vs Ore),
	// so the designer is expected to assign tier-specific visual assets
	// via the details panel. The pipeline does not propagate mesh or
	// material from the source tier, since those are form-keyed.
	if (const UMatterVisualExtension* SourceVisual = Core->GetExtension<UMatterVisualExtension>())
	{
		UMatterVisualExtension* NewVisual = CreateVisualExtension(
			Persisted, SourceVisual->BaseColor);
		Persisted->Extensions.Add(NewVisual);
	}

	return Persisted;
}

UMatterDefinition* UMatterGenerationSubsystem::CreateRefinedTier(
	UMatterDefinition* Transformed,
	const FString& RootPath,
	IAssetTools& AssetTools,
	TArray<FString>& OutErrors)
{
	if (!Transformed)
	{
		return nullptr;
	}

	// Same shape as the Transformation tier: the rule lives on the source
	// (the Intermediate) and the result becomes a new tier.
	UMatterRefineryExtension* RefExt = Transformed->GetExtension<UMatterRefineryExtension>();
	if (!RefExt || !RefExt->CanRefine(Transformed))
	{
		return nullptr;
	}

	UMatterDefinition* Derived = RefExt->CreateRefined(Transformed);
	if (!Derived)
	{
		OutErrors.Add(FString::Printf(TEXT("Refining rule for '%s' returned null."),
			*Transformed->MaterialTag.GetTagName().ToString()));
		return nullptr;
	}

	const FName MaterialName = UMatterTagLibrary::ExtractMaterialName(Derived->MaterialTag);
	const FString FormStr = Derived->MaterialTag.ToString();
	int32 LastDot = INDEX_NONE;
	FormStr.FindLastChar(TEXT('.'), LastDot);
	const FName FormName = (LastDot != INDEX_NONE) ? FName(*FormStr.RightChop(LastDot + 1)) : FName(TEXT("Refined"));

	const FString AssetName = MakeAssetName(MaterialName, FormName, TEXT("M"));
	const FString PackagePath = MakePackagePath(RootPath, MaterialName, AssetName);

	UMatterDefinition* Persisted = Cast<UMatterDefinition>(
		AssetTools.CreateAsset(AssetName, PackagePath, UMatterDefinition::StaticClass(), nullptr));
	if (!Persisted)
	{
		OutErrors.Add(FString::Printf(TEXT("Failed to create Refined asset '%s'."), *AssetName));
		return nullptr;
	}
	Persisted->Modify();
	Persisted->MaterialTag = Derived->MaterialTag;

	// Propagate the Core extension with yield-applied values.
	if (const UMatterCoreExtension* DerivedCore = Derived->GetExtension<UMatterCoreExtension>())
	{
		UMatterCoreExtension* NewCore = NewObject<UMatterCoreExtension>(
			Persisted, UMatterCoreExtension::StaticClass(), NAME_None, RF_Transactional);
		NewCore->CopyFrom(DerivedCore);
		Persisted->Extensions.Add(NewCore);
	}

	// Propagate Transformation + Refinery rules so the Refined asset
	// remains a complete node in the chain.
	if (UMatterTransformationExtension* SourceTransExt = Transformed->GetExtension<UMatterTransformationExtension>())
	{
		UMatterTransformationExtension* NewTransExt = NewObject<UMatterTransformationExtension>(
			Persisted, UMatterTransformationExtension::StaticClass(), NAME_None, RF_Transactional);
		NewTransExt->TransformationSteps = SourceTransExt->TransformationSteps;
		Persisted->Extensions.Add(NewTransExt);
	}
	UMatterRefineryExtension* NewRefExt = NewObject<UMatterRefineryExtension>(
		Persisted, UMatterRefineryExtension::StaticClass(), NAME_None, RF_Transactional);
	NewRefExt->Yields = RefExt->Yields;
	NewRefExt->RefinementTier = RefExt->RefinementTier;
	NewRefExt->RefinedResult = RefExt->RefinedResult;
	NewRefExt->StabilityThreshold = RefExt->StabilityThreshold;
	NewRefExt->BaseStabilityLoss = RefExt->BaseStabilityLoss;
	NewRefExt->ConversionRatio = RefExt->ConversionRatio;
	NewRefExt->TierValueMultiplier = RefExt->TierValueMultiplier;
	Persisted->Extensions.Add(NewRefExt);

	// Attach an empty visual extension that inherits the source tier's
	// BaseColor. As with CreateTransformationTier, StaticMesh and
	// MaterialInstance are left null for the designer to assign per-tier.
	if (const UMatterVisualExtension* SourceVisual = Transformed->GetExtension<UMatterVisualExtension>())
	{
		UMatterVisualExtension* NewVisual = CreateVisualExtension(
			Persisted, SourceVisual->BaseColor);
		Persisted->Extensions.Add(NewVisual);
	}

	return Persisted;
}

// =============================================================================
// Public entry points
// =============================================================================

FMatterGenerationResult UMatterGenerationSubsystem::Generate(const FMatterGenerationRequest& Request)
{
	FMatterGenerationResult Result;

	if (!Request.Catalog)
	{
		Result.Errors.Add(TEXT("Catalog is null - aborting."));
		return Result;
	}
	if (Request.Catalog->Entries.Num() == 0)
	{
		Result.Errors.Add(TEXT("Catalog has no entries - aborting."));
		return Result;
	}

	const FString RootPath = ResolveRootPath(Request.Catalog, Request.RootPackagePathOverride);
	const EMatterGenerationMode Mode = Request.Catalog->Mode;

	// Decide which entries to process.
	TArray<FName> ToProcess = Request.MaterialNameFilter;
	if (ToProcess.Num() == 0)
	{
		ToProcess.Reserve(Request.Catalog->Entries.Num());
		for (const FMatterCatalogEntry& E : Request.Catalog->Entries)
		{
			ToProcess.Add(E.MaterialName);
		}
	}

	FAssetToolsModule& AssetToolsModule =
		FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools");
	IAssetTools& AssetTools = AssetToolsModule.Get();

	// Single transaction = single undo step for the entire batch.
	FScopedTransaction Transaction(
		LOCTEXT("GenerateAllTiers", "Generate Matter Pipeline"));

	// Per-row index lookup to avoid the TMap-of-pointer footgun (Find returns
	// a pointer-to-pointer when the value type is a pointer).
	TMap<FName, int32> Lookup;
	Lookup.Reserve(Request.Catalog->Entries.Num());
	for (int32 i = 0; i < Request.Catalog->Entries.Num(); ++i)
	{
		Lookup.Add(Request.Catalog->Entries[i].MaterialName, i);
	}

	Result.TotalAttempted = ToProcess.Num();

	for (const FName& MaterialName : ToProcess)
	{
		const int32* IndexPtr = Lookup.Find(MaterialName);
		if (!IndexPtr)
		{
			Result.Errors.Add(FString::Printf(TEXT("Material '%s' not found in catalog."),
				*MaterialName.ToString()));
			++Result.SkippedCount;
			continue;
		}
		const FMatterCatalogEntry& Entry = Request.Catalog->Entries[*IndexPtr];

		// Tier 1: Core
		UMatterDefinition* Core = CreateCoreTier(Entry, RootPath, AssetTools, Result.Errors);
		if (!Core)
		{
			++Result.FailedCount;
			continue;
		}
		Result.Generated.Add(Core);

		if (Mode == EMatterGenerationMode::CoreOnly)
		{
			++Result.GeneratedCount;
			continue;
		}

		// Tier 2: Transformation
		UMatterDefinition* Transformed = CreateTransformationTier(Core, RootPath, AssetTools, Result.Errors);
		if (Transformed)
		{
			Result.Generated.Add(Transformed);
		}

		if (Mode == EMatterGenerationMode::CoreAndTransformation)
		{
			++Result.GeneratedCount;
			continue;
		}

		// Tier 3: Refined
		if (UMatterDefinition* Refined = CreateRefinedTier(Transformed, RootPath, AssetTools, Result.Errors))
		{
			Result.Generated.Add(Refined);
		}
		++Result.GeneratedCount;
	}

	// One save pass for the whole batch (no per-asset save loop).
	TArray<UObject*> ObjectsToSave;
	ObjectsToSave.Reserve(Result.Generated.Num());
	for (UMatterDefinition* Def : Result.Generated)
	{
		if (Def) { ObjectsToSave.Add(Def); }
	}
	if (ObjectsToSave.Num() > 0)
	{
		UPackageTools::SavePackagesForObjects(ObjectsToSave);
	}

	Result.bSucceeded = (Result.GeneratedCount > 0);
	return Result;
}

UMatterDefinition* UMatterGenerationSubsystem::GenerateSingleTier(
	UMatterCatalog* Catalog,
	FName MaterialName,
	EMatterTier Tier,
	TArray<FString>& OutErrors)
{
	if (!Catalog || MaterialName.IsNone())
	{
		OutErrors.Add(TEXT("Catalog and MaterialName are required."));
		return nullptr;
	}
	const FMatterCatalogEntry* Entry = Catalog->FindByNameRaw(MaterialName);
	if (!Entry)
	{
		OutErrors.Add(FString::Printf(TEXT("Material '%s' not in catalog."),
			*MaterialName.ToString()));
		return nullptr;
	}

	const FString RootPath = ResolveRootPath(Catalog, FString());
	FAssetToolsModule& AssetToolsModule =
		FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools");
	IAssetTools& AssetTools = AssetToolsModule.Get();

	FScopedTransaction Transaction(
		FText::Format(NSLOCTEXT("MatterGeneration", "GenerateSingleTier", "Generate {0} Tier for {1}"),
			FText::FromString(UEnum::GetValueAsString(Tier)), FText::FromName(MaterialName)));

	switch (Tier)
	{
		case EMatterTier::Core:
		{
			return CreateCoreTier(*Entry, RootPath, AssetTools, OutErrors);
		}
		case EMatterTier::Transformation:
		{
			UMatterDefinition* Core = CreateCoreTier(*Entry, RootPath, AssetTools, OutErrors);
			if (!Core) { return nullptr; }
			return CreateTransformationTier(Core, RootPath, AssetTools, OutErrors);
		}
		case EMatterTier::Refined:
		{
			UMatterDefinition* Core = CreateCoreTier(*Entry, RootPath, AssetTools, OutErrors);
			if (!Core) { return nullptr; }
			UMatterDefinition* Transformed = CreateTransformationTier(Core, RootPath, AssetTools, OutErrors);
			if (!Transformed) { return nullptr; }
			return CreateRefinedTier(Transformed, RootPath, AssetTools, OutErrors);
		}
	}
	return nullptr;
}

#undef LOCTEXT_NAMESPACE
