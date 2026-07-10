// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Mass/EntityHandle.h"
#include "GameplayTagContainer.h"

/**
 * Broadcast when a new matter entity has been spawned in the world.
 * Listeners (storage, economy, market, season) use this to register
 * the new entity in their tracking systems.
 */
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnMatterMaterialSpawned, FMassEntityHandle /*Entity*/, FGameplayTag /*MaterialTag*/);

/**
 * Broadcast when a matter entity is about to be destroyed.
 * Listeners use this to clean up tracking state.
 */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnMatterMaterialDespawned, FMassEntityHandle /*Entity*/);

/**
 * Broadcast when a matter entity's form has changed
 * (e.g., Raw.Ore -> Industrial.Nugget via Transformation, or
 * Industrial.Nugget -> Industrial.Ingot via Refinery).
 */
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnMatterFormChanged, FMassEntityHandle /*Entity*/, FGameplayTag /*NewFormTag*/);

/**
 * Broadcast when a matter entity's quality alpha has changed.
 * (Currently only Refinery mutates quality, but this is the
 * single broadcast point for ANY future quality change — durability
 * decay, craftsmanship boosts, etc.)
 */
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnMatterQualityChanged, FMassEntityHandle /*Entity*/, float /*NewAlpha*/);
