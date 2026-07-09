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
	// UMatterCatalog::PostInitProperties auto-populates default entries
	// (Iron/Oak/Granite) for brand-new instances, so we don't need to
	// fill anything in here.
	return NewObject<UMatterCatalog>(InParent, InClass, InName, Flags);
}

uint32 UMatterCatalogFactory::GetMenuCategories() const
{
	// Surface under "Miscellaneous" so it shows up in the standard
	// Add menu alongside the base "Data Asset" entry.
	return EAssetTypeCategories::Misc;
}
