// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MatterCatalogEntry.h"
#include "MatterGenerationPipeline.generated.h"

class UMatterCatalog;

/**
 * Editor-only pipeline that materialises UMatterDefinition assets
 * (and their refinery / transformation tiers when configured) from a
 * designer-editable UMatterCatalog.
 *
 * The result struct FMatterGenerationResult is defined in MatterCore
 * (MatterCatalogEntry.h) so it can be referenced from runtime code
 * without dragging this editor module into runtime targets.
 */
UCLASS()
class MATTERCOREEDITOR_API UMatterGenerationPipeline : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Matter Generation",
		meta = (DevelopmentOnly))
	static FMatterGenerationResult GenerateAllFromCatalog(
		const UMatterCatalog* Catalog,
		TArray<FText>& OutErrors);
};
