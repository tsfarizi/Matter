// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

enum class EMatterPresetType : uint8;

/**
 * Helper for EMatterPresetType enum reflection and categorization
 * Provides single source of truth for material enumeration logic
 */
class MATTEREDITORUI_API FMaterialEnumHelper
{
public:
	struct FMaterialCategory
	{
		FText Name;
		TArray<FName> Materials;
	};

	/** Get all materials organized by category (Metals, Woods, Stones) */
	static TArray<FMaterialCategory> GetMaterialCategories();

	/** Convert material name to preset type enum */
	static bool NameToPresetType(const FName& MaterialName, EMatterPresetType& OutPresetType);

	/** Convert preset type enum to material name */
	static FName PresetTypeToName(EMatterPresetType PresetType);

private:
	/** Determine if a material name marks a new category boundary */
	static bool IsCategoryBoundary(const FString& MaterialName, FText& OutCategoryName);
};
