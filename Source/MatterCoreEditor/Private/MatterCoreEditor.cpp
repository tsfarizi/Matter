// Copyright Epic Games, Inc. All Rights Reserved.

#include "MatterCoreEditor.h"
#include "MatterCatalogEntry.h"
#include "MatterDefinition.h"
#include "MatterTagLibrary.h"
#include "MatterGenerationPipeline.h"
#include "GameplayTagsManager.h"

#include "Modules/ModuleManager.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Styling/AppStyle.h"
#include "AssetRegistry/AssetData.h"
#include "IAssetTools.h"
#include "AssetTypeActions_Base.h"

#define LOCTEXT_NAMESPACE "MatterCoreEditor"

class FMatterAssetTypeActions : public FAssetTypeActions_Base
{
public:
	// IAssetTypeActions interface
	virtual FText GetName() const override { return NSLOCTEXT("AssetTypeActions", "MatterDefinitionAssetTypeName", "Matter Definition"); }
	virtual FColor GetTypeColor() const override { return FColor(150, 100, 50); }
	virtual UClass* GetSupportedClass() const override { return UMatterDefinition::StaticClass(); }
	virtual uint32 GetCategories() override { return EAssetTypeCategories::Misc; }
};

class FMatterCatalogAssetTypeActions : public FAssetTypeActions_Base
{
public:
	virtual FText GetName() const override { return NSLOCTEXT("AssetTypeActions", "MatterCatalogAssetTypeName", "Matter Catalog"); }
	virtual FColor GetTypeColor() const override { return FColor(180, 130, 70); }
	virtual UClass* GetSupportedClass() const override { return UMatterCatalog::StaticClass(); }
	virtual uint32 GetCategories() override { return EAssetTypeCategories::Misc; }

	virtual void GetActions(const TArray<UObject*>& InObjects, FMenuBuilder& MenuBuilder) override
	{
		FAssetTypeActions_Base::GetActions(InObjects, MenuBuilder);

		MenuBuilder.AddMenuEntry(
			LOCTEXT("GeneratePipelineMenuLabel", "Generate Pipeline"),
			LOCTEXT("GeneratePipelineMenuTooltip", "Generate UMatterDefinition assets from this catalog using the configured generation pipeline."),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), "ClassIcon.DataAsset"),
			FUIAction(FExecuteAction::CreateLambda([InObjects]()
			{
				for (UObject* Object : InObjects)
				{
					if (UMatterCatalog* Catalog = Cast<UMatterCatalog>(Object))
					{
						ExecuteGenerateOnCatalog(Catalog);
					}
				}
			}))
		);
	}

private:
	static void ExecuteGenerateOnCatalog(UMatterCatalog* Catalog)
	{
		if (!Catalog)
		{
			return;
		}

		// Register the catalog's category tag if it isn't already known. This
		// lets designers add new categories by editing the asset without
		// requiring a code change in MatterSystem.cpp.
		UGameplayTagsManager& TagManager = UGameplayTagsManager::Get();
		for (const FMatterCatalogEntry& Entry : Catalog->Entries)
		{
			if (Entry.Category.IsValid() && !Entry.Category.RequestDirectParent().IsValid())
			{
				// AddNativeGameplayTag is idempotent - already-registered tags
				// are silently ignored, so the safe-registration strategy
				// reduces to "always add".
				TagManager.AddNativeGameplayTag(Entry.Category.GetTagName(), Entry.Category.GetTagName().ToString());
			}
		}

		TArray<FText> Errors;
		const FMatterGenerationResult Result = UMatterGenerationPipeline::GenerateAllFromCatalog(Catalog, Errors);

		FNotificationInfo Info(FText::GetEmpty());
		Info.ExpireDuration = 5.0f;
		Info.bUseLargeFont = false;
		Info.bUseThrobber = true;
		Info.bFireAndForget = true;

		if (Result.bSucceeded)
		{
			Info.Text = FText::Format(
				LOCTEXT("GenerationSucceeded", "Generated {0}/{1} matter assets from '{2}'."),
				Result.GeneratedCount, Result.TotalAttempted, FText::FromName(Catalog->GetFName()));
			Info.Image = FAppStyle::GetBrush("Icons.Check");
		}
		else
		{
			FFormatNamedArguments Args;
			Args.Add(TEXT("Generated"), Result.GeneratedCount);
			Args.Add(TEXT("Total"), Result.TotalAttempted);
			Args.Add(TEXT("Catalog"), FText::FromName(Catalog->GetFName()));
			Args.Add(TEXT("Errors"), FText::FromString(FString::JoinBy(Errors, TEXT("; "), [](const FText& E) { return E.ToString(); })));

			Info.Text = FText::Format(
				LOCTEXT("GenerationFailed", "Generation failed for '{Catalog}' ({Generated}/{Total} succeeded). {Errors}"),
				Args);
			Info.Image = FAppStyle::GetBrush("Icons.Error");
		}

		FSlateNotificationManager::Get().AddNotification(Info);
	}
};

IMPLEMENT_MODULE(FMatterCoreEditorModule, MatterCoreEditor);

FMatterCoreEditorModule::FMatterCoreEditorModule()
{
}

void FMatterCoreEditorModule::StartupModule()
{
	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();

	MatterAssetTypeActions = MakeShared<FMatterAssetTypeActions>();
	AssetTools.RegisterAssetTypeActions(MatterAssetTypeActions.ToSharedRef());

	MatterCatalogAssetTypeActions = MakeShared<FMatterCatalogAssetTypeActions>();
	AssetTools.RegisterAssetTypeActions(MatterCatalogAssetTypeActions.ToSharedRef());
}

void FMatterCoreEditorModule::ShutdownModule()
{
	if (FModuleManager::Get().IsModuleLoaded("AssetTools"))
	{
		IAssetTools& AssetTools = FModuleManager::GetModuleChecked<FAssetToolsModule>("AssetTools").Get();
		AssetTools.UnregisterAssetTypeActions(MatterAssetTypeActions.ToSharedRef());
		AssetTools.UnregisterAssetTypeActions(MatterCatalogAssetTypeActions.ToSharedRef());
	}
}

#undef LOCTEXT_NAMESPACE
