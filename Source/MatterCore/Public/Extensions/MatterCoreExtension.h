// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MatterExtension.h"
#include "PrimalTypes.h"
#include "MatterPresets.h"
#include "MatterCoreExtension.generated.h"

/**
 * UMatterCoreExtension
 * Core extension handling physics and economy data for materials.
 * 
 * This is the foundational module that registers:
 * - FMatterPhysicalFragment: Mass, Volume, Material properties
 * - FMatterStatFragment: Durability, Quality state
 * - FMatterItemTag: System identity marker
 */
UCLASS(meta = (DisplayName = "Core Extension"))
class MATTERCORE_API UMatterCoreExtension : public UMatterExtension
{
	GENERATED_BODY()

public:
	// -------------------------------------------------------------------------
	// Physical Properties
	// -------------------------------------------------------------------------

	/** Physical properties of the material (mass, volume, material tag) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Physics")
	FPhysicalInfo PhysicalInfo;

	/** Hardness coefficient of the material (used for impact/damage calculations) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Physics", meta = (ClampMin = "0.0"))
	float MaterialHardness = 1.0f;

	// -------------------------------------------------------------------------
	// Durability
	// -------------------------------------------------------------------------

	/** Durability value range (min, max, default) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Durability")
	FStatRange DurabilityRange;

	/** Initial durability as percentage of maximum (0.0 to 1.0). Default = 1.0 (full) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Durability|Initial State", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float InitialDurabilityPercent = 1.0f;

	// -------------------------------------------------------------------------
	// Economy
	// -------------------------------------------------------------------------

	/** Base price value range (min, max, default) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy")
	FStatRange BasePriceRange;

	/** Quality state including rarity tier */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy")
	FQualityState QualityState;

	/** Initial quality alpha (0.0 to 1.0). Default = 1.0 (pristine) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy|Initial State", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float InitialQualityAlpha = 1.0f;

	// -------------------------------------------------------------------------
	// Extension Interface
	// -------------------------------------------------------------------------

	/** Bakes extension data into the entity template */
	virtual void Bake(FMassEntityTemplateBuildContext& BuildContext) const override;

	/**
	 * Copies all editable fields from Source into this extension. Used by the
	 * editor pipeline (and other extensions) to clone Core data into a new
	 * tier asset without re-listing every field at each call site.
	 */
	void CopyFrom(const UMatterCoreExtension* Source);

	virtual FText GetDisplayName() const override
	{
		return FText::FromString(TEXT("Core (Physics & Economy)"));
	}
};
