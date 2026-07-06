// Copyright Epic Games, Inc. All Rights Reserved.

#include "MatterSystem.h"
#include "GameplayTagsManager.h"
#include "MatterTagLibrary.h"

void FMatterSystemModule::StartupModule()
{
	RegisterGameplayTags();
}

void FMatterSystemModule::ShutdownModule()
{
}

void FMatterSystemModule::RegisterGameplayTags()
{
	UGameplayTagsManager& TagManager = UGameplayTagsManager::Get();

	// Material domain roots
	TagManager.AddNativeGameplayTag(UMatterTagLibrary::Material_Metal, TEXT("Metal materials"));
	TagManager.AddNativeGameplayTag(UMatterTagLibrary::Material_Wood,  TEXT("Wood materials"));
	TagManager.AddNativeGameplayTag(UMatterTagLibrary::Material_Stone, TEXT("Stone materials"));

	// Form roots
	TagManager.AddNativeGameplayTag(UMatterTagLibrary::Form_Raw,        TEXT("Raw (unprocessed) forms"));
	TagManager.AddNativeGameplayTag(UMatterTagLibrary::Form_Industrial, TEXT("Industrial (processed) forms"));

	// Pre-built form tags referenced by processors / schemas (so the
	// FGameplayTag::RequestGameplayTag(..., false) calls at call sites
	// resolve to valid tags instead of silently no-op'ing).
	TagManager.AddNativeGameplayTag(UMatterTagLibrary::Form_Raw_Ore,         TEXT("Raw ore form (default)"));
	TagManager.AddNativeGameplayTag(UMatterTagLibrary::Form_Weapon_Blade,    TEXT("Weapon blade form (scaling rule)"));
	TagManager.AddNativeGameplayTag(UMatterTagLibrary::Form_Weapon_Hammer,   TEXT("Weapon hammer form (scaling rule)"));
	TagManager.AddNativeGameplayTag(UMatterTagLibrary::Form_Component_Hilt,  TEXT("Component hilt form (assembly rule)"));

	// Rarity
	TagManager.AddNativeGameplayTag(UMatterTagLibrary::Rarity_Common,    TEXT("Common rarity"));
	TagManager.AddNativeGameplayTag(UMatterTagLibrary::Rarity_Uncommon,  TEXT("Uncommon rarity"));
	TagManager.AddNativeGameplayTag(UMatterTagLibrary::Rarity_Rare,      TEXT("Rare rarity"));
	TagManager.AddNativeGameplayTag(UMatterTagLibrary::Rarity_Epic,      TEXT("Epic rarity"));
	TagManager.AddNativeGameplayTag(UMatterTagLibrary::Rarity_Legendary, TEXT("Legendary rarity"));

	// Refinery tier roots
	TagManager.AddNativeGameplayTag(FName(TEXT("Refinery.Tier")),                  TEXT("Refinery tier root"));
	TagManager.AddNativeGameplayTag(UMatterTagLibrary::Refinery_Tier_Ore,          TEXT("Raw ore tier"));
	TagManager.AddNativeGameplayTag(UMatterTagLibrary::Refinery_Tier_Nugget,       TEXT("Intermediate nugget tier"));
	TagManager.AddNativeGameplayTag(UMatterTagLibrary::Refinery_Tier_Ingot,        TEXT("Final ingot tier"));
	TagManager.AddNativeGameplayTag(UMatterTagLibrary::Refinery_Tier_Plank,        TEXT("Final plank tier"));
	TagManager.AddNativeGameplayTag(UMatterTagLibrary::Refinery_Tier_Polished,     TEXT("Final polished tier"));

	// Physical traits
	TagManager.AddNativeGameplayTag(FName(TEXT("Physical.Trait")),              TEXT("Physical material traits"));
	TagManager.AddNativeGameplayTag(FName(TEXT("Physical.Trait.Flammable")),   TEXT("Material can catch fire"));
	TagManager.AddNativeGameplayTag(FName(TEXT("Physical.Trait.Conductor")),   TEXT("Material conducts electricity"));
	TagManager.AddNativeGameplayTag(FName(TEXT("Physical.Trait.Magnetic")),     TEXT("Material is magnetic"));
	TagManager.AddNativeGameplayTag(FName(TEXT("Physical.Trait.Buoyant")),     TEXT("Material floats in water"));

	// Material / component trait tags (lookup keys baked into processor logic).
	// These are the canonical trait names; designers can register additional
	// Trait.* tags freely without breaking the runtime.
	TagManager.AddNativeGameplayTag(UMatterTagLibrary::Trait_Material_Brittle,    TEXT("Material is brittle (assembly rule)"));
	TagManager.AddNativeGameplayTag(UMatterTagLibrary::Trait_VibrationDamping,    TEXT("Hilt dampens vibration (counters brittle)"));

	// Progression
	TagManager.AddNativeGameplayTag(FName(TEXT("Progression.Phase")),            TEXT("Progression gating phases"));
	TagManager.AddNativeGameplayTag(FName(TEXT("Progression.Phase.Basic")),      TEXT("Basic phase - Merchant access"));
	TagManager.AddNativeGameplayTag(FName(TEXT("Progression.Phase.Quality")),    TEXT("Quality phase - Analysis access"));
	TagManager.AddNativeGameplayTag(FName(TEXT("Progression.Phase.Advanced")),  TEXT("Advanced phase - Facility access"));

	// Resources
	TagManager.AddNativeGameplayTag(FName(TEXT("Resource.Durability")), TEXT("Item durability resource"));
}

IMPLEMENT_MODULE(FMatterSystemModule, MatterSystem)
