// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "PrimalTypes.h"
#include "GameplayTagContainer.h"
#include "MatterCatalogEntry.generated.h"

class UMatterDefinition;

/**
 * EMatterGenerationMode
 * Selects how many tiers the editor pipeline creates.
 *
 * Lives in the runtime header so that UMatterCatalog can expose the field
 * directly to designers without dragging the editor module into runtime code.
 */
UENUM(BlueprintType)
enum class EMatterGenerationMode : uint8
{
	/** Core (Raw) only. */
	CoreOnly,
	/** Core + Transformation (intermediate). */
	CoreAndTransformation,
	/** Core + Transformation + Refinery (final). */
	AllTiers
};

/**
 * FMatterGenerationResult
 * Aggregated result of a generation run. Callers iterate to populate
 * the content browser, log lines, or show toast notifications.
 */
USTRUCT(BlueprintType)
struct MATTERCORE_API FMatterGenerationResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Matter")
	TArray<TObjectPtr<UMatterDefinition>> Generated;

	UPROPERTY(BlueprintReadOnly, Category = "Matter")
	TArray<FString> Errors;

	/** Total rows the pipeline attempted to process (after skipping). */
	UPROPERTY(BlueprintReadOnly, Category = "Matter")
	int32 TotalAttempted = 0;

	/** Rows that succeeded and produced a UMatterDefinition. */
	UPROPERTY(BlueprintReadOnly, Category = "Matter")
	int32 GeneratedCount = 0;

	/** Rows that started but failed mid-pipeline (package / save errors). */
	UPROPERTY(BlueprintReadOnly, Category = "Matter")
	int32 FailedCount = 0;

	/** Rows skipped at validation time (empty name, duplicates, etc). */
	UPROPERTY(BlueprintReadOnly, Category = "Matter")
	int32 SkippedCount = 0;

	/** True iff at least one asset was generated and no failures occurred. */
	UPROPERTY(BlueprintReadOnly, Category = "Matter")
	bool bSucceeded = false;
};

/**
 * FMatterCatalogEntry
 * One row of the matter catalog. Designer-editable in the editor - no C++ recompile
 * to add new materials. Replaces the previous hardcoded EMatterPresetType switch.
 */
USTRUCT(BlueprintType)
struct MATTERCORE_API FMatterCatalogEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Identity")
	FName MaterialName;

	/**
	 * Material category, expressed as a GameplayTag so the picker surfaces
	 * only valid registered tags (Metal / Wood / Stone) and a typo is
	 * caught at edit time rather than producing a silently wrong form tag
	 * downstream.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Identity",
		meta = (Categories = "Material"))
	FGameplayTag Category;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics", meta = (ClampMin = "0.0"))
	float Mass = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics", meta = (ClampMin = "0.0"))
	float Volume = 0.001f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Durability", meta = (ClampMin = "0.0"))
	float BaseDurability = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Economy", meta = (ClampMin = "0.0"))
	float BasePrice = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Economy", meta = (Categories = "Rarity"))
	FGameplayTag RarityTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
	FLinearColor BaseColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics", meta = (ClampMin = "0.0"))
	float MaterialHardness = 1.0f;
};

/**
 * UMatterCatalog
 * Designer-editable collection of FMatterCatalogEntry rows plus the
 * generation configuration the editor pipeline reads when invoked
 * from the asset's context menu.
 *
 * New catalog assets are auto-populated with a starter set of common
 * materials (Iron, Oak, Granite, ...). Designers can freely add, edit,
 * or remove rows afterwards.
 */
/**
 * UMatterCatalog
 * Designer-editable collection of FMatterCatalogEntry rows plus the
 * generation configuration the editor pipeline reads when invoked
 * from the asset's context menu.
 *
 * New catalog assets are auto-populated with a starter set of common
 * materials (Iron, Oak, Granite, ...). Designers can freely add, edit,
 * or remove rows afterwards.
 *
 * Workflow:
 *   1. Right-click in Content Browser → Add → Miscellaneous → Data Asset
 *      → "Matter Catalog" → pick a name + folder.
 *   2. Edit the catalog (add rows, set Mode, optionally set RootPackagePath).
 *   3. Right-click the catalog asset → "Generate Pipeline" - the editor
 *      pipeline reads the rows and writes M_<Material>_<Form> assets
 *      under <root>/Matter/ in a single folder.
 */
UCLASS(BlueprintType, meta = (DisplayName = "Matter Catalog"))
class MATTERCORE_API UMatterCatalog : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Catalog")
	TArray<FMatterCatalogEntry> Entries;

	/** Which tiers the editor pipeline should create. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Generation")
	EMatterGenerationMode Mode = EMatterGenerationMode::AllTiers;

	/**
	 * Optional override of the content-browser package path the editor pipeline
	 * writes generated assets into. If left empty (the default), generated assets
	 * are written into the same folder as this catalog asset.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Generation", meta = (DisplayName = "Root Package Path (optional override)"))
	FString RootPackagePath = TEXT("");

	/**
	 * Replaces Entries with the built-in starter material library
	 * (Iron, Steel, Oak, Granite, ...). Existing rows are discarded.
	 * Auto-called once on creation of a new catalog asset; can also be
	 * invoked manually from the Details panel button to reset a catalog.
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Catalog", meta = (DisplayName = "Populate Default Entries"))
	void PopulateDefaultEntries();

	/**
	 * Removes any catalog rows whose Category is an invalid FGameplayTag.
	 * Use after loading a catalog saved before the Category FName → FGameplayTag
	 * migration if you don't want to re-pick categories manually.
	 */
	UFUNCTION(BlueprintCallable, CallInEditor, Category = "Catalog", meta = (DisplayName = "Clear Invalid Categories"))
	void ClearInvalidCategories();

	/**
	 * Find a catalog row by material name.
	 * OutEntry is zero-initialized if not found; check bFound before using.
	 * (Blueprint does not allow exposing raw USTRUCT pointers.)
	 */
	UFUNCTION(BlueprintCallable, Category = "Catalog")
	FMatterCatalogEntry FindByName(FName MaterialName, bool& bFound) const;

	UFUNCTION(BlueprintCallable, Category = "Catalog")
	TArray<FMatterCatalogEntry> FindByCategory(FGameplayTag Category) const;

	/**
	 * C++-only direct access (returns nullptr if not found).
	 * Use this from C++ instead of the Blueprint-friendly FindByName to avoid
	 * the copy.
	 */
	const FMatterCatalogEntry* FindByNameRaw(FName MaterialName) const;

protected:
	/** Auto-populate Entries on first creation of a new catalog asset. */
	virtual void PostInitProperties() override;
	/** Detect legacy FName Category (pre-FGameplayTag era) and warn the user. */
	virtual void PostLoad() override;
};
