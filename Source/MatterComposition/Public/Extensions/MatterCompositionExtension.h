// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MatterExtension.h"
#include "GameplayTagContainer.h"
#include "MatterCompositionExtension.generated.h"

/**
 * FRoleRule
 * 
 * Defines requirements for a specific role in a composition.
 */
USTRUCT(BlueprintType)
struct FRoleRule
{
	GENERATED_BODY()

	/** Whether this role is allowed */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Composition|Rule")
	bool bIsAllowed = true;

	/** Minimum total mass for parts with this role */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Composition|Rule", meta = (EditCondition = "bIsAllowed"))
	float MinMass = 0.0f;

	/** Maximum total mass for parts with this role */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Composition|Rule", meta = (EditCondition = "bIsAllowed"))
	float MaxMass = 999999.0f;

	/** Required material categories (e.g., Material.Metal for blade) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Composition|Rule", meta = (EditCondition = "bIsAllowed"))
	FGameplayTagContainer AllowedMaterialCategories;

	/** Required trait tags on the part */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Composition|Rule", meta = (EditCondition = "bIsAllowed"))
	FGameplayTagContainer RequiredTraitTags;
};

/**
 * FCompatibilityRule
 * 
 * Defines compatibility between two roles.
 */
USTRUCT(BlueprintType)
struct FCompatibilityRule
{
	GENERATED_BODY()

	/** First role */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Composition|Compatibility")
	FGameplayTag RoleA;

	/** Second role */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Composition|Compatibility")
	FGameplayTag RoleB;

	/** Whether these roles are compatible */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Composition|Compatibility")
	bool bIsCompatible = true;

	/** Stat modifier when these roles are combined */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Composition|Compatibility", meta = (EditCondition = "bIsCompatible"))
	TMap<FGameplayTag, float> StatModifiers;
};

/**
 * UMatterCompositionExtension
 * 
 * Extension that defines composition rules for a material.
 * Generic - not tied to weapons, armor, or any specific game type.
 */
UCLASS(meta = (DisplayName = "Composition Rules"))
class MATTERCOMPOSITION_API UMatterCompositionExtension : public UMatterExtension
{
	GENERATED_BODY()

public:
	virtual void Bake(FMassEntityTemplateBuildContext& BuildContext) const override;

	/**
	 * Role rules for this material.
	 * Key = role tag (Role.Blade, Role.Hilt, etc.)
	 * Value = requirements for parts with that role
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Composition", meta = (ForceInlineRow))
	TMap<FGameplayTag, FRoleRule> RoleRules;

	/**
	 * Compatibility rules between roles.
	 * Defines which roles can be combined and how they interact.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Composition")
	TArray<FCompatibilityRule> CompatibilityRules;
};
