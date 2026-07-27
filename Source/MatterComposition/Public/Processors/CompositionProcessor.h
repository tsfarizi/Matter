// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "CompositionProcessor.generated.h"

/**
 * UCompositionProcessor
 * 
 * Validates compositions and calculates statistics.
 * Uses rules from UMatterCompositionExtension (data-driven).
 * 
 * This processor is AGNOSTIC - it doesn't know what the composition
 * becomes (weapon, armor, tool, etc.). It only validates rules and
 * calculates stats based on those rules.
 */
UCLASS()
class MATTERCOMPOSITION_API UCompositionProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:
	UCompositionProcessor();

protected:
	virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;
	virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:
	FMassEntityQuery CompositionQuery;

	/**
	 * Validates a single composition slot against the role rules.
	 * Returns true if the slot passes all validation checks.
	 */
	bool ValidateSlot(const FMassEntityHandle& PartEntity,
					  const FGameplayTag& RequiredRole,
					  const class UMatterCompositionExtension* CompExt,
					  const FMassEntityManager& EntityManager) const;

	/**
	 * Calculates stats for a composition based on compatibility rules.
	 * Uses data from FCompatibilityRule::StatModifiers.
	 */
	void CalculateStats(struct FCompositionFragment& CompFrag,
						const class UMatterCompositionExtension* CompExt,
						const FMassEntityManager& EntityManager) const;
};
