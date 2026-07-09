// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Factories/Factory.h"
#include "MatterCatalogFactory.generated.h"

/**
 * UMatterCatalogFactory
 *
 * Explicit factory that makes UMatterCatalog appear in the
 * "Add → Miscellaneous → Data Asset" submenu with a clear, human-readable
 * name. Without this factory, UE's auto-discovery sometimes omits the
 * entry on first editor launch (the submenu is cached on session start).
 *
 * Behavior:
 *   - Right-click in Content Browser → Add → Miscellaneous → Data Asset
 *     → "Matter Catalog" (with the catalog icon).
 *   - Creates an empty UMatterCatalog; PostInitProperties on the catalog
 *     auto-populates the default starter library (Iron, Oak, Granite, ...).
 */
UCLASS()
class MATTERCOREEDITOR_API UMatterCatalogFactory : public UFactory
{
	GENERATED_BODY()

public:
	UMatterCatalogFactory();

	virtual UObject* FactoryCreateNew(
		UClass* InClass,
		UObject* InParent,
		FName InName,
		EObjectFlags Flags,
		UObject* Context,
		FFeedbackContext* Warn) override;

	virtual uint32 GetMenuCategories() const override;
};
