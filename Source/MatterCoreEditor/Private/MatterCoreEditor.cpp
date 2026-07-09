// Copyright Epic Games, All Rights Reserved.

#include "MatterCoreEditor.h"
#include "MatterCatalogEntry.h"
#include "MatterDefinition.h"
#include "MatterTagLibrary.h"
#include "MatterGenerationPipeline.h"
#include "MatterGenerationSubsystem.h"

#include "Modules/ModuleManager.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "GameplayTagsManager.h"
#include "Styling/AppStyle.h"
#include "AssetRegistry/AssetData.h"
#include "IAssetTools.h"
#include "AssetTypeActions_Base.h"
#include "Editor.h"

#define LOCTEXT_NAMESPACE "MatterCoreEditor"

class FMatterAssetTypeActions : public FAssetTypeActions_Base
{
public:
	virtual FText GetName() const override { return LOCTEXT("MatterDefinitionAssetTypeName", "Matter Definition"); }
	virtual FColor GetTypeColor() const override { return FColor(150, 100, 50); }
	virtual UClass* GetSupportedClass() const override { return UMatterDefinition::StaticClass(); }
	virtual uint32 GetCategories() override { return EAssetTypeCategories::Misc; }
};

class FMatterCatalogAssetTypeActions : public FAssetTypeActions_Base
{
public:
	virtual FText GetName() const override { return LOCTEXT("MatterCatalogAssetTypeName", "Matter Catalog"); }
	virtual FColor GetTypeColor() const override { return FColor(180, 130, 70); }
	virtual UClass* GetSupportedClass() const override { return UMatterCatalog::StaticClass(); }
	virtual uint32 GetCategories() override { return EAssetTypeCategories::Misc; }

	virtual void GetActions(const TArray<UObject*>& InObjects, FMenuBuilder& MenuBuilder) override
	{
		FAssetTypeActions_Base::GetActions(InObjects, MenuBuilder);

		MenuBuilder.AddMenuEntry(
			LOCTEXT("GeneratePipelineMenuLabel", "Generate Pipeline"),
			LOCTEXT("GeneratePipelineMenuTooltip", "Generate UMatterDefinition assets for every row in this catalog."),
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
	/**
	 * Right-click handler. Delegates to UMatterGenerationSubsystem (the
	 * service layer) and surfaces the result as a toast notification.
	 */
	static void ExecuteGenerateOnCatalog(UMatterCatalog* Catalog)
	{
		if (!Catalog)
		{
			return;
		}

		UMatterGenerationSubsystem* Subsystem = UMatterGenerationSubsystem::Get();
		if (!Subsystem)
		{
			ShowNotification(LOCTEXT("NoSubsystem", "Matter generation subsystem unavailable - is this an editor session?"), false);
			return;
		}

		// Register any new categories the designer added since the last session.
		// (Catalog rows may carry tags the native MatterSystem module didn't
		// pre-register; this keeps the picker in sync.)
		UGameplayTagsManager& TagManager = UGameplayTagsManager::Get();
		for (const FMatterCatalogEntry& Entry : Catalog->Entries)
		{
			if (Entry.Category.IsValid() && !Entry.Category.RequestDirectParent().IsValid())
			{
				TagManager.AddNativeGameplayTag(Entry.Category.GetTagName(), Entry.Category.GetTagName().ToString());
			}
		}

		FMatterGenerationRequest Request;
		Request.Catalog = Catalog;
		const FMatterGenerationResult Result = Subsystem->Generate(Request);

		FNotificationInfo Info(FText::GetEmpty());
		Info.ExpireDuration = 5.0f;
		Info.bUseLargeFont = false;
		Info.bUseThrobber = true;
		Info.bFireAndForget = true;

		if (Result.bSucceeded)
		{
			Info.Text = FText::Format(
				LOCTEXT("GenerationSucceeded", "Generated {0} matter assets from '{1}'."),
				FText::AsNumber(Result.Generated.Num()),
				FText::FromName(Catalog->GetFName()));
			Info.Image = FAppStyle::GetBrush("Icons.Check");
		}
		else
		{
			FFormatNamedArguments Args;
			Args.Add(TEXT("Catalog"), FText::FromName(Catalog->GetFName()));
			Args.Add(TEXT("Errors"), FText::FromString(FString::Join(Result.Errors, TEXT("; "))));
			Info.Text = FText::Format(
				LOCTEXT("GenerationFailed", "Generation failed for '{Catalog}'. {Errors}"),
				Args);
			Info.Image = FAppStyle::GetBrush("Icons.Error");
		}
		FSlateNotificationManager::Get().AddNotification(Info);
	}

	static void ShowNotification(const FText& Message, bool bSuccess)
	{
		FNotificationInfo Info(Message);
		Info.ExpireDuration = 4.0f;
		Info.bUseLargeFont = false;
		Info.bFireAndForget = true;
		Info.Image = bSuccess
			? FAppStyle::GetBrush("Icons.Check")
			: FAppStyle::GetBrush("Icons.Error");
		FSlateNotificationManager::Get().AddNotification(Info);
	}
};

IMPLEMENT_MODULE(FMatterCoreEditorModule, MatterCoreEditor);

FMatterCoreEditorModule::FMatterCoreEditorModule() {}

void FMatterCoreEditorModule::StartupModule()
{
	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();

	MatterAssetTypeActions = MakeShared<FMatterAssetTypeActions>();
	AssetTools.RegisterAssetTypeActions(MatterAssetTypeActions.ToSharedRef());

	MatterCatalogAssetTypeActions = MakeShared<FMatterCatalogAssetTypeActions>();
	AssetTools.RegisterAssetTypeActions(MatterCatalogAssetTypeActions.ToSharedRef());

	// Force the subsystem to be created eagerly so right-click → Generate
	// works on the first click (subsystem is lazy by default).
	UMatterGenerationSubsystem::Get();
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
