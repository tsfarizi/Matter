// Copyright Teuku. All Rights Reserved.

#include "MatterCatalogFactory.h"
#include "MatterCatalogEntry.h"
#include "MatterDefinition.h"
#include "AssetTypeCategories.h"

UMatterCatalogFactory::UMatterCatalogFactory()
{
	SupportedClass = UMatterCatalog::StaticClass();
	bCreateNew = true;
	bEditAfterNew = true;
}

UObject* UMatterCatalogFactory::FactoryCreateNew(
	UClass* InClass,
	UObject* InParent,
	FName InName,
	EObjectFlags Flags,
	UObject* Context,
	FFeedbackContext* Warn)
{
	// UE creates the package and the asset via the standard factory path.
	// The catalog is created empty - the designer seeds it with the
	// default starter library by clicking the "Populate Default Entries"
	// button on the details panel once the editor has fully loaded. We
	// do not auto-populate here, because at factory-creation time the
	// MatterSystem module's native gameplay tags may not be registered
	// yet, which produced invalid FGameplayTag rows under the old
	// auto-populate flow.
	return NewObject<UMatterCatalog>(InParent, InClass, InName, Flags);
}

uint32 UMatterCatalogFactory::GetMenuCategories() const
{
	// Surface under "Miscellaneous" so it shows up in the standard
	// Add menu alongside the base "Data Asset" entry.
	return EAssetTypeCategories::Misc;
}
