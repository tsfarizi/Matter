// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MatterTagLibrary.generated.h"

/**
 * UMatterTagLibrary
 * Central authority for material / form / trait tag construction. The whole
 * codebase routes through this library so the tag namespace is owned in a
 * single place — processors, schemas, and the editor catalog all share
 * these constants instead of scattering RequestGameplayTag calls.
 */
UCLASS()
class MATTERCORE_API UMatterTagLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	// ----- Form name FName constants (bare form names; wrap with Form. to
	//       produce a tag). Used for translation between typed FName fields
	//       and FGameplayTag form tags. -----
	static const FName FormName_Raw;
	static const FName FormName_Ore;
	static const FName FormName_Log;
	static const FName FormName_Stone;
	static const FName FormName_Nugget;
	static const FName FormName_Beam;
	static const FName FormName_Block;
	static const FName FormName_Ingot;
	static const FName FormName_Plank;
	static const FName FormName_Polished;
	static const FName FormName_Refined;
	static const FName FormName_Blade;
	static const FName FormName_Hammer;
	static const FName FormName_Hilt;

	// ----- Category FName constants. -----
	static const FName Category_Metal;
	static const FName Category_Wood;
	static const FName Category_Stone;

	// ----- Domain root tags (fully-qualified FName constants). -----
	static const FName Material_Metal;
	static const FName Material_Wood;
	static const FName Material_Stone;

	// ----- Form domain root tags. -----
	static const FName Form_Raw;
	static const FName Form_Industrial;

	// ----- Rarity tags. -----
	static const FName Rarity_Common;
	static const FName Rarity_Uncommon;
	static const FName Rarity_Rare;
	static const FName Rarity_Epic;
	static const FName Rarity_Legendary;

	// ----- Refinery tier tags. -----
	static const FName Refinery_Tier_Ore;
	static const FName Refinery_Tier_Nugget;
	static const FName Refinery_Tier_Ingot;
	static const FName Refinery_Tier_Plank;
	static const FName Refinery_Tier_Polished;

	// ----- Pre-built form tag constants (used by processors / schemas to
	//       avoid RequestGameplayTag magic strings at every call site). -----
	static const FName Form_Raw_Ore;
	static const FName Form_Weapon_Blade;
	static const FName Form_Weapon_Hammer;
	static const FName Form_Component_Hilt;

	// ----- Trait tag constants (lookup keys for runtime processor logic). -----
	// These are the FIXED trait names referenced from processors. Designers
	// may register additional Trait.* tags freely; the ones below are the
	// canonical names baked into the assembly/visual logic.
	static const FName Trait_Material_Brittle;
	static const FName Trait_VibrationDamping;

	/**
	 * Builds a fully-qualified material tag of the form
	 *   "Material.<Category>.<MaterialName>.<Form>"
	 * from the three components.
	 */
	UFUNCTION(BlueprintCallable, Category = "Matter|Tags")
	static FGameplayTag MakeMaterialTag(const FName& Category, const FName& MaterialName, const FName& Form);

	/**
	 * Overload that takes a typed category tag (e.g. "Material.Metal") and
	 * strips the "Material." prefix internally so callers passing the picker
	 * value directly do not produce double-prefixed tags.
	 */
	static FGameplayTag MakeMaterialTag(const FGameplayTag& Category, const FName& MaterialName, const FName& Form);

	/**
	 * Returns a form tag of the form "Form.<FormName>".
	 * Returns an empty tag if FormName is None.
	 */
	UFUNCTION(BlueprintCallable, Category = "Matter|Tags")
	static FGameplayTag MakeFormTag(const FName& FormName);

	/**
	 * Strips the form segment from a material tag and returns the bare
	 * material name. For "Material.Metal.Iron.Ore" returns "Iron".
	 * Returns NAME_None if the tag is invalid.
	 */
	UFUNCTION(BlueprintCallable, Category = "Matter|Tags")
	static FName ExtractMaterialName(const FGameplayTag& MaterialTag);

	/**
	 * Replaces the form segment of a material tag with NewFormName.
	 * For "Material.Metal.Iron.Ore" and NewFormName="Ingot" returns
	 * "Material.Metal.Iron.Ingot". Returns an empty tag if MaterialTag
	 * is invalid.
	 */
	UFUNCTION(BlueprintCallable, Category = "Matter|Tags")
	static FGameplayTag ReplaceMaterialForm(const FGameplayTag& MaterialTag, const FName& NewFormName);
};
