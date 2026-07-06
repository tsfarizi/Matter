// Copyright Teuku. All Rights Reserved.

#include "MatterVisualSubsystem.h"
#include "MatterVisualSchema.h"
#include "MatterVisualDeveloperSettings.h"

bool UMatterVisualSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	// Only create for game / PIE worlds; editor preview / asset thumbnail worlds skip it.
	if (const UWorld* World = Cast<UWorld>(Outer))
	{
		return World->IsGameWorld();
	}
	return false;
}

void UMatterVisualSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	// Resolve from project-wide developer settings on world start.
	if (const UMatterVisualDeveloperSettings* Settings = GetDefault<UMatterVisualDeveloperSettings>())
	{
		if (!Settings->Schema.IsNull())
		{
			CachedSchema = Settings->Schema.LoadSynchronous();
		}
	}
}

void UMatterVisualSubsystem::SetSchema(UMatterVisualSchema* InSchema)
{
	CachedSchema = InSchema;
}
