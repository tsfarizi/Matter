// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Factories/Factory.h"
#include "MatterDefinitionData.h"
#include "Extensions/MatterTransformationExtension.h"
#include "MatterTransformationDefinitionFactory.generated.h"

// Forward declarations
class UMatterDefinition;

/**
 * EMatterTransformationGenerationMode
 * Modes for generating transformation definitions
 */
UENUM(BlueprintType)
enum class EMatterTransformationGenerationMode : uint8
{
	/** Manual single asset creation */
	Manual						UMETA(DisplayName = "Manual / Single Definition"),
	
	/** Generate transformation rules for existing Core materials */
	GenerateTransformationRules	UMETA(DisplayName = "Generate Transformation Rules (Batch)")
};

/**
 * UMatterTransformationDefinitionFactory
 * Factory for creating MatterDefinition assets with TransformationExtension.
 * 
 * Supports generating the complete transformation chain logic (Raw -> Intermediate -> Final)
 * and attaching it to the Raw material definition.
 */
UCLASS(HideCategories=(Object))
class MATTERTRANSFORMATIONEDITOR_API UMatterTransformationDefinitionFactory : public UFactory
{
	GENERATED_BODY()

public:
	UMatterTransformationDefinitionFactory();

	//=========================================================================
	// FACTORY CONFIGURATION
	//=========================================================================

	/** Generation mode selection */
	UPROPERTY(EditAnywhere, Category = "Transformation Definition")
	EMatterTransformationGenerationMode GenerationMode = EMatterTransformationGenerationMode::GenerateTransformationRules;

	//=========================================================================
	// UFACTORY OVERRIDES
	//=========================================================================

	virtual UObject* FactoryCreateNew(
		UClass* InClass,
		UObject* InParent,
		FName InName,
		EObjectFlags Flags,
		UObject* Context,
		FFeedbackContext* Warn
	) override;

	virtual uint32 GetMenuCategories() const override;
	virtual FText GetDisplayName() const override;
	virtual FString GetDefaultNewAssetName() const override;

	//=========================================================================
	// PUBLIC HELPERS
	//=========================================================================

	/** Generates the strict 3-step rules for a given material category */
	static void GenerateTransformationSteps(const FGameplayTag& MaterialTag, TArray<FTransformationStep>& OutSteps);

	/** Helper to create the intermediate asset (e.g. Nugget) - Static for access from Core Factory */
	static UMatterDefinition* CreateIntermediateAsset(UMatterDefinition* SourceDef, const FGameplayTag& FormTag, UObject* InParent);

private:
	/** 
	 * Adds transformation logic to a Raw Material Definition.
	 * NOTE: Transformation rules usually live on the Raw material (or the starting point).
	 * Unlike Refinery which creates a NEW asset (Ingot), Transformation defines the PATH.
	 * So this Factory might actually Modify existing assets or Create a "Rules Asset" if architecture differs.
	 * 
	 * Based on current architecture: UMatterTransformationExtension is an extension on UMatterDefinition.
	 * Ideally, we want to Add/Update this extension on the RAW material definition (e.g. MD_Iron_Ore).
	 * 
	 * However, UFactory usually creates NEW objects. 
	 * If we are "Generating", we might be creating a new Definition that IS the transformation rule? 
	 * Or are we just updating the existing MD_Iron_Ore?
	 * 
	 * Strategy:
	 * - Manual: Creates a new generic MatterDefinition with TransformationExtension (User configures).
	 * - Generate: Finds MD_Iron_Ore, checks if it has extension. If not, adds it and saves.
	 *   BUT Factory return type is UObject*.
	 *   
	 *   If "Generate", we will return the LAST modified/created asset to show focus.
	 */
	UObject* ProcessGeneration(UClass* InClass, UObject* InParent, FName InName, EObjectFlags Flags);
};
