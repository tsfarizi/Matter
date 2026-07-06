// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "MatterVisualProcessor.generated.h"

/**
 * UMatterVisualProcessor
 * Mirrors the entity's form tag into the visual fragment so the
 * presentation layer (Niagara / mesh manager) can drive mesh swaps
 * and VFX based on the form transition. The schema that decides
 * which form maps to which visual is looked up from the
 * UMatterVisualSubsystem at execute time, not at configure time.
 */
UCLASS()
class MATTERVISUAL_API UMatterVisualProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
	UMatterVisualProcessor();

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery VisualQuery;
};
