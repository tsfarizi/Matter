// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MatterExtension.h"
#include "MatterVisualExtension.generated.h"

class UStaticMesh;
class UMaterialInterface;

/**
 * UMatterVisualExtension
 *
 * Per-material visual data carrier. A pure data container - the editor
 * pipeline populates only the BaseColor from the catalog row; StaticMesh
 * and MaterialInstance are designer-assigned via the details panel.
 *
 * Resolution chain at runtime (UMatterVisualProcessor):
 *   1. UMatterVisualExtension on the definition (this) - if present and valid
 *   2. UMatterVisualSchema::FormMeshDefaults (per-form designer override)
 *   3. UMatterVisualSchema::RawOreMesh (raw form fallback)
 *   4. nullptr (entity renders with engine default)
 *
 * Material assignment chain:
 *   1. UMatterVisualExtension::MaterialInstance (if valid)
 *   2. UMaterial::GetDefaultMaterial(MD_Surface) (engine fallback)
 */
UCLASS(meta = (DisplayName = "Visual (Mesh & Material)"))
class MATTERCORE_API UMatterVisualExtension : public UMatterExtension
{
	GENERATED_BODY()

public:
	/**
	 * Base color copied from the FMatterCatalogEntry::BaseColor by the
	 * editor pipeline. Stored on the extension for designer inspection
	 * and tweaking; the value is also informational - the runtime
	 * material chain reads from UMatterVisualExtension::MaterialInstance
	 * (designer-assigned) and otherwise falls back to the engine default.
	 * Editing this color after generation does NOT retroactively update
	 * any material asset (since the pipeline no longer auto-generates one).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	FLinearColor BaseColor = FLinearColor::White;

	/**
	 * Optional designer-assignable static mesh override for this material.
	 * If valid, the runtime processor uses this mesh in preference to the
	 * schema's per-form default.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TSoftObjectPtr<UStaticMesh> StaticMesh;

	/**
	 * Optional designer-assignable material instance for this material.
	 * Soft pointer so the catalog asset can hold many definitions without
	 * forcing all materials to load at editor startup. If valid, the
	 * runtime processor creates a UMaterialInstanceDynamic from this and
	 * assigns it to slot 0 of the entity's mesh component.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TSoftObjectPtr<UMaterialInterface> MaterialInstance;

	/** Optional metallic scalar for the master material's shader. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual|Shader", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Metallic = 0.0f;

	/** Optional roughness scalar for the master material's shader. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual|Shader", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Roughness = 0.5f;

	/**
	 * Copies all editable fields from Source. Used by the editor pipeline
	 * when generating derived tiers (Transformation, Refined) so they share
	 * visual identity with the source tier. Mirrors UMatterCoreExtension::CopyFrom.
	 */
	void CopyFrom(const UMatterVisualExtension* Source);

	//~ Begin UMatterExtension
	virtual void Bake(FMassEntityTemplateBuildContext& BuildContext) const override;
	virtual FText GetDisplayName() const override
	{
		return FText::FromString(TEXT("Visual (Mesh & Material)"));
	}
	//~ End UMatterExtension
};
