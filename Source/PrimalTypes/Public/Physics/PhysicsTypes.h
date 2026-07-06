// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "PhysicsTypes.generated.h"

/**
 * FPhysicalInfo
 * Core physical properties for any simulated entity or object.
 * Contains fundamental mass, volume, and material identification data.
 * 
 * Material tags follow hierarchical naming convention:
 *   - Material.Metal.Iron.Ore
 *   - Material.Wood.Oak.Log  
 *   - Material.Stone.Granite.Rock
 */
USTRUCT(BlueprintType)
struct PRIMALTYPES_API FPhysicalInfo
{
	GENERATED_BODY()

	/** Mass in kilograms (kg) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics")
	float Mass = 1.0f;

	/** Volume in cubic meters (m³) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics")
	float Volume = 0.001f;

	/** Primary material tag for categorization (e.g., Material.Metal.Iron) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics", meta = (Categories = "Material"))
	FGameplayTag MaterialTag;

	// -------------------------------------------------------------------------
	// Constructors
	// -------------------------------------------------------------------------
	
	FPhysicalInfo() = default;

	FPhysicalInfo(float InMass, float InVolume, FGameplayTag InMaterialTag = FGameplayTag())
		: Mass(InMass)
		, Volume(InVolume)
		, MaterialTag(InMaterialTag)
	{
	}

	// -------------------------------------------------------------------------
	// Material Query Helpers
	// -------------------------------------------------------------------------

	/** Returns true if this object's material matches the specified tag exactly */
	FORCEINLINE bool IsMaterial(const FGameplayTag& Tag) const
	{
		return MaterialTag.MatchesTag(Tag);
	}

	/** Returns true if this object belongs to the specified material category (hierarchical match) */
	FORCEINLINE bool IsMaterialCategory(const FGameplayTag& CategoryTag) const
	{
		return MaterialTag.MatchesTag(CategoryTag);
	}
};
