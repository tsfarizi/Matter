// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "StatTypes.generated.h"

/**
 * EStatModOp
 * Enumeration of stat modifier operations.
 * Supports additive, multiplicative, and override operations.
 */
UENUM(BlueprintType)
enum class EStatModOp : uint8
{
	/** Adds a flat value to base: Result = Base + Value */
	Additive UMETA(DisplayName = "Additive"),
	
	/** Multiplies base by value: Result = Base * Value */
	Multiplicative UMETA(DisplayName = "Multiplicative"),
	
	/** Replaces base value entirely: Result = Value */
	Override UMETA(DisplayName = "Override")
};

/**
 * FStatRange
 * Represents a stat value range with Alpha positioning.
 * Separates Essence (Min/Max, shared) from State (Alpha, unique per entity).
 * 
 * Alpha 0.0 = MinValue, Alpha 1.0 = MaxValue
 */
USTRUCT(BlueprintType)
struct PRIMALTYPES_API FStatRange
{
	GENERATED_BODY()

	/** Minimum value of the range (shared across similar entities) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat")
	float MinValue = 0.0f;

	/** Maximum value of the range (shared across similar entities) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat")
	float MaxValue = 100.0f;

	/** Position within range 0.0-1.0 (unique per entity) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stat", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Alpha = 1.0f;

	// -------------------------------------------------------------------------
	// Constructors
	// -------------------------------------------------------------------------
	
	FStatRange() = default;
	
	FStatRange(float InMin, float InMax, float InAlpha = 1.0f)
		: MinValue(InMin), MaxValue(InMax), Alpha(InAlpha)
	{
	}

	// -------------------------------------------------------------------------
	// Value Computation
	// -------------------------------------------------------------------------

	/** Returns the current value based on Alpha interpolation */
	FORCEINLINE float GetCurrentValue() const
	{
		return FMath::Lerp(MinValue, MaxValue, Alpha);
	}

	/** Sets Alpha based on an absolute value within the range */
	FORCEINLINE void SetFromValue(float Value)
	{
		if (MaxValue != MinValue)
		{
			Alpha = FMath::Clamp((Value - MinValue) / (MaxValue - MinValue), 0.0f, 1.0f);
		}
		else
		{
			Alpha = 1.0f;
		}
	}

	/** Returns the total range span (Max - Min) */
	FORCEINLINE float GetRange() const
	{
		return MaxValue - MinValue;
	}

	// -------------------------------------------------------------------------
	// Alpha Modification
	// -------------------------------------------------------------------------

	/** Clamps Alpha to valid range [0.0, 1.0] */
	FORCEINLINE void Clamp()
	{
		Alpha = FMath::Clamp(Alpha, 0.0f, 1.0f);
	}

	/** Sets Alpha to maximum (1.0) */
	FORCEINLINE void SetToMax()
	{
		Alpha = 1.0f;
	}

	/** Sets Alpha to minimum (0.0) */
	FORCEINLINE void SetToMin()
	{
		Alpha = 0.0f;
	}

	// -------------------------------------------------------------------------
	// State Queries
	// -------------------------------------------------------------------------

	/** Returns true if Alpha is at minimum */
	FORCEINLINE bool IsAtMin() const
	{
		return Alpha <= 0.0f;
	}

	/** Returns true if Alpha is at maximum */
	FORCEINLINE bool IsAtMax() const
	{
		return Alpha >= 1.0f;
	}
};

/**
 * FStatModifier
 * Single-purpose modifier for stats with operation type.
 * Used for buffs/debuffs, equipment bonuses, promotional pricing, etc.
 */
USTRUCT(BlueprintType)
struct PRIMALTYPES_API FStatModifier
{
	GENERATED_BODY()

	/** Modifier value */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifier")
	float Value = 0.0f;

	/** Type of modification operation */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifier")
	EStatModOp Operation = EStatModOp::Additive;

	/** Target stat tag for ECS filtering */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifier", meta = (Categories = "Stat"))
	FGameplayTag TargetStat;

	// -------------------------------------------------------------------------
	// Constructors
	// -------------------------------------------------------------------------
	
	FStatModifier() = default;
	
	FStatModifier(float InValue, EStatModOp InOperation, FGameplayTag InTargetStat = FGameplayTag())
		: Value(InValue), Operation(InOperation), TargetStat(InTargetStat)
	{
	}

	// -------------------------------------------------------------------------
	// Application Methods
	// -------------------------------------------------------------------------

	/** Applies this modifier to a base value */
	FORCEINLINE float ApplyTo(float BaseValue) const
	{
		switch (Operation)
		{
		case EStatModOp::Additive:
			return BaseValue + Value;
		case EStatModOp::Multiplicative:
			return BaseValue * Value;
		case EStatModOp::Override:
			return Value;
		default:
			return BaseValue;
		}
	}

	/**
	 * Applies a stack of modifiers to a base value.
	 * Formula: (BaseValue + SumAdditive) * ProductMultiplicative
	 * Override modifiers are processed last and replace the result entirely.
	 */
	static float ApplyModifierStack(float BaseValue, const TArray<FStatModifier>& Modifiers)
	{
		float SumAdditive = 0.0f;
		float ProductMultiplicative = 1.0f;
		float OverrideValue = 0.0f;
		bool bHasOverride = false;

		for (const FStatModifier& Mod : Modifiers)
		{
			switch (Mod.Operation)
			{
			case EStatModOp::Additive:
				SumAdditive += Mod.Value;
				break;
			case EStatModOp::Multiplicative:
				ProductMultiplicative *= Mod.Value;
				break;
			case EStatModOp::Override:
				OverrideValue = Mod.Value;
				bHasOverride = true;
				break;
			}
		}

		return bHasOverride ? OverrideValue : (BaseValue + SumAdditive) * ProductMultiplicative;
	}

	/**
	 * Filters modifiers by target stat tag.
	 * Returns only modifiers that match the specified stat tag.
	 */
	static TArray<FStatModifier> FilterByTargetStat(const TArray<FStatModifier>& Modifiers, const FGameplayTag& StatTag)
	{
		TArray<FStatModifier> Filtered;
		for (const FStatModifier& Mod : Modifiers)
		{
			if (Mod.TargetStat.MatchesTag(StatTag))
			{
				Filtered.Add(Mod);
			}
		}
		return Filtered;
	}
};
