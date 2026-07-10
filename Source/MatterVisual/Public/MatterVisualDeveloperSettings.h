// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MatterVisualDeveloperSettings.generated.h"

class UMatterVisualSchema;

/**
 * Project-wide developer settings for the MatterVisual plugin.
 *
 * The active UMatterVisualSchema is resolved at world start by
 * UMatterVisualSubsystem::OnWorldBeginPlay. Designers can override
 * the schema per-world via UMatterVisualSubsystem::SetSchema.
 *
 * This settings class now holds only the schema reference. The
 * editor pipeline no longer auto-generates material assets, so there
 * is no master material to configure here - designers create their
 * own material instances and assign them per-definition via the
 * UMatterVisualExtension::MaterialInstance field.
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Matter Visual"))
class MATTERVISUAL_API UMatterVisualDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, config, Category = "Matter Visual",
		meta = (AllowedClasses = "/Script/MatterVisual.MatterVisualSchema"))
	TSoftObjectPtr<UMatterVisualSchema> Schema;

	virtual FName GetCategoryName() const override
	{
		return FName(TEXT("Plugins"));
	}
};
