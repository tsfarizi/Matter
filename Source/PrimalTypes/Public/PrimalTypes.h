// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Modules/ModuleManager.h"

// ECS Primal Types - Convenience Includes
#include "Stats/StatTypes.h"
#include "Combat/CombatTypes.h"
#include "Resources/ResourceTypes.h"
#include "Quality/QualityTypes.h"
#include "Physics/PhysicsTypes.h"

class FPrimalTypesModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
