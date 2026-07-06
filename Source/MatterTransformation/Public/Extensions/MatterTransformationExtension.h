// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MatterExtension.h"
#include "GameplayTagContainer.h"
#include "MatterTransformationExtension.generated.h"

class UMatterDefinition;

USTRUCT(BlueprintType)
struct FTransformationStep
{
	GENERATED_BODY()

	/** The form tag this step represents (e.g., Form.Industrial.Ingot) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transformation")
	FGameplayTag FormTag;

	/** Mass multiplier applied when entering this state (e.g., 0.8 for purification loss) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transformation")
	float MassLossMultiplier = 1.0f;

	/** Minimum Quality Alpha required to transition TO this state */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transformation")
	float RequiredAlpha = 0.0f;
};

/**
 * UMatterTransformationExtension
 * Defines the strict linear progression of a material.
 */
UCLASS(meta = (DisplayName = "Transformation Rules"))
class MATTERTRANSFORMATION_API UMatterTransformationExtension : public UMatterExtension
{
	GENERATED_BODY()

public:
	/** 
	 * Linear list of steps. 
	 * Index 0 = Raw (Ore/Log/Stone)
	 * Index 1 = Intermediate (Nugget/Beam/Block)
	 * Index 2 = Final (Ingot/Plank/Polished)
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Transformation")
	TArray<FTransformationStep> TransformationSteps;

	/** First step's form tag, or empty if no steps are configured. */
	FGameplayTag GetCurrentForm() const;

	/**
	 * Returns true if Source is non-null, has at least one configured
	 * step, and isn't already a transformation-extended definition
	 * (i.e. it hasn't already been promoted through this rule).
	 */
	bool CanTransform(const UMatterDefinition* Source) const;

	/**
	 * Builds a transient UMatterDefinition that represents the first
	 * step's form, copying the source's core extension with the step's
	 * mass multiplier applied. Returns nullptr if CanTransform is false.
	 */
	UMatterDefinition* CreateNextForm(UMatterDefinition* Source) const;

	virtual void Bake(FMassEntityTemplateBuildContext& BuildContext) const override;
};
