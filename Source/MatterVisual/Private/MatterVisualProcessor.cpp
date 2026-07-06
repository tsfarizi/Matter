// Copyright Teuku. All Rights Reserved.

#include "MatterVisualProcessor.h"
#include "Fragments/MatterVisualFragments.h"
#include "Fragments/MatterFragments.h"
#include "Fragments/MatterFormFragment.h"
#include "MatterVisualSchema.h"
#include "MatterVisualSubsystem.h"
#include "MatterTagLibrary.h"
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
	VisualQuery.AddRequirement<FMatterVisualFragment>(EMassFragmentAccess::ReadWrite);

	VisualQuery.RegisterWithProcessor(*this);
}

void UMatterVisualProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
	// Resolve the schema from the per-world subsystem. One-shot warning so
	// a missing schema doesn't spam the log on every frame.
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
		return;
	}

	VisualQuery.ForEachEntityChunk(Context, [VisualSchema](FMassExecutionContext& ChunkContext)
	{
		const TConstArrayView<FMatterFormFragment> FormFragments = ChunkContext.GetFragmentView<FMatterFormFragment>();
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
			// Magic string "Form.Raw.Ore" replaced with UMatterTagLibrary::Form_Raw_Ore.
			// Compare via GetTagName() — FGameplayTag has no operator==(FName).
			if (FormFrag.CurrentFormTag.GetTagName() == UMatterTagLibrary::Form_Raw_Ore)
			{
				VisualFrag.CurrentVisualMesh = VisualSchema->RawOreMesh;
			}
			else
			{
				VisualFrag.CurrentVisualMesh = nullptr;
			}

			VisualFrag.bVisualDirty = false;
		}
	});
}
