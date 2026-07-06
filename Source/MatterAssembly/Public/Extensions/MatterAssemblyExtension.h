// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MatterExtension.h"
#include "GameplayTagContainer.h"
#include "MatterAssemblyExtension.generated.h"

USTRUCT(BlueprintType)
struct FAssemblyRule
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Assembly Rule")
	bool bIsAllowed = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Assembly Rule", meta = (EditCondition = "bIsAllowed"))
	float MassRequirement = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Assembly Rule", meta = (EditCondition = "bIsAllowed"))
	FGameplayTagContainer TraitTags;
};

/**
 * UMatterAssemblyExtension
 * 
 * Defines the "Personality" of a material regarding how it can be assembled into weapons.
 * Allows restricting certain materials from specific weapon forms (e.g. Obsidian cannot be a Hammer).
 */
UCLASS(DisplayName = "Assembly Rules")
class MATTERASSEMBLY_API UMatterAssemblyExtension : public UMatterExtension
{
	GENERATED_BODY()

public:
	virtual void Bake(FMassEntityTemplateBuildContext& BuildContext) const override;

	/** 
	 * Map of Weapon Form Tag (e.g. Form.Weapon.Sword) to Assembly Rules.
	 * If a form is not present, it is assumed to be allowed with default rules.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Assembly", meta = (ForceInlineRow))
	TMap<FGameplayTag, FAssemblyRule> AllowedForms;
};
