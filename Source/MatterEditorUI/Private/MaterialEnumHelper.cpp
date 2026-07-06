// Copyright Teuku. All Rights Reserved.

#include "MaterialEnumHelper.h"
#include "MatterDefinitionFactory.h"

TArray<FMaterialEnumHelper::FMaterialCategory> FMaterialEnumHelper::GetMaterialCategories()
{
	TArray<FMaterialCategory> Categories;
	const UEnum* PresetEnum = StaticEnum<EMatterPresetType>();
	
	if (!PresetEnum)
	{
		UE_LOG(LogTemp, Error, TEXT("[MaterialEnumHelper] Failed to get EMatterPresetType enum"));
		return Categories;
	}

	FMaterialCategory* CurrentCategory = nullptr;

	for (int32 i = 0; i < PresetEnum->NumEnums() - 1; ++i)
	{
		FString EnumString = PresetEnum->GetNameStringByIndex(i);
		FString MaterialName = EnumString.Replace(TEXT("EMatterPresetType::"), TEXT(""));
		
		if (MaterialName.Contains(TEXT("Custom")))
		{
			continue;
		}

		FText CategoryName;
		if (IsCategoryBoundary(MaterialName, CategoryName))
		{
			Categories.AddDefaulted();
			CurrentCategory = &Categories.Last();
			CurrentCategory->Name = CategoryName;
		}

		if (CurrentCategory)
		{
			CurrentCategory->Materials.Add(FName(*MaterialName));
		}
	}

	return Categories;
}

bool FMaterialEnumHelper::NameToPresetType(const FName& MaterialName, EMatterPresetType& OutPresetType)
{
	const UEnum* PresetEnum = StaticEnum<EMatterPresetType>();
	if (!PresetEnum)
	{
		return false;
	}

	FString FullEnumName = FString::Printf(TEXT("EMatterPresetType::%s"), *MaterialName.ToString());
	int64 EnumValue = PresetEnum->GetValueByNameString(FullEnumName);
	
	if (EnumValue != INDEX_NONE)
	{
		OutPresetType = static_cast<EMatterPresetType>(EnumValue);
		return true;
	}

	return false;
}

FName FMaterialEnumHelper::PresetTypeToName(EMatterPresetType PresetType)
{
	const UEnum* PresetEnum = StaticEnum<EMatterPresetType>();
	if (!PresetEnum)
	{
		return NAME_None;
	}

	FString EnumString = PresetEnum->GetNameStringByValue(static_cast<int64>(PresetType));
	FString MaterialName = EnumString.Replace(TEXT("EMatterPresetType::"), TEXT(""));
	
	return FName(*MaterialName);
}

bool FMaterialEnumHelper::IsCategoryBoundary(const FString& MaterialName, FText& OutCategoryName)
{
	if (MaterialName == TEXT("Iron"))
	{
		OutCategoryName = FText::FromString(TEXT("METALS"));
		return true;
	}
	else if (MaterialName == TEXT("Oak"))
	{
		OutCategoryName = FText::FromString(TEXT("WOODS"));
		return true;
	}
	else if (MaterialName == TEXT("Granite"))
	{
		OutCategoryName = FText::FromString(TEXT("STONES"));
		return true;
	}

	return false;
}
