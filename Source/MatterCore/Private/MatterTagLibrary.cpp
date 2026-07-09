// Copyright Teuku. All Rights Reserved.

#include "MatterTagLibrary.h"

// =========================================================================
// Form name FName constants
// =========================================================================
const FName UMatterTagLibrary::FormName_Raw       = FName(TEXT("Raw"));
const FName UMatterTagLibrary::FormName_Ore      = FName(TEXT("Ore"));
const FName UMatterTagLibrary::FormName_Log      = FName(TEXT("Log"));
const FName UMatterTagLibrary::FormName_Stone    = FName(TEXT("Stone"));
const FName UMatterTagLibrary::FormName_Nugget   = FName(TEXT("Nugget"));
const FName UMatterTagLibrary::FormName_Beam     = FName(TEXT("Beam"));
const FName UMatterTagLibrary::FormName_Block    = FName(TEXT("Block"));
const FName UMatterTagLibrary::FormName_Ingot    = FName(TEXT("Ingot"));
const FName UMatterTagLibrary::FormName_Plank    = FName(TEXT("Plank"));
const FName UMatterTagLibrary::FormName_Polished = FName(TEXT("Polished"));
const FName UMatterTagLibrary::FormName_Refined  = FName(TEXT("Refined"));
const FName UMatterTagLibrary::FormName_Blade    = FName(TEXT("Blade"));
const FName UMatterTagLibrary::FormName_Hammer   = FName(TEXT("Hammer"));
const FName UMatterTagLibrary::FormName_Hilt     = FName(TEXT("Hilt"));

// =========================================================================
// Category FName constants
// =========================================================================
const FName UMatterTagLibrary::Category_Metal = FName(TEXT("Metal"));
const FName UMatterTagLibrary::Category_Wood  = FName(TEXT("Wood"));
const FName UMatterTagLibrary::Category_Stone = FName(TEXT("Stone"));

// =========================================================================
// Domain root tags (fully-qualified)
// =========================================================================
const FName UMatterTagLibrary::Material_Metal = FName(TEXT("Material.Metal"));
const FName UMatterTagLibrary::Material_Wood  = FName(TEXT("Material.Wood"));
const FName UMatterTagLibrary::Material_Stone = FName(TEXT("Material.Stone"));

// Form domain root tags.
const FName UMatterTagLibrary::Form_Raw        = FName(TEXT("Form.Raw"));
const FName UMatterTagLibrary::Form_Industrial = FName(TEXT("Form.Industrial"));

// Rarity tags.
const FName UMatterTagLibrary::Rarity_Common    = FName(TEXT("Rarity.Common"));
const FName UMatterTagLibrary::Rarity_Uncommon  = FName(TEXT("Rarity.Uncommon"));
const FName UMatterTagLibrary::Rarity_Rare      = FName(TEXT("Rarity.Rare"));
const FName UMatterTagLibrary::Rarity_Epic      = FName(TEXT("Rarity.Epic"));
const FName UMatterTagLibrary::Rarity_Legendary = FName(TEXT("Rarity.Legendary"));

// Refinery tier tags.
const FName UMatterTagLibrary::Refinery_Tier_Ore      = FName(TEXT("Refinery.Tier.Ore"));
const FName UMatterTagLibrary::Refinery_Tier_Nugget   = FName(TEXT("Refinery.Tier.Nugget"));
const FName UMatterTagLibrary::Refinery_Tier_Ingot    = FName(TEXT("Refinery.Tier.Ingot"));
const FName UMatterTagLibrary::Refinery_Tier_Plank    = FName(TEXT("Refinery.Tier.Plank"));
const FName UMatterTagLibrary::Refinery_Tier_Polished = FName(TEXT("Refinery.Tier.Polished"));

// Pre-built form tag constants.
const FName UMatterTagLibrary::Form_Raw_Ore        = FName(TEXT("Form.Raw.Ore"));
const FName UMatterTagLibrary::Form_Weapon_Blade   = FName(TEXT("Form.Weapon.Blade"));
const FName UMatterTagLibrary::Form_Weapon_Hammer  = FName(TEXT("Form.Weapon.Hammer"));
const FName UMatterTagLibrary::Form_Component_Hilt = FName(TEXT("Form.Component.Hilt"));

// Trait tag constants.
const FName UMatterTagLibrary::Trait_Material_Brittle  = FName(TEXT("Trait.Material.Brittle"));
const FName UMatterTagLibrary::Trait_VibrationDamping  = FName(TEXT("Trait.VibrationDamping"));

FGameplayTag UMatterTagLibrary::MakeMaterialTag(const FName& Category, const FName& MaterialName, const FName& Form)
{
	if (Category.IsNone() || MaterialName.IsNone() || Form.IsNone())
	{
		return FGameplayTag();
	}
	const FString TagStr = FString::Printf(TEXT("Material.%s.%s.%s"),
		*Category.ToString(), *MaterialName.ToString(), *Form.ToString());
	// ErrorIfNotFound=false: callers may build a tag before MatterSystem has
	// registered the root categories; the tag will become valid once
	// registered, and the caller is expected to validate via IsValid().
	return FGameplayTag::RequestGameplayTag(FName(*TagStr), /*ErrorIfNotFound*/ false);
}

FGameplayTag UMatterTagLibrary::MakeMaterialTag(const FGameplayTag& Category, const FName& MaterialName, const FName& Form)
{
	// Strip the "Material." prefix from the typed category tag so the FName
	// overload produces a single "Material." prefix in the final tag.
	const FString CategoryStr = Category.ToString();
	int32 LastDotIdx = INDEX_NONE;
	if (CategoryStr.FindLastChar(TEXT('.'), LastDotIdx))
	{
		const FName BareCategory(*CategoryStr.RightChop(LastDotIdx + 1));
		return MakeMaterialTag(BareCategory, MaterialName, Form);
	}
	return MakeMaterialTag(*CategoryStr, MaterialName, Form);
}

FGameplayTag UMatterTagLibrary::MakeFormTag(const FName& FormName)
{
	if (FormName.IsNone())
	{
		return FGameplayTag();
	}
	const FString TagStr = FString::Printf(TEXT("Form.%s"), *FormName.ToString());
	return FGameplayTag::RequestGameplayTag(FName(*TagStr), /*ErrorIfNotFound*/ false);
}

FName UMatterTagLibrary::ExtractMaterialName(const FGameplayTag& MaterialTag)
{
	if (!MaterialTag.IsValid())
	{
		return NAME_None;
	}
	// "Material.<Category>.<Material>.<Form>" -> "<Material>"
	const FString TagStr = MaterialTag.ToString();
	TArray<FString> Parts;
	TagStr.ParseIntoArray(Parts, TEXT("."), /*InCullEmpty*/ true);
	// Expected: [ "Material", Category, Material, Form ]
	if (Parts.Num() >= 4)
	{
		return FName(*Parts[2]);
	}
	return NAME_None;
}

FGameplayTag UMatterTagLibrary::ReplaceMaterialForm(const FGameplayTag& MaterialTag, const FName& NewFormName)
{
	if (!MaterialTag.IsValid() || NewFormName.IsNone())
	{
		return FGameplayTag();
	}
	const FString TagStr = MaterialTag.ToString();
	TArray<FString> Parts;
	TagStr.ParseIntoArray(Parts, TEXT("."), /*InCullEmpty*/ true);
	if (Parts.Num() < 4)
	{
		return FGameplayTag();
	}
	Parts[3] = NewFormName.ToString();
	const FString NewTagStr = FString::Join(Parts, TEXT("."));
	return FGameplayTag::RequestGameplayTag(FName(*NewTagStr), /*ErrorIfNotFound*/ false);
}
