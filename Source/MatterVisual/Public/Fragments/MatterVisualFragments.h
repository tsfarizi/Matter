// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MassEntityTypes.h"
#include "Mass/ExternalSubsystemTraits.h"
#include "Components/StaticMeshComponent.h"
#include "MatterVisualFragments.generated.h"

/**
 * Fragment responsible for bridging Mass entities to their visual representation components.
 * Allows procedural manipulation of the underlying component (Mesh, Material, Scale).
 */
USTRUCT(BlueprintType)
struct MATTERVISUAL_API FMatterVisualFragment : public FMassFragment
{
	GENERATED_BODY()

	/** 
	 * Reference to the visual component in the scene.
	 * Using WeakPtr for safety as the actor might be destroyed externally.
	 */
	UPROPERTY(EditAnywhere, Category = "Visual")
	TWeakObjectPtr<UStaticMeshComponent> MeshComponent;

	/** 
	 * Dynamic Material Instance for runtime parameter manipulation (Rust, Glow, Quality).
	 */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> DynamicMaterial = nullptr;

	/**
	 * Flag to indicate visual state needs refreshing.
	 * Set this to true when physical properties (Mass, Volume, Quality) change.
	 */
	UPROPERTY(Transient)
	bool bVisualDirty = true;

	/**
	 * Cached mesh asset resolved from the visual schema when the form
	 * transitions. Held as a soft pointer so the schema itself can
	 * stay in the developer-settings layer without forcing a hard
	 * load on every entity.
	 */
	UPROPERTY(Transient)
	TSoftObjectPtr<UStaticMesh> CurrentVisualMesh;
};

template<>
struct TMassFragmentTraits<FMatterVisualFragment> final
{
	enum
	{
		AuthorAcceptsItsNotTriviallyCopyable = true
	};
};
