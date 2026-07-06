// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class FAssetTypeActions_Base;

class FMatterCoreEditorModule : public IModuleInterface
{
public:
	FMatterCoreEditorModule();

	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	TSharedPtr<FAssetTypeActions_Base> MatterAssetTypeActions;
	TSharedPtr<FAssetTypeActions_Base> MatterCatalogAssetTypeActions;
};
