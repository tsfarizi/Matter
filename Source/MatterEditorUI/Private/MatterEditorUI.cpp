// Copyright Teuku. All Rights Reserved.

#include "MatterEditorUI.h"
#include "SMatterFactoryConfigWidget.h"
#include "MatterDefinitionFactory.h"
#include "Widgets/SWindow.h"
#include "Framework/Application/SlateApplication.h"
#include "Editor.h"

#define LOCTEXT_NAMESPACE "FMatterEditorUIModule"

static bool OpenConfigWindow(UMatterDefinitionFactory* Factory)
{
	if (!Factory) return false;

	TSharedPtr<SWindow> ConfigWindow = SNew(SWindow)
		.Title(NSLOCTEXT("MatterFactory", "ConfigTitle", "Matter Definition Configuration"))
		.ClientSize(FVector2D(600, 500))
		.SupportsMinimize(false)
		.SupportsMaximize(false)
		.SizingRule(ESizingRule::UserSized)
		.HasCloseButton(true)
		.IsTopmostWindow(false)
		.FocusWhenFirstShown(true)
		.ActivationPolicy(EWindowActivationPolicy::Always);

	TSharedRef<SMatterFactoryConfigWidget> ConfigWidget = 
		SNew(SMatterFactoryConfigWidget, Factory);

	ConfigWindow->SetContent(ConfigWidget);

	GEditor->EditorAddModalWindow(ConfigWindow.ToSharedRef());

	return ConfigWidget->WasOKClicked();
}

void FMatterEditorUIModule::StartupModule()
{
	// Bind configuration delegate
	UMatterDefinitionFactory::OnConfigureFactory.BindStatic(&OpenConfigWindow);
}

void FMatterEditorUIModule::ShutdownModule()
{
	// Unbind configuration delegate
	UMatterDefinitionFactory::OnConfigureFactory.Unbind();
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FMatterEditorUIModule, MatterEditorUI)
