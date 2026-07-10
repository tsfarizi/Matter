// Copyright Teuku. All Rights Reserved.

#include "MatterVisualProcessor.h"
#include "Fragments/MatterVisualFragments.h"
#include "Fragments/MatterFragments.h"
#include "Fragments/MatterFormFragment.h"
#include "MatterVisualSchema.h"
#include "MatterVisualSubsystem.h"
#include "MatterTagLibrary.h"
#include "MatterDefinition.h"
#include "Extensions/MatterVisualExtension.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/Material.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "MassExecutionContext.h"

UMatterVisualProcessor::UMatterVisualProcessor()
{
	bAutoRegisterWithProcessingPhases = true;
	ExecutionFlags = (int32)(EProcessorExecutionFlags::All);
	ExecutionOrder.ExecuteInGroup = FName(TEXT("Visual"));
}

void UMatterVisualProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	// Reconstruct with EntityManager: this sets bInitialized = true, which is required
	// before AddRequirement can be called. RegisterWithProcessor alone does not initialize.
	VisualQuery = FMassEntityQuery(EntityManager);

	VisualQuery.AddRequirement<FMatterFormFragment>(EMassFragmentAccess::ReadOnly);
	// FMatterSharedFragment is an FMassSharedFragment (mutable shared),
	// so we use AddSharedRequirement with ReadOnly access. This matches
	// the pattern in UMatterTransformationProcessor and UMatterRefineryProcessor.
	// The actual value is supplied by UMatterTrait::BuildTemplate which calls
	// AddConstSharedFragment - the value flow is: trait stores it, queries read it.
	VisualQuery.AddSharedRequirement<FMatterSharedFragment>(EMassFragmentAccess::ReadOnly);
	VisualQuery.AddRequirement<FMatterVisualFragment>(EMassFragmentAccess::ReadWrite);

	VisualQuery.RegisterWithProcessor(*this);
}

void UMatterVisualProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	// Resolve the schema from the per-world subsystem. One-shot warning
	// so a missing schema doesn't spam the log on every frame. A missing
	// schema is NOT a hard error - the per-definition visual extension
	// can still supply a mesh, and we have a final null-mesh fallback
	// below.
	UWorld* World = EntityManager.GetWorld();
	UMatterVisualSubsystem* VisualSubsystem = World ? World->GetSubsystem<UMatterVisualSubsystem>() : nullptr;
	const UMatterVisualSchema* VisualSchema = VisualSubsystem ? VisualSubsystem->GetSchema() : nullptr;

	if (!VisualSchema)
	{
		static bool bWarnedNoSchema = false;
		if (!bWarnedNoSchema)
		{
			bWarnedNoSchema = true;
			UE_LOG(LogTemp, Warning, TEXT("UMatterVisualProcessor: No UMatterVisualSchema resolved (set it in Project Settings > Plugins > Matter Visual, or via UMatterVisualSubsystem::SetSchema). Further messages suppressed."));
		}
		// Fall through: the processor still works with just the per-definition
		// visual extension and the raw form fallback, when those are set.
	}

	VisualQuery.ForEachEntityChunk(Context, [VisualSchema](FMassExecutionContext& ChunkContext)
	{
		const TConstArrayView<FMatterFormFragment> FormFragments = ChunkContext.GetFragmentView<FMatterFormFragment>();
		// FMatterSharedFragment is a single shared value per chunk (Mass
		// guarantees identical shared fragments for all entities in a chunk),
		// so we resolve it once here via GetSharedFragment rather than a
		// per-entity view.
		const FMatterSharedFragment& SharedFrag = ChunkContext.GetSharedFragment<FMatterSharedFragment>();
		const TArrayView<FMatterVisualFragment> VisualFragments = ChunkContext.GetMutableFragmentView<FMatterVisualFragment>();

		const int32 NumEntities = ChunkContext.GetNumEntities();
		for (int32 i = 0; i < NumEntities; ++i)
		{
			FMatterVisualFragment& VisualFrag = VisualFragments[i];
			if (!VisualFrag.bVisualDirty)
			{
				continue;
			}

			const FMatterFormFragment& FormFrag = FormFragments[i];

			// ----------------------------------------------------------------
			// Mesh resolution chain
			// ----------------------------------------------------------------
			// 1) Per-definition UMatterVisualExtension (if any)
			// 2) UMatterVisualSchema::FormMeshDefaults keyed by current form
			// 3) UMatterVisualSchema::RawOreMesh (only for Form.Raw.Ore)
			// 4) nullptr (entity renders with no custom mesh)
			// ----------------------------------------------------------------

			UStaticMesh* ResolvedMesh = nullptr;
			UMaterialInterface* ResolvedMaterial = nullptr;

			// Step 1: per-definition visual extension (highest priority).
			const UMatterDefinition* Definition = SharedFrag.GetDefinition();
			if (Definition)
			{
				if (const UMatterVisualExtension* VisualExt = Definition->GetExtension<UMatterVisualExtension>())
				{
					if (!VisualExt->StaticMesh.IsNull())
					{
						ResolvedMesh = VisualExt->StaticMesh.LoadSynchronous();
					}
					if (!VisualExt->MaterialInstance.IsNull())
					{
						ResolvedMaterial = VisualExt->MaterialInstance.LoadSynchronous();
					}
				}
			}

			// Step 2: schema FormMeshDefaults (only used if step 1 did not produce a mesh).
			if (ResolvedMesh == nullptr && VisualSchema)
			{
				if (const TSoftObjectPtr<UStaticMesh>* Found = VisualSchema->FormMeshDefaults.Find(FormFrag.CurrentFormTag))
				{
					if (Found && !Found->IsNull())
					{
						ResolvedMesh = Found->LoadSynchronous();
					}
				}
			}

			// Step 3: RawOreMesh only when the form is Form.Raw.Ore.
			if (ResolvedMesh == nullptr && VisualSchema)
			{
				if (FormFrag.CurrentFormTag.GetTagName() == UMatterTagLibrary::Form_Raw_Ore)
				{
					ResolvedMesh = VisualSchema->RawOreMesh.LoadSynchronous();
				}
			}

			// Material fallback: extension -> engine default.
			// We never leave ResolvedMaterial null when a mesh resolves - the
			// mesh would otherwise render with the engine default opaque
			// material which can be a confusing gray. Resolve to the deepest
			// fallback now so the runtime branch is uniform.
			//
			// The previous code also looked up a project-wide BaseMaterial
			// from UMatterVisualDeveloperSettings; that field was removed
			// when the editor pipeline stopped auto-generating material
			// assets. The engine default is the new terminal fallback.
			if (ResolvedMaterial == nullptr)
			{
				ResolvedMaterial = UMaterial::GetDefaultMaterial(MD_Surface);
			}

			// ----------------------------------------------------------------
			// Material assignment via UMaterialInstanceDynamic
			// ----------------------------------------------------------------
			// Only update when the entity actually has a mesh component bound.
			// The component is set externally (e.g. by the Mass representation
			// actor subsystem) - we never spawn or destroy components here.
			// ----------------------------------------------------------------
			if (UStaticMeshComponent* MeshComp = VisualFrag.MeshComponent.Get())
			{
				if (ResolvedMaterial && MeshComp->GetStaticMesh() != nullptr)
				{
					// Use CreateAndSetMaterialInstanceDynamicFromMaterial so we
					// always end up with a fresh dynamic instance derived from
					// the static instance (or the master fallback) and assigned
					// to slot 0. The MID is stored on the fragment so subsequent
					// frames can mutate parameters (rust, glow, etc.) without
					// re-creating it.
					UMaterialInstanceDynamic* MID = MeshComp->CreateAndSetMaterialInstanceDynamicFromMaterial(0, ResolvedMaterial);
					VisualFrag.DynamicMaterial = MID;
				}
				else
				{
					// No material to apply: clear the cached MID so we don't
					// hold a dangling reference. Do NOT call SetMaterial(0, nullptr)
					// here - that would force the engine default onto a component
					// that may have been deliberately unstyled by an upstream system.
					VisualFrag.DynamicMaterial = nullptr;
				}
			}

			// Cache the resolved mesh as a soft pointer so downstream systems
			// (Mass representation actor binding) can pick it up without
			// forcing a hard load.
			VisualFrag.CurrentVisualMesh = ResolvedMesh
				? TSoftObjectPtr<UStaticMesh>(ResolvedMesh)
				: TSoftObjectPtr<UStaticMesh>();

			VisualFrag.bVisualDirty = false;
		}
	});
}
