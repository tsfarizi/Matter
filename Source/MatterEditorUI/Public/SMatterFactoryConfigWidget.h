// Copyright Teuku. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "GameplayTagContainer.h"

// Forward declarations
class UMatterDefinitionFactory;
class SCheckBox;

/**
 * Slate widget for configuring Matter Definition factory generation
 */
class MATTEREDITORUI_API SMatterFactoryConfigWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMatterFactoryConfigWidget) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, UMatterDefinitionFactory* InFactory);

	/** Returns true if user clicked OK */
	bool WasOKClicked() const { return bOKClicked; }

private:
	/** Reference to the factory we're configuring */
	TWeakObjectPtr<UMatterDefinitionFactory> Factory;

	/** Did user click OK? */
	bool bOKClicked = false;

	/** Mode selection items */
	TArray<TSharedPtr<FString>> ModeOptions;
	TSharedPtr<SComboBox<TSharedPtr<FString>>> ModeComboBox;
	int32 SelectedModeIndex = 0;

	/** Preset checkboxes for batch generation (all 15 materials) */
	TMap<FName, TSharedPtr<SCheckBox>> MaterialCheckboxes;

	/** Manual mode tag selection */
	TArray<TSharedPtr<FString>> TagOptions;
	TSharedPtr<SComboBox<TSharedPtr<FString>>> TagComboBox;
	int32 SelectedTagIndex = 0;

	/** Manual mode: Material name text input */
	TSharedPtr<SEditableTextBox> MaterialNameInput;
	
	/** Manual mode: Form dropdown (Ore/Log/Stone) */
	TArray<TSharedPtr<FString>> FormOptions;
	TSharedPtr<SComboBox<TSharedPtr<FString>>> FormComboBox;
	int32 SelectedFormIndex = 0;

	/** Generate next tier checkbox for manual mode */
	TSharedPtr<SCheckBox> GenerateNextTierCheckbox;

	/** Container widgets for mode-specific options */
	TSharedPtr<SWidget> BatchOptionsContainer;
	TSharedPtr<SWidget> ManualOptionsContainer;

	//=========================================================================
	// HELPERS
	//=========================================================================

	/** Get set of selected materials from checkboxes */
	TSet<FName> GetSelectedMaterials() const;

	//=========================================================================
	// UI BUILD METHODS
	//=========================================================================

	/** Build mode selector */
	TSharedRef<SWidget> CreateModeSelector();

	/** Build preset checkboxes for batch mode */
	TSharedRef<SWidget> CreateBatchOptions();

	/** Build tag selector for manual mode */
	TSharedRef<SWidget> CreateManualOptions();

	/** Build action buttons (OK/Cancel) */
	TSharedRef<SWidget> CreateActionButtons();

	//=========================================================================
	// CALLBACKS
	//=========================================================================

	/** Called when mode selection changes */
	void OnModeChanged(TSharedPtr<FString> NewSelection, ESelectInfo::Type SelectInfo);

	/** Generate widget for mode combo box */
	TSharedRef<SWidget> OnGenerateModeWidget(TSharedPtr<FString> InItem) const;

	/** Generate widget for tag combo box */
	TSharedRef<SWidget> OnGenerateTagWidget(TSharedPtr<FString> InItem) const;

	/** Generate widget for form combo box */
	TSharedRef<SWidget> OnGenerateFormWidget(TSharedPtr<FString> InItem) const;
	
	/** Called when form selection changes */
	void OnFormChanged(TSharedPtr<FString> NewSelection, ESelectInfo::Type SelectInfo);

	/** Get current mode text */
	FText GetCurrentModeText() const;

	/** Get current tag text */
	FText GetCurrentTagText() const;
	
	/** Get current form text */
	FText GetCurrentFormText() const;

	/** Update visibility of option containers based on mode */
	void UpdateOptionsVisibility();

	/** OK button clicked */
	FReply OnOKClicked();

	/** Cancel button clicked */
	FReply OnCancelClicked();

	/** Select All button for presets */
	FReply OnSelectAllPresets();

	/** Clear All button for presets */
	FReply OnClearAllPresets();
};
