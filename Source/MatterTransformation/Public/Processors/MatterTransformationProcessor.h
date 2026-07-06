// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "MatterTransformationProcessor.generated.h"

/**
 * Processor handling the state transition of matter (3-state linear progression).
 *
 * ConfigureQueries() and the FMassEntityQuery members follow the UE 5.8
 * pattern: the query is reconstructed with the EntityManager pointer so
 * bInitialized is set, then RegisterWithProcessor ties it back here.
 */
UCLASS()
class MATTERTRANSFORMATION_API UMatterTransformationProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
	UMatterTransformationProcessor();

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery TransformationQuery;
};
