// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MatterCatalogEntry.h"
#include "MatterGenerationSubsystem.h"
#include "MatterGenerationPipeline.generated.h"

class UMatterCatalog;

/**
 * UMatterGenerationPipeline
 *
 * Thin Blueprint-callable wrapper around UMatterGenerationSubsystem.
 * Exists so blueprint / utility-widget code can invoke the generation
 * without needing a subsystem reference. All real work happens in
 * the subsystem.
 */
UCLASS()
class MATTERCOREEDITOR_API UMatterGenerationPipeline : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Blueprint entry point. Forwards to the subsystem with the catalog's
	 * configured Mode and RootPackagePath.
	 */
	UFUNCTION(BlueprintCallable, Category = "Matter Generation", meta = (DevelopmentOnly))
	static FMatterGenerationResult GenerateAllFromCatalog(
		const UMatterCatalog* Catalog,
		TArray<FText>& OutErrors);

	/**
	 * Generate a specific tier for one material. Forwards to
	 * UMatterGenerationSubsystem::GenerateSingleTier.
	 */
	UFUNCTION(BlueprintCallable, Category = "Matter Generation", meta = (DevelopmentOnly))
	static UMatterDefinition* GenerateSingleTier(
		UMatterCatalog* Catalog,
		FName MaterialName,
		EMatterTier Tier,
		TArray<FText>& OutErrors);
};
