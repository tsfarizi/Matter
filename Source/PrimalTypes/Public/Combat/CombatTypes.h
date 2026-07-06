// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "CombatTypes.generated.h"

/**
 * FDamageInfo
 * Informasi damage untuk combat system.
 * Struct alignment optimized: floats first, tags middle, bool last.
 */
USTRUCT(BlueprintType)
struct PRIMALTYPES_API FDamageInfo
{
	GENERATED_BODY()

	/** Nilai damage dasar */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	float BaseDamage = 0.0f;

	/** Multiplier untuk critical hit (default 1.0 = no bonus) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage", meta = (ClampMin = "1.0"))
	float CriticalMultiplier = 1.0f;

	/** Tag tipe damage (e.g., Damage.Physical, Damage.Fire) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage", meta = (Categories = "Damage"))
	FGameplayTag DamageType;

	/** Tag sumber damage (e.g., Source.Weapon.Sword) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage", meta = (Categories = "Source"))
	FGameplayTag SourceTag;

	/** Flag apakah ini critical hit */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	bool bIsCritical = false;

	// Constructors
	FDamageInfo() = default;

	FDamageInfo(float InBaseDamage, FGameplayTag InDamageType, bool bInIsCritical = false, float InCritMultiplier = 2.0f)
		: BaseDamage(InBaseDamage)
		, CriticalMultiplier(InCritMultiplier)
		, DamageType(InDamageType)
		, bIsCritical(bInIsCritical)
	{
	}

	/** Menghitung damage final dengan critical multiplier */
	FORCEINLINE float GetFinalDamage() const
	{
		return bIsCritical ? BaseDamage * CriticalMultiplier : BaseDamage;
	}

	/** Set critical status */
	FORCEINLINE void SetCritical(bool bCritical, float Multiplier = 2.0f)
	{
		bIsCritical = bCritical;
		CriticalMultiplier = Multiplier;
	}

	/** Cek apakah damage type cocok dengan tag */
	FORCEINLINE bool IsDamageType(const FGameplayTag& Tag) const
	{
		return DamageType.MatchesTag(Tag);
	}

	/** Cek apakah damage dari source tertentu */
	FORCEINLINE bool IsFromSource(const FGameplayTag& Tag) const
	{
		return SourceTag.MatchesTag(Tag);
	}

	/** Static helper untuk membuat damage info sederhana */
	static FDamageInfo MakeSimple(float Damage, FGameplayTag DamageType)
	{
		return FDamageInfo(Damage, DamageType, false, 1.0f);
	}

	/** Static helper untuk membuat critical damage info */
	static FDamageInfo MakeCritical(float Damage, FGameplayTag DamageType, float CritMultiplier = 2.0f)
	{
		return FDamageInfo(Damage, DamageType, true, CritMultiplier);
	}
};
