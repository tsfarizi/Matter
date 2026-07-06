// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MassEntityTypes.h"
#include "MassEntityView.h"
#include "GameplayTagContainer.h"
#include "WeaponAssemblyFragments.generated.h"

/**
 * Fragment holding the composition state of a weapon entity.
 */
USTRUCT(BlueprintType)
struct MATTERASSEMBLY_API FWeaponAssemblyFragment : public FMassFragment
{
	GENERATED_BODY()

	/** Handle to the entity representing the blade or head of the weapon */
	UPROPERTY(EditAnywhere, Category = "Assembly")
	FMassEntityHandle HeadPart;

	/** Handle to the entity representing the hilt or handle of the weapon */
	UPROPERTY(EditAnywhere, Category = "Assembly")
	FMassEntityHandle HiltPart;

	/** The form of weapon being assembled (e.g. Form.Weapon.Sword) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Assembly")
	FGameplayTag FormTag;

	/** Calculated damage output based on material physics and quality */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	float CalculatedDamage = 0.0f;

	/** Calculated durability based on material traits and compatibility */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stats")
	float CalculatedDurability = 0.0f;
};

/**
 * Tag to identify an entity as a valid, assembled weapon.
 */
USTRUCT(BlueprintType)
struct MATTERASSEMBLY_API FWeaponTag : public FMassTag
{
	GENERATED_BODY()
};