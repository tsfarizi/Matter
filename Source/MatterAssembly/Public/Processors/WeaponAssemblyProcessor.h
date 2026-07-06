// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "WeaponAssemblyProcessor.generated.h"

/**
 * Processor responsible for assembling weapons stats and visuals from their parts.
 * Runs after MatterRefinery to ensure material properties are up to date.
 */
UCLASS()
class MATTERASSEMBLY_API UWeaponAssemblyProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
	UWeaponAssemblyProcessor();

protected:
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery WeaponQuery;
	bool bQueryConfigured = false;
};
