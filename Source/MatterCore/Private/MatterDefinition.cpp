// Copyright Epic Games, Inc. All Rights Reserved.

#include "MatterDefinition.h"

FPrimaryAssetId UMatterDefinition::GetPrimaryAssetId() const
{
	// Menggunakan nama class sebagai PrimaryAssetType dan nama asset sebagai PrimaryAssetName
	return FPrimaryAssetId(TEXT("MatterDefinition"), GetFName());
}
