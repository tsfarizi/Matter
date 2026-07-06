// Copyright Teuku. All Rights Reserved.

#include "SMatterFactoryConfigWidget.h"
#include "MatterDefinitionFactory.h"
#include "MatterBatchGeneratorUtility.h"
#include "MaterialEnumHelper.h"
#include "SlateOptMacros.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/AppStyle.h"

#define LOCTEXT_NAMESPACE "SMatterFactoryConfigWidget"

void SMatterFactoryConfigWidget::Construct(const FArguments& InArgs, UMatterDefinitionFactory* InFactory)
{
	Factory = InFactory;

	ModeOptions.Add(MakeShared<FString>(TEXT("Generate All Tiers (Complete Pipeline)")));
	ModeOptions.Add(MakeShared<FString>(TEXT("Batch Generate Core Assets Only")));
	ModeOptions.Add(MakeShared<FString>(TEXT("Manual / Single Definition")));

	FormOptions.Add(MakeShared<FString>(TEXT("Ore")));
	FormOptions.Add(MakeShared<FString>(TEXT("Log")));
	FormOptions.Add(MakeShared<FString>(TEXT("Stone")));

	ChildSlot
	[
		SNew(SBorder)
		.Padding(FMargin(10.0f))
		[
			SNew(SVerticalBox)

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 0.0f, 0.0f, 10.0f)
			[
				CreateModeSelector()
			]

			+ SVerticalBox::Slot()
			.FillHeight(1.0f)
			.Padding(0.0f, 0.0f, 0.0f, 10.0f)
			[
				SAssignNew(BatchOptionsContainer, SBox)
				[
					CreateBatchOptions()
				]
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 0.0f, 0.0f, 10.0f)
			[
				SAssignNew(ManualOptionsContainer, SBox)
				.Visibility(EVisibility::Collapsed)
				[
					CreateManualOptions()
				]
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				CreateActionButtons()
			]
		]
	];

	UpdateOptionsVisibility();
}

TSharedRef<SWidget> SMatterFactoryConfigWidget::CreateModeSelector()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("Generation Mode:")))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.0f, 5.0f, 0.0f, 0.0f)
		[
			SAssignNew(ModeComboBox, SComboBox<TSharedPtr<FString>>)
			.OptionsSource(&ModeOptions)
			.OnGenerateWidget(this, &SMatterFactoryConfigWidget::OnGenerateModeWidget)
			.OnSelectionChanged(this, &SMatterFactoryConfigWidget::OnModeChanged)
			[
				SNew(STextBlock)
				.Text(this, &SMatterFactoryConfigWidget::GetCurrentModeText)
			]
		];
}

TSharedRef<SWidget> SMatterFactoryConfigWidget::CreateBatchOptions()
{
	MaterialCheckboxes.Reset();
	TArray<FMaterialEnumHelper::FMaterialCategory> Categories = FMaterialEnumHelper::GetMaterialCategories();
	TSharedRef<SVerticalBox> CheckboxContainer = SNew(SVerticalBox);

	for (const auto& Category : Categories)
	{
		CheckboxContainer->AddSlot()
			.AutoHeight()
			.Padding(5.0f, 10.0f, 5.0f, 5.0f)
			[
				SNew(STextBlock)
				.Text(Category.Name)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
				.ColorAndOpacity(FLinearColor(0.8f, 0.8f, 0.8f))
			];

		TSharedRef<SUniformGridPanel> CategoryGrid = SNew(SUniformGridPanel)
			.SlotPadding(FMargin(5.0f, 2.0f));

		int32 Col = 0;
		int32 Row = 0;
		const int32 MaxCols = 3;

		for (const FName& MaterialName : Category.Materials)
		{
			TSharedPtr<SCheckBox> Checkbox;
			
			CategoryGrid->AddSlot(Col, Row)
				[
					SAssignNew(Checkbox, SCheckBox)
					.IsChecked(ECheckBoxState::Unchecked)
					.Content()
					[
						SNew(STextBlock)
						.Text(FText::FromName(MaterialName))
					]
				];

			MaterialCheckboxes.Add(MaterialName, Checkbox);

			Col++;
			if (Col >= MaxCols)
			{
				Col = 0;
				Row++;
			}
		}

		CheckboxContainer->AddSlot()
			.AutoHeight()
			.Padding(5.0f)
			[
				CategoryGrid
			];
	}

	return SNew(SScrollBox)
		.Orientation(Orient_Vertical)
		+ SScrollBox::Slot()
		[
			SNew(SVerticalBox)

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(5.0f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				.Padding(2.0f)
				[
					SNew(SButton)
					.Text(FText::FromString(TEXT("Select All")))
					.HAlign(HAlign_Center)
					.OnClicked(this, &SMatterFactoryConfigWidget::OnSelectAllPresets)
				]
				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				.Padding(2.0f)
				[
					SNew(SButton)
					.Text(FText::FromString(TEXT("Clear All")))
					.HAlign(HAlign_Center)
					.OnClicked(this, &SMatterFactoryConfigWidget::OnClearAllPresets)
				]
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(5.0f)
			[
				CheckboxContainer
			]
		];
}

TSharedRef<SWidget> SMatterFactoryConfigWidget::CreateManualOptions()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.0f, 5.0f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("Material Name:")))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.0f, 5.0f)
		[
			SAssignNew(MaterialNameInput, SEditableTextBox)
			.HintText(FText::FromString(TEXT("e.g., Iron, Oak, Granite")))
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.0f, 10.0f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("Form:")))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.0f, 5.0f)
		[
			SAssignNew(FormComboBox, SComboBox<TSharedPtr<FString>>)
			.OptionsSource(&FormOptions)
			.OnGenerateWidget(this, &SMatterFactoryConfigWidget::OnGenerateFormWidget)
			.OnSelectionChanged(this, &SMatterFactoryConfigWidget::OnFormChanged)
			[
				SNew(STextBlock)
				.Text(this, &SMatterFactoryConfigWidget::GetCurrentFormText)
			]
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.0f, 10.0f)
		[
			SAssignNew(GenerateNextTierCheckbox, SCheckBox)
			.IsChecked(ECheckBoxState::Checked)
			.Content()
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("Generate Next Tier (Ore->Nugget->Ingot)")))
			]
		];
}

TSharedRef<SWidget> SMatterFactoryConfigWidget::CreateActionButtons()
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.FillWidth(1.0f)
		.Padding(2.0f)
		[
			SNew(SButton)
			.Text(FText::FromString(TEXT("OK")))
			.HAlign(HAlign_Center)
			.OnClicked(this, &SMatterFactoryConfigWidget::OnOKClicked)
		]
		+ SHorizontalBox::Slot()
		.FillWidth(1.0f)
		.Padding(2.0f)
		[
			SNew(SButton)
			.Text(FText::FromString(TEXT("Cancel")))
			.HAlign(HAlign_Center)
			.OnClicked(this, &SMatterFactoryConfigWidget::OnCancelClicked)
		];
}

void SMatterFactoryConfigWidget::OnModeChanged(TSharedPtr<FString> NewSelection, ESelectInfo::Type SelectInfo)
{
	if (NewSelection.IsValid())
	{
		SelectedModeIndex = ModeOptions.IndexOfByKey(NewSelection);
		UpdateOptionsVisibility();
	}
}

TSharedRef<SWidget> SMatterFactoryConfigWidget::OnGenerateModeWidget(TSharedPtr<FString> InItem) const
{
	return SNew(STextBlock).Text(FText::FromString(*InItem));
}

TSharedRef<SWidget> SMatterFactoryConfigWidget::OnGenerateTagWidget(TSharedPtr<FString> InItem) const
{
	return SNew(STextBlock).Text(FText::FromString(*InItem));
}

TSharedRef<SWidget> SMatterFactoryConfigWidget::OnGenerateFormWidget(TSharedPtr<FString> InItem) const
{
	return SNew(STextBlock).Text(FText::FromString(*InItem));
}

void SMatterFactoryConfigWidget::OnFormChanged(TSharedPtr<FString> NewSelection, ESelectInfo::Type SelectInfo)
{
	if (NewSelection.IsValid())
	{
		SelectedFormIndex = FormOptions.IndexOfByKey(NewSelection);
	}
}

FText SMatterFactoryConfigWidget::GetCurrentModeText() const
{
	if (ModeOptions.IsValidIndex(SelectedModeIndex))
	{
		return FText::FromString(*ModeOptions[SelectedModeIndex]);
	}
	return FText::FromString(TEXT("Select Mode"));
}

FText SMatterFactoryConfigWidget::GetCurrentTagText() const
{
	if (TagOptions.IsValidIndex(SelectedTagIndex))
	{
		return FText::FromString(*TagOptions[SelectedTagIndex]);
	}
	return FText::FromString(TEXT("Select Tag"));
}

FText SMatterFactoryConfigWidget::GetCurrentFormText() const
{
	if (FormOptions.IsValidIndex(SelectedFormIndex))
	{
		return FText::FromString(*FormOptions[SelectedFormIndex]);
	}
	return FText::FromString(TEXT("Ore"));
}

void SMatterFactoryConfigWidget::UpdateOptionsVisibility()
{
	if (BatchOptionsContainer.IsValid() && ManualOptionsContainer.IsValid())
	{
		if (SelectedModeIndex == 0 || SelectedModeIndex == 1)
		{
			BatchOptionsContainer->SetVisibility(EVisibility::Visible);
			ManualOptionsContainer->SetVisibility(EVisibility::Collapsed);
		}
		else
		{
			BatchOptionsContainer->SetVisibility(EVisibility::Collapsed);
			ManualOptionsContainer->SetVisibility(EVisibility::Visible);
		}
	}
}

TSet<FName> SMatterFactoryConfigWidget::GetSelectedMaterials() const
{
	TSet<FName> Selected;
	
	for (const auto& Pair : MaterialCheckboxes)
	{
		if (Pair.Value.IsValid() && Pair.Value->IsChecked())
		{
			Selected.Add(Pair.Key);
		}
	}
	
	return Selected;
}

FReply SMatterFactoryConfigWidget::OnSelectAllPresets()
{
	for (const auto& Pair : MaterialCheckboxes)
	{
		if (Pair.Value.IsValid())
		{
			Pair.Value->SetIsChecked(ECheckBoxState::Checked);
		}
	}
	return FReply::Handled();
}

FReply SMatterFactoryConfigWidget::OnClearAllPresets()
{
	for (const auto& Pair : MaterialCheckboxes)
	{
		if (Pair.Value.IsValid())
		{
			Pair.Value->SetIsChecked(ECheckBoxState::Unchecked);
		}
	}
	return FReply::Handled();
}

FReply SMatterFactoryConfigWidget::OnOKClicked()
{
	if (!Factory.IsValid())
	{
		return FReply::Handled();
	}

	if (SelectedModeIndex == 0 || SelectedModeIndex == 1)
	{
		TSet<FName> SelectedMaterials = GetSelectedMaterials();

		if (SelectedMaterials.Num() == 0)
		{
			UE_LOG(LogTemp, Warning, TEXT("[SMatterFactoryConfigWidget] No materials selected"));
			return FReply::Handled();
		}

		UE_LOG(LogTemp, Log, TEXT("[SMatterFactoryConfigWidget] Starting batch generation for %d materials"), SelectedMaterials.Num());

		if (SelectedModeIndex == 0)
		{
			UMatterBatchGeneratorUtility::GenerateAllTiers(SelectedMaterials);
		}
		else
		{
			UMatterBatchGeneratorUtility::GenerateCoreOnly(SelectedMaterials);
		}

		bOKClicked = false;
		TSharedPtr<SWindow> ParentWindow = FSlateApplication::Get().FindWidgetWindow(AsShared());
		if (ParentWindow.IsValid())
		{
			ParentWindow->RequestDestroyWindow();
		}

		return FReply::Handled();
	}

	Factory->GenerationMode = EMatterCoreGenerationMode::Manual;
	Factory->bGenerateNextStage = GenerateNextTierCheckbox->IsChecked();

	FString MaterialName = MaterialNameInput->GetText().ToString().TrimStartAndEnd();
	FString FormName = FormOptions.IsValidIndex(SelectedFormIndex) ? *FormOptions[SelectedFormIndex] : TEXT("Ore");
	
	if (MaterialName.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("[SMatterFactoryConfigWidget] Material name is empty"));
		return FReply::Handled();
	}

	FString Category;
	if (FormName == TEXT("Ore"))
	{
		Category = TEXT("Metal");
	}
	else if (FormName == TEXT("Log"))
	{
		Category = TEXT("Wood");
	}
	else // Stone
	{
		Category = TEXT("Stone");
	}

	FString FullTag = FString::Printf(TEXT("Material.%s.%s.%s"), *Category, *MaterialName, *FormName);
	Factory->ManualTagSelect = FGameplayTag::RequestGameplayTag(FName(*FullTag));
	
	UE_LOG(LogTemp, Log, TEXT("[SMatterFactoryConfigWidget] Manual tag constructed: %s"), *FullTag);

	bOKClicked = true;

	TSharedPtr<SWindow> ParentWindow = FSlateApplication::Get().FindWidgetWindow(AsShared());
	if (ParentWindow.IsValid())
	{
		ParentWindow->RequestDestroyWindow();
	}

	return FReply::Handled();
}

FReply SMatterFactoryConfigWidget::OnCancelClicked()
{
	bOKClicked = false;

	TSharedPtr<SWindow> ParentWindow = FSlateApplication::Get().FindWidgetWindow(AsShared());
	if (ParentWindow.IsValid())
	{
		ParentWindow->RequestDestroyWindow();
	}

	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
