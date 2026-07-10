// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "GameplayTagContainer.h"
#include "MatterCatalogEntry.h"
#include "MatterGenerationSubsystem.generated.h"

class UMatterDefinition;
class UMatterCatalog;
class UMatterCatalogEntry;
class UMatterVisualExtension;
class IAssetTools;

/**
 * EMatterTier
 * Identifies which stage of the matter generation pipeline a request
 * targets. Each tier is produced by a specific extension rule, so
 * caller code never has to know how the tier is constructed - it
 * just selects the tier and asks the subsystem for it.
 */
UENUM(BlueprintType)
enum class EMatterTier : uint8
{
	/** Raw material (from UMatterCatalog data). */
	Core,
	/** First form-derivation step (UMatterTransformationExtension::CreateNextForm). */
	Transformation,
	/** Final refined form (UMatterRefineryExtension::CreateRefined). */
	Refined
};

/**
 * FMatterGenerationRequest
 * Per-call request payload. Decouples "what to generate" from "how to
 * generate" so callers (right-click menu, blueprint utility, automation)
 * can describe the work in data without knowing the subsystem's API.
 */
USTRUCT(BlueprintType)
struct MATTERCOREEDITOR_API FMatterGenerationRequest
{
	GENERATED_BODY()

	/** Catalog to read material rows from. Required. */
	UPROPERTY(BlueprintReadWrite, Category = "Matter Generation")
	TObjectPtr<UMatterCatalog> Catalog = nullptr;

	/**
	 * Optional root package path override. If empty, the subsystem uses
	 * Catalog->RootPackagePath if set, otherwise the catalog's own folder.
	 */
	UPROPERTY(BlueprintReadWrite, Category = "Matter Generation")
	FString RootPackagePathOverride = TEXT("");

	/**
	 * Optional subset of material names to generate. If empty, the
	 * subsystem generates every row in the catalog.
	 */
	UPROPERTY(BlueprintReadWrite, Category = "Matter Generation")
	TArray<FName> MaterialNameFilter;
};

/**
 * UMatterGenerationSubsystem
 *
 * Single source of truth for "produce matter assets from a catalog".
 * The subsystem is the service layer that:
 *   - reads designer-editable FMatterCatalogEntry rows from UMatterCatalog,
 *   - drives the per-tier extension rules (UMatterTransformationExtension,
 *     UMatterRefineryExtension) to derive the next tier,
 *   - attaches an empty UMatterVisualExtension to each generated tier
 *     (BaseColor copied from the catalog row; StaticMesh and MaterialInstance
 *     intentionally left null for the designer to fill in via the details
 *     panel — the pipeline does NOT auto-generate material assets),
 *   - persists each tier via IAssetTools::CreateAsset (no manual NewObject
 *     + CreatePackage) and saves at the end via UPackageTools.
 *
 * VSA: this is the only place that knows how to walk the 3-tier pipeline.
 * The data (catalog) and the rules (extensions) are owned by their own
 * modules; the subsystem just orchestrates.
 *
 * SOLID: orchestrator only. No material-specific magic numbers - everything
 * is read from the catalog row or the extension's data.
 */
UCLASS(BlueprintType)
class MATTERCOREEDITOR_API UMatterGenerationSubsystem : public UEditorSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * Returns the singleton subsystem. Convenience accessor for callers
	 * (right-click menu, asset actions, blueprint utility) that don't have
	 * a subsystem container reference handy.
	 */
	static UMatterGenerationSubsystem* Get();

	/**
	 * Generate the full 3-tier pipeline for every row in Request.Catalog
	 * (or the MaterialNameFilter subset, if set). Honors Catalog->Mode:
	 *   - CoreOnly: just tier 0.
	 *   - CoreAndTransformation: tiers 0 and 1.
	 *   - AllTiers: tiers 0, 1, 2.
	 *
	 * The whole batch runs inside a single FScopedTransaction so the
	 * designer can undo the entire generation with one Ctrl+Z.
	 *
	 * Result.Generated holds every UMatterDefinition that was created
	 * during this call (in tier order). Result.Errors is a human-readable
	 * list of failures.
	 */
	UFUNCTION(BlueprintCallable, Category = "Matter|Generation")
	FMatterGenerationResult Generate(const FMatterGenerationRequest& Request);

	/**
	 * Generate a single tier for a single material. Useful for re-running
	 * just the Refined tier after the user tweaks the Yields table on a
	 * UMatterRefineryExtension, without re-creating the Core and
	 * Transformation tiers.
	 *
	 * @param MaterialName Must match a row in Catalog->Entries.
	 * @return The newly created UMatterDefinition, or nullptr on failure.
	 *         Failure reasons are added to OutErrors.
	 */
	UFUNCTION(BlueprintCallable, Category = "Matter|Generation")
	UMatterDefinition* GenerateSingleTier(
		UMatterCatalog* Catalog,
		FName MaterialName,
		EMatterTier Tier,
		TArray<FString>& OutErrors);

private:
	// ---- Per-tier creators (each one mirrors a step in the pipeline) ----

	/** Build a Core (Raw) tier asset from a single catalog entry. */
	UMatterDefinition* CreateCoreTier(
		const FMatterCatalogEntry& Entry,
		const FString& RootPath,
		IAssetTools& AssetTools,
		TArray<FString>& OutErrors);

	/**
	 * Derive a Transformation tier from an existing Core tier by delegating
	 * to UMatterTransformationExtension::CreateNextForm. The derived
	 * UMatterDefinition is transient; the caller persists it.
	 */
	UMatterDefinition* CreateTransformationTier(
		UMatterDefinition* Core,
		const FString& RootPath,
		IAssetTools& AssetTools,
		TArray<FString>& OutErrors);

	/**
	 * Derive a Refined tier from an existing Transformation tier by
	 * delegating to UMatterRefineryExtension::CreateRefined. The derived
	 * UMatterDefinition is transient; the caller persists it.
	 */
	UMatterDefinition* CreateRefinedTier(
		UMatterDefinition* Transformed,
		const FString& RootPath,
		IAssetTools& AssetTools,
		TArray<FString>& OutErrors);

	// ---- Asset helpers ----

	/**
	 * Create a UMatterVisualExtension configured for one tier. The
	 * extension's BaseColor is populated from the catalog row; the
	 * StaticMesh and MaterialInstance are intentionally left null so
	 * the designer can fill them in via the details panel. The runtime
	 * UMatterVisualProcessor falls back to UMatterVisualSchema defaults
	 * (form-keyed mesh map, then RawOreMesh) and the engine default
	 * material when these fields are null.
	 *
	 * The pipeline does not generate material assets. Each generated
	 * tier's visual is a pure data carrier until a designer assigns a
	 * mesh and material via the editor's details panel.
	 */
	static UMatterVisualExtension* CreateVisualExtension(
		UMatterDefinition* Owner,
		const FLinearColor& BaseColor);

	// ---- Path / naming helpers ----

	/** Pick the Raw form name for a given catalog category. */
	static FName RawFormNameForCategory(const FGameplayTag& Category);

	/** Build the asset name (e.g. "M_Iron_Ore") from its parts. */
	static FString MakeAssetName(FName MaterialName, FName FormName, const TCHAR* Prefix);

	/** Build the package path (e.g. "/Game/Matter/Iron/M_Iron_Ore"). */
	static FString MakePackagePath(const FString& RootPath, FName MaterialName, const FString& AssetName);

	/** Resolve the effective root path, honoring catalog override + filter. */
	static FString ResolveRootPath(const UMatterCatalog* Catalog, const FString& Override);
};
