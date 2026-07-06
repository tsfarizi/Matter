// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

// API export macro for the MatterRefinery module
#if defined(MATTERREFINERY_API)
	// Already defined
#elif defined(MATTERREFINERY_EXPORTS)
	#define MATTERREFINERY_API DLLEXPORT
#else
	#define MATTERREFINERY_API DLLIMPORT
#endif

class FMatterRefineryModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
