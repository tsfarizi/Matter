// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "MatterVisualSubsystem.generated.h"

class UMatterVisualSchema;

/**
 * Per-world subsystem that resolves the active UMatterVisualSchema.
 *
 * Lookup order in GetSchema():
 *  1. UMatterVisualDeveloperSettings::Schema (project-wide default)
 *  2. Empty (callers must null-check the return)
 *
 * Replaces the old approach of stashing the schema as a UPROPERTY on the
 * processor; the schema is now configuration data, not runtime data, so
 * it lives in the developer-settings / world-subsystem layer.
 */
UCLASS()
class MATTERVISUAL_API UMatterVisualSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

	void SetSchema(UMatterVisualSchema* InSchema);
	UMatterVisualSchema* GetSchema() const { return CachedSchema; }

private:
	UPROPERTY(Transient)
	TObjectPtr<UMatterVisualSchema> CachedSchema = nullptr;
};
