// Copyright Teuku. All Rights Reserved.

#include "MatterGenerationPipeline.h"
#include "MatterGenerationSubsystem.h"
#include "MatterCatalogEntry.h"

#define LOCTEXT_NAMESPACE "MatterGenerationPipeline"

FMatterGenerationResult UMatterGenerationPipeline::GenerateAllFromCatalog(
	const UMatterCatalog* Catalog,
	TArray<FText>& OutErrors)
{
	FMatterGenerationResult Result;
	UMatterGenerationSubsystem* Subsystem = UMatterGenerationSubsystem::Get();
	if (!Subsystem)
	{
		OutErrors.Add(LOCTEXT("NoSubsystem", "Matter generation subsystem unavailable."));
		return Result;
	}
	if (!Catalog)
	{
		OutErrors.Add(LOCTEXT("NullCatalog", "Catalog is null."));
		return Result;
	}

	FMatterGenerationRequest Request;
	Request.Catalog = const_cast<UMatterCatalog*>(Catalog);
	Result = Subsystem->Generate(Request);

	// Mirror the subsystem's FString errors into the legacy FText array
	// (this is the only place in the project that still uses FText - the
	// subsystem and FMatterGenerationResult use FString throughout).
	for (const FString& Err : Result.Errors)
	{
		OutErrors.Add(FText::FromString(Err));
	}
	return Result;
}

UMatterDefinition* UMatterGenerationPipeline::GenerateSingleTier(
	UMatterCatalog* Catalog,
	FName MaterialName,
	EMatterTier Tier,
	TArray<FText>& OutErrors)
{
	UMatterGenerationSubsystem* Subsystem = UMatterGenerationSubsystem::Get();
	if (!Subsystem)
	{
		OutErrors.Add(LOCTEXT("NoSubsystem", "Matter generation subsystem unavailable."));
		return nullptr;
	}
	TArray<FString> InternalErrors;
	UMatterDefinition* Result = Subsystem->GenerateSingleTier(Catalog, MaterialName, Tier, InternalErrors);
	for (const FString& Err : InternalErrors)
	{
		OutErrors.Add(FText::FromString(Err));
	}
	return Result;
}

#undef LOCTEXT_NAMESPACE
