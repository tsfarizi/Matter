// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class UMatterDefinition;

class FMatterTransformationEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	void OnCoreDefinitionCreated(UMatterDefinition* NewDefinition, bool bGenerateNextTier);
};
