// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "PrimalTypes.h"
#include "MatterDefinitionData.generated.h"

/**
 * FMatterDefinitionData
 * Data transfer struct containing all properties needed to create a UMatterDefinition.
 * Used by factory functions to simplify preset material creation.
 */
USTRUCT(BlueprintType)
struct MATTERCORE_API FMatterDefinitionData
{
	GENERATED_BODY()

	// -------------------------------------------------------------------------
	// Identity
	// -------------------------------------------------------------------------

	/** Display name of the material substance (e.g., Iron, Teak) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Identity")
	FName MaterialName;

	/** Display name of the form (e.g., Ore, Ingot, Plank) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Identity")
	FName FormName;

	/** Gameplay tag for material categorization (e.g., Material.Metal.Iron) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Identity")
	FGameplayTag MaterialTag;

	/** Gameplay tag for physical form (e.g., Refinery.Form.Ingot) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Identity")
	FGameplayTag FormTag;

	// -------------------------------------------------------------------------
	// Physics & Economy
	// -------------------------------------------------------------------------

	/** Physical properties (mass, volume, material tag) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics")
	FPhysicalInfo PhysicalInfo;

	/** Durability value range */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics")
	FStatRange DurabilityRange;

	/** Base price value range */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Economy")
	FStatRange BasePriceRange;

	/** Quality state with rarity tier */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Economy")
	FQualityState QualityState;

	// -------------------------------------------------------------------------
	// Helpers
	// -------------------------------------------------------------------------

	/** Returns asset name combining material and form (e.g., Iron_Ingot) */
	FString GetAssetName() const
	{
		if (FormName.IsNone())
		{
			return MaterialName.ToString();
		}
		return FString::Printf(TEXT("%s_%s"), *MaterialName.ToString(), *FormName.ToString());
	}

	FMatterDefinitionData() = default;
};
