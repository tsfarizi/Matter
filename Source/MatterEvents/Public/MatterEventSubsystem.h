// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "MatterEventTypes.h"
#include "MatterEventSubsystem.generated.h"

/**
 * UMatterEventSubsystem
 *
 * Per-world event bus for matter lifecycle and state changes. Game-specific
 * plugins (storage, economy, market, season, workflow) subscribe to these
 * delegates to react to material spawn/despawn/form-change/quality-change
 * without polling the matter fragments.
 *
 * AGNOSITCITY: This subsystem lives in the Matter plugin and knows nothing
 * about furnaces, customers, or currency. It is a pure dispatcher. The
 * listeners (in game-specific plugins) decide what to do with the events.
 *
 * BROADCAST RULES:
 *   - Broadcasts are called from inside Mass processors AFTER the fragment
 *     mutation has been written, but BEFORE the chunk loop exits. Listeners
 *     are allowed to read fragments and queue their own deferred commands,
 *     but must NOT mutate the matter fragments directly from a listener
 *     (mutate via a separate processor or via deferred commands).
 *   - The subsystem instance is per-world; one instance per active world
 *     (auto-created by UE's world subsystem mechanism, no manual setup).
 *   - Subscribers should bind in their Initialize / BeginPlay and unbind
 *     in Deinitialize / EndPlay. The subsystem does not retain weak
 *     references — UObject subscribers must unbind themselves.
 */
UCLASS()
class MATTEREVENTS_API UMatterEventSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// === Subscriber API (called by game-specific plugins) ===
	FDelegateHandle BindToMaterialSpawned(const FOnMatterMaterialSpawned::FDelegate& Delegate);
	FDelegateHandle BindToMaterialDespawned(const FOnMatterMaterialDespawned::FDelegate& Delegate);
	FDelegateHandle BindToFormChanged(const FOnMatterFormChanged::FDelegate& Delegate);
	FDelegateHandle BindToQualityChanged(const FOnMatterQualityChanged::FDelegate& Delegate);
	FDelegateHandle BindToRefinementCompleted(const FOnMatterRefinementCompleted::FDelegate& Delegate);

	/** Generic unbind — pass the handle returned by any Bind* method. */
	void Unbind(FDelegateHandle Handle);

	/** Convenience accessors. Returns nullptr if the world has no instance. */
	static UMatterEventSubsystem* Get(const UObject* WorldContext);

	// === Broadcaster API (called by matter processors) ===
	// These are called from matter processors only. Game-specific code
	// MUST NOT call these directly — only listen.
	void BroadcastMaterialSpawned(FMassEntityHandle Entity, FGameplayTag MaterialTag);
	void BroadcastMaterialDespawned(FMassEntityHandle Entity);
	void BroadcastFormChanged(FMassEntityHandle Entity, FGameplayTag NewFormTag);
	void BroadcastQualityChanged(FMassEntityHandle Entity, float NewAlpha);
	void BroadcastRefinementCompleted(FMassEntityHandle Entity, const FRefinedSpec& Spec);

private:
	FOnMatterMaterialSpawned OnMaterialSpawned;
	FOnMatterMaterialDespawned OnMaterialDespawned;
	FOnMatterFormChanged OnFormChanged;
	FOnMatterQualityChanged OnQualityChanged;
	FOnMatterRefinementCompleted OnRefinementCompleted;
};
