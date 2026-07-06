// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "MatterRefineryProcessor.generated.h"

/**
 * UMatterRefineryProcessor
 * Process entities with active input fragments to advance their refinement state.
 * Handles stability calculations and initiates transmutation upon completion.
 *
 * ConfigureQueries() and the FMassEntityQuery members follow the UE 5.8
 * pattern: the query is reconstructed with the EntityManager pointer so
 * bInitialized is set, then RegisterWithProcessor ties it back here.
 */
UCLASS()
class MATTERREFINERY_API UMatterRefineryProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
	UMatterRefineryProcessor();

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery ProcessingQuery;
};
