// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "MatterDefinition.generated.h"

class UMatterExtension;

/**
 * UMatterDefinition
 * Data Asset that defines a material type with modular extension architecture.
 * Serves as the "DNA" layer containing identity and behavioral modules.
 * 
 * Architecture:
 * - MaterialTag: Unique material identifier (required)
 * - Extensions: Polymorphic array of modular feature modules
 * 
 * Each extension (UMatterCoreExtension, etc.) is responsible for registering
 * its specific fragments and tags during the entity baking process.
 * 
 * Adding new features requires:
 * 1. Create a new C++ class derived from UMatterExtension
 * 2. Add the extension to the Extensions array in Editor
 * No modifications to core MatterCore or MatterSystem code required.
 */
UCLASS(BlueprintType)
class MATTERCORE_API UMatterDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
public:
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

	// -------------------------------------------------------------------------
	// Identity
	// -------------------------------------------------------------------------

	/** Material type tag for categorization (e.g., Material.Metal.Iron) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Identity", meta = (Categories = "Material"))
	FGameplayTag MaterialTag;

	// -------------------------------------------------------------------------
	// Extensions
	// -------------------------------------------------------------------------

	/**
	 * Modular extension array.
	 * Each extension carries its own data and baking logic.
	 * 
	 * Instanced: Each UMatterDefinition has unique extension instances
	 * that can be configured independently in the editor.
	 */
	UPROPERTY(EditDefaultsOnly, Instanced, Category = "Extensions")
	TArray<TObjectPtr<UMatterExtension>> Extensions;

	// -------------------------------------------------------------------------
	// Query Helpers
	// -------------------------------------------------------------------------

	/** Returns the first extension of the specified type, or nullptr if not found */
	template<typename T>
	T* GetExtension() const
	{
		for (UMatterExtension* Extension : Extensions)
		{
			if (T* TypedExtension = Cast<T>(Extension))
			{
				return TypedExtension;
			}
		}
		return nullptr;
	}

	/** Returns true if this definition has an extension of the specified type */
	template<typename T>
	bool HasExtension() const
	{
		return GetExtension<T>() != nullptr;
	}
};
