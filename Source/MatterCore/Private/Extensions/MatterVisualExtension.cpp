// Copyright Epic Games, Inc. All Rights Reserved.

#include "Extensions/MatterVisualExtension.h"
#include "MassEntityTemplateRegistry.h"

void UMatterVisualExtension::CopyFrom(const UMatterVisualExtension* Source)
{
	if (!Source)
	{
		return;
	}
	BaseColor        = Source->BaseColor;
	StaticMesh       = Source->StaticMesh;
	MaterialInstance = Source->MaterialInstance;
	Metallic         = Source->Metallic;
	Roughness        = Source->Roughness;
}

void UMatterVisualExtension::Bake(FMassEntityTemplateBuildContext& BuildContext) const
{
	// The visual fragment (FMatterVisualFragment) is registered by
	// UMatterVisualTrait::BuildTemplate, which lives in MatterVisual.
	// This extension is purely a per-definition data carrier: it stores
	// the designer-assigned StaticMesh, MaterialInstance, BaseColor, and
	// shader scalars for the runtime UMatterVisualProcessor to read via
	// the FMatterSharedFragment. It does not add per-entity template
	// fragments of its own.
	//
	// Designers populate StaticMesh and MaterialInstance directly in the
	// editor's details panel. The editor pipeline does not pre-assign
	// these fields - it leaves them null and only sets BaseColor from
	// the catalog row, so each tier's visual is a fresh designer decision.
	//
	// We deliberately do not call AddTag<FMatterItemTag>() here: the core
	// extension's Bake already adds it, and BuildContext.AddTag is
	// idempotent in Mass, but a re-add is noise.
}
