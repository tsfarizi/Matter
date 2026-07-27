// Copyright Teuku. All Rights Reserved.

#include "MatterEventSubsystem.h"
#include "Fragments/RefinedSpecFragments.h"  // For FRefinedSpec (in MatterCore)
#include "Engine/World.h"
#include "Engine/Engine.h"

FDelegateHandle UMatterEventSubsystem::BindToMaterialSpawned(const FOnMatterMaterialSpawned::FDelegate& Delegate)
{
	return OnMaterialSpawned.Add(Delegate);
}

FDelegateHandle UMatterEventSubsystem::BindToMaterialDespawned(const FOnMatterMaterialDespawned::FDelegate& Delegate)
{
	return OnMaterialDespawned.Add(Delegate);
}

FDelegateHandle UMatterEventSubsystem::BindToFormChanged(const FOnMatterFormChanged::FDelegate& Delegate)
{
	return OnFormChanged.Add(Delegate);
}

FDelegateHandle UMatterEventSubsystem::BindToQualityChanged(const FOnMatterQualityChanged::FDelegate& Delegate)
{
	return OnQualityChanged.Add(Delegate);
}

FDelegateHandle UMatterEventSubsystem::BindToRefinementCompleted(const FOnMatterRefinementCompleted::FDelegate& Delegate)
{
	return OnRefinementCompleted.Add(Delegate);
}

void UMatterEventSubsystem::Unbind(FDelegateHandle Handle)
{
	OnMaterialSpawned.Remove(Handle);
	OnMaterialDespawned.Remove(Handle);
	OnFormChanged.Remove(Handle);
	OnQualityChanged.Remove(Handle);
	OnRefinementCompleted.Remove(Handle);
	// Note: Remove() on a multicast delegate is a no-op if the handle
	// doesn't match any of the delegate's stored handlers, so calling
	// Unbind on all five is safe regardless of which Bind* produced the handle.
}

UMatterEventSubsystem* UMatterEventSubsystem::Get(const UObject* WorldContext)
{
	if (!WorldContext) return nullptr;
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::LogAndReturnNull);
	return World ? World->GetSubsystem<UMatterEventSubsystem>() : nullptr;
}

void UMatterEventSubsystem::BroadcastMaterialSpawned(FMassEntityHandle Entity, FGameplayTag MaterialTag)
{
	OnMaterialSpawned.Broadcast(Entity, MaterialTag);
}

void UMatterEventSubsystem::BroadcastMaterialDespawned(FMassEntityHandle Entity)
{
	OnMaterialDespawned.Broadcast(Entity);
}

void UMatterEventSubsystem::BroadcastFormChanged(FMassEntityHandle Entity, FGameplayTag NewFormTag)
{
	OnFormChanged.Broadcast(Entity, NewFormTag);
}

void UMatterEventSubsystem::BroadcastQualityChanged(FMassEntityHandle Entity, float NewAlpha)
{
	OnQualityChanged.Broadcast(Entity, NewAlpha);
}

void UMatterEventSubsystem::BroadcastRefinementCompleted(FMassEntityHandle Entity, const FRefinedSpec& Spec)
{
	OnRefinementCompleted.Broadcast(Entity, Spec);
}
