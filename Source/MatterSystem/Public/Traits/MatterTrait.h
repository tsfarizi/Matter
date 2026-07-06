// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MassEntityTraitBase.h"
#include "MatterTrait.generated.h"

// Forward declarations
class UMatterDefinition;
struct FMassEntityTemplateBuildContext;

/**
 * UMatterTrait
 * Agnostic Executor untuk MatterDefinition.
 * 
 * Trait ini tidak mengetahui detail implementasi ekstensi.
 * Ia hanya bertugas sebagai "Mandor" yang:
 * 1. Mendaftarkan shared fragment untuk referensi MatterDefinition
 * 2. Memerintahkan setiap ekstensi untuk merakit dirinya ke dalam entitas
 * 
 * Fitur baru (Audio, Visual, Radiasi) dapat ditambahkan tanpa
 * memodifikasi kelas ini - cukup buat ekstensi baru.
 */
UCLASS(meta = (DisplayName = "Matter Trait"))
class MATTERSYSTEM_API UMatterTrait : public UMassEntityTraitBase
{
	GENERATED_BODY()

public:
	/** Template MatterDefinition yang akan di-bake ke fragments */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Matter")
	TObjectPtr<UMatterDefinition> MatterTemplate;

protected:
	/** BuildTemplate: Mendaftarkan fragments ke entity template */
	virtual void BuildTemplate(FMassEntityTemplateBuildContext& BuildContext, const UWorld& World) const override;
};
