// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "MatterTagLibrary.h"
#include "MatterVisualSchema.generated.h"

class UStaticMesh;

/**
 * UMatterVisualSchema
 *
 * Designer-editable form-level visual defaults. Per-material visual
 * data (mesh, material instance, color) lives on the per-definition
 * UMatterVisualExtension; this schema is the thin fallback layer for
 * defaults that the user wants to share across an entire form category
 * (e.g. "all raw ores share a cube mesh", "all ingots share a bar mesh").
 *
 * The runtime resolution chain in UMatterVisualProcessor is:
 *   1. UMatterVisualExtension on the definition (if valid)
 *   2. FormMeshDefaults lookup by the entity's current form tag
 *   3. RawOreMesh (only when the form is Form.Raw.Ore)
 *   4. nullptr (entity renders with engine default, no warning)
 *
 * Designers add new entries to FormMeshDefaults from the editor;
 * no C++ recompile is required to support a new form.
 */
UCLASS(BlueprintType)
class MATTERVISUAL_API UMatterVisualSchema : public UDataAsset
{
	GENERATED_BODY()

public:
	/**
	 * Per-form default static mesh. Keyed by the entity's current
	 * FGameplayTag form tag (e.g. "Form.Industrial.Ingot" -> bar mesh).
	 * This is the layer that handles "all ingots look the same unless
	 * a specific material overrides them via UMatterVisualExtension::StaticMesh".
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TMap<FGameplayTag, TSoftObjectPtr<UStaticMesh>> FormMeshDefaults;

	/**
	 * Ultimate fallback for the Raw form. Used when the form is
	 * Form.Raw.Ore (or any other raw variant the designer has not
	 * explicitly mapped in FormMeshDefaults). Leaving this empty
	 * is valid - the processor just leaves the visual fragment unbound.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TSoftObjectPtr<UStaticMesh> RawOreMesh = nullptr;

	/**
	 * Calculates the visual scale for a weapon part based on its physical properties.
	 * Used by the assembly layer to size weapon-piece visuals procedurally.
	 */
	UFUNCTION(BlueprintCallable, Category = "Visual")
	static FVector GetScaleForMatter(float Volume, FGameplayTag FormTag)
	{
		// Simple procedural scaling logic derived from Mass and Volume.
		// Assuming standard density = 1.0, Scale 1.0 = Volume 1000 (10x10x10 cube).

		if (Volume <= 0.0f)
		{
			return FVector::OneVector;
		}

		// Cube root of volume ratio to get linear scale factor
		float LinearScale = FMath::Pow(Volume / 1000.0f, 1.0f / 3.0f);

		// Logika Penskalaan Non-Uniform
		if (FormTag.MatchesTag(FGameplayTag::RequestGameplayTag(UMatterTagLibrary::Form_Weapon_Blade)))
		{
			// Blade: Elongated X (Length), thinner Y/Z
			return FVector(LinearScale * 2.5f, LinearScale * 0.4f, LinearScale * 0.1f);
		}
		else if (FormTag.MatchesTag(FGameplayTag::RequestGameplayTag(UMatterTagLibrary::Form_Weapon_Hammer)))
		{
			// Hammer: Bulkier, uniform head
			return FVector(LinearScale * 1.2f, LinearScale * 1.2f, LinearScale * 1.5f);
		}

		return FVector(LinearScale);
	}
};
