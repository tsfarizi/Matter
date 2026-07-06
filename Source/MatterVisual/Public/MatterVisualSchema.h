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
 * Central visual dictionary mapping procedural combinations to static assets.
 */
UCLASS(BlueprintType)
class MATTERVISUAL_API UMatterVisualSchema : public UDataAsset
{
	GENERATED_BODY()

public:
	/**
	 * Maps a composite key (MaterialTag + FormTag) to a Static Mesh.
	 * 
	 * Strict 3-State Visual Mapping Expectations:
	 * Metals:
	 * - Form.Raw.Ore         -> Rough Cube Mesh
	 * - Form.Industrial.Nugget -> Fragment Mesh
	 * - Form.Industrial.Ingot  -> Smooth Bar Mesh
	 * 
	 * Woods:
	 * - Form.Raw.Log         -> Cylinder Mesh
	 * - Form.Industrial.Beam -> Long Box Mesh
	 * - Form.Industrial.Plank-> Thin Slab Mesh
	 * 
	 * Stones:
	 * - Form.Raw.Stone       -> Irregular Mesh
	 * - Form.Industrial.Block-> Symmetrical Cube
	 * - Form.Industrial.Polished -> Shiny Cube
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TMap<FGameplayTag, TObjectPtr<UStaticMesh>> VisualMapping;

	/**
	 * Convenience default mesh for the Form.Raw.Ore key — used by the
	 * visual processor when a full schema lookup misses. Designers
	 * can leave this empty; the processor will fall back to nullptr
	 * and the visual fragment stays unbound.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UStaticMesh> RawOreMesh = nullptr;

	/**
	 * Maps Material Tags (e.g. Material.Metal.Iron) to a base color.
	 * Used to tint the procedural shader.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TMap<FGameplayTag, FColor> MaterialColorMapping;

	/**
	 * Calculates the visual scale for a weapon part based on its physical properties.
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
