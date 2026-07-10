// Copyright Teuku. All Rights Reserved.

#include "MatterCatalogEntry.h"
#include "MatterTagLibrary.h"

namespace
{
	/** Single hardcoded material row. Used to seed new catalogs with sensible defaults. */
	struct FDefaultMaterial
	{
		const TCHAR* MaterialName;
		const TCHAR* Category;
		float Mass;
		float Volume;
		float BaseDurability;
		float BasePrice;
		const TCHAR* RarityTagName;
		FLinearColor BaseColor;
	};

	/** Built-in starter library. Mirrors the legacy UMatterPresets::BuildDefaultCatalog. */
	static TArray<FDefaultMaterial> MakeDefaultMaterials()
	{
		return {
			// Metals
			{ TEXT("Iron"),     TEXT("Metal"), 1.0f,  0.001f, 100.0f, 10.0f,  TEXT("Rarity.Common"),    FLinearColor(0.6f,  0.55f, 0.5f)  },
			{ TEXT("Steel"),    TEXT("Metal"), 1.0f,  0.001f, 150.0f, 25.0f,  TEXT("Rarity.Uncommon"),  FLinearColor(0.7f,  0.7f,  0.75f) },
			{ TEXT("Bronze"),   TEXT("Metal"), 1.0f,  0.001f, 80.0f,  15.0f,  TEXT("Rarity.Common"),    FLinearColor(0.7f,  0.5f,  0.3f)  },
			{ TEXT("Silver"),   TEXT("Metal"), 1.0f,  0.001f, 70.0f,  100.0f, TEXT("Rarity.Rare"),      FLinearColor(0.85f, 0.85f, 0.9f)  },
			{ TEXT("Gold"),     TEXT("Metal"), 1.0f,  0.001f, 50.0f,  500.0f, TEXT("Rarity.Epic"),      FLinearColor(1.0f,  0.85f, 0.3f)  },
			{ TEXT("Platinum"), TEXT("Metal"), 1.2f,  0.001f, 80.0f,  800.0f, TEXT("Rarity.Legendary"), FLinearColor(0.9f,  0.9f,  0.95f) },
			// Woods
			{ TEXT("Oak"),      TEXT("Wood"),  0.5f,  0.001f, 50.0f,  5.0f,   TEXT("Rarity.Common"),    FLinearColor(0.6f,  0.4f,  0.25f) },
			{ TEXT("Ash"),      TEXT("Wood"),  0.5f,  0.001f, 45.0f,  5.0f,   TEXT("Rarity.Common"),    FLinearColor(0.7f,  0.5f,  0.3f)  },
			{ TEXT("Yew"),      TEXT("Wood"),  0.4f,  0.001f, 60.0f,  15.0f,  TEXT("Rarity.Uncommon"),  FLinearColor(0.55f, 0.4f,  0.25f) },
			{ TEXT("Ebony"),    TEXT("Wood"),  0.8f,  0.001f, 100.0f, 200.0f, TEXT("Rarity.Epic"),      FLinearColor(0.15f, 0.1f,  0.1f)  },
			{ TEXT("Teak"),     TEXT("Wood"),  0.55f, 0.001f, 90.0f,  80.0f,  TEXT("Rarity.Rare"),      FLinearColor(0.5f,  0.35f, 0.2f)  },
			{ TEXT("Cadamba"),  TEXT("Wood"),  0.3f,  0.001f, 25.0f,  3.0f,   TEXT("Rarity.Common"),    FLinearColor(0.75f, 0.6f,  0.4f)  },
			// Stones
			{ TEXT("Granite"),  TEXT("Stone"), 2.0f,  0.001f, 150.0f, 8.0f,   TEXT("Rarity.Common"),    FLinearColor(0.5f,  0.5f,  0.5f)  },
			{ TEXT("Marble"),   TEXT("Stone"), 2.0f,  0.001f, 120.0f, 30.0f,  TEXT("Rarity.Uncommon"),  FLinearColor(0.9f,  0.9f,  0.9f)  },
			{ TEXT("Obsidian"), TEXT("Stone"), 1.5f,  0.001f, 75.0f,  80.0f,  TEXT("Rarity.Rare"),      FLinearColor(0.1f,  0.1f,  0.15f) },
		};
	}
}

void UMatterCatalog::PopulateDefaultEntries()
{
	Entries.Reset();
	for (const FDefaultMaterial& D : MakeDefaultMaterials())
	{
		FMatterCatalogEntry Entry;
		Entry.MaterialName    = D.MaterialName;
		// Celah #7: Category is a typed FGameplayTag — constructed from the
		// "Material.<X>" form so the picker surfaces only valid registered
		// categories. RequestGameplayTag with ErrorIfNotFound=false lets the
		// default seed run before MatterSystem registers the root tags, but
		// the seed will be valid once the project is fully loaded.
		Entry.Category        = FGameplayTag::RequestGameplayTag(
			FName(FString::Printf(TEXT("Material.%s"), D.Category)),
			/*ErrorIfNotFound*/ false);
		Entry.Mass            = D.Mass;
		Entry.Volume          = D.Volume;
		Entry.BaseDurability  = D.BaseDurability;
		Entry.BasePrice       = D.BasePrice;
		Entry.RarityTag       = FGameplayTag::RequestGameplayTag(D.RarityTagName, /*ErrorIfNotFound*/ false);
		Entry.BaseColor       = D.BaseColor;
		Entry.MaterialHardness = 1.0f;
		Entries.Add(Entry);

		// E5: warn if the rarity tag did not resolve — this happens when the
		// native tags (registered by FMatterSystemModule) haven't been
		// registered yet at the time PopulateDefaultEntries runs, or when
		// the RarityTagName has a typo. The tag is left invalid on the
		// entry so the designer can see the issue in the editor.
		if (!Entry.RarityTag.IsValid())
		{
			UE_LOG(LogTemp, Warning,
				TEXT("UMatterCatalog::PopulateDefaultEntries: rarity tag '%s' for material '%s' did not resolve. "
					 "Make sure the MatterSystem module is loaded and the tag is registered as a native tag."),
				D.RarityTagName, D.MaterialName);
		}
	}
}

void UMatterCatalog::PostInitProperties()
{
	Super::PostInitProperties();

	// Intentionally do nothing.
	//
	// An earlier version of this method auto-populated the default starter
	// library on first construction, but that created a load-order race:
	// UMatterCatalog can be constructed by the editor factory BEFORE
	// FMatterSystemModule::StartupModule has registered the native
	// gameplay tags (Rarity.*, Material.*). When that happened,
	// PopulateDefaultEntries ran with RF_NeedLoad cleared and the
	// RequestGameplayTag(..., false) calls produced invalid FGameplayTag
	// rows that the designer then had to clean up by hand.
	//
	// The pipeline is now driven manually: designers click the
	// "Populate Default Entries" button on the catalog's details panel
	// after the engine has fully loaded. By then the MatterSystem module
	// is guaranteed to have run StartupModule and the native tags are
	// registered, so RequestGameplayTag resolves correctly.
}

void UMatterCatalog::PostLoad()
{
	Super::PostLoad();

	// Item 4: legacy-asset detection. Catalogs saved before the
	// Entry.Category FName → FGameplayTag change will load with an
	// invalid Category tag (the FName "Metal" is not a registered
	// tag — only "Material.Metal" is). We can't auto-recover the
	// original FName from the deserialized FGameplayTag, so we just
	// warn the user and let them re-pick — or use the new
	// "Clear Invalid Categories" Details-panel button to drop bad rows.
	int32 InvalidCount = 0;
	for (const FMatterCatalogEntry& Entry : Entries)
	{
		if (!Entry.Category.IsValid())
		{
			++InvalidCount;
		}
	}
	if (InvalidCount > 0)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("UMatterCatalog '%s' has %d entry/entries with invalid Category (legacy FName from before FGameplayTag migration). ")
			TEXT("Re-pick the Category for each row in the Details panel, or use the 'Clear Invalid Categories' button to drop them."),
			*GetName(), InvalidCount);
	}
}

void UMatterCatalog::ClearInvalidCategories()
{
	const int32 Removed = Entries.RemoveAll([](const FMatterCatalogEntry& Entry)
	{
		return !Entry.Category.IsValid();
	});
	if (Removed > 0)
	{
		UE_LOG(LogTemp, Display,
			TEXT("UMatterCatalog '%s': removed %d entry/entries with invalid Category."),
			*GetName(), Removed);
		MarkPackageDirty();
	}
}

FMatterCatalogEntry UMatterCatalog::FindByName(FName MaterialName, bool& bFound) const
{
	bFound = false;
	if (MaterialName.IsNone())
	{
		return FMatterCatalogEntry();
	}
	for (const FMatterCatalogEntry& Entry : Entries)
	{
		if (Entry.MaterialName == MaterialName)
		{
			bFound = true;
			return Entry;
		}
	}
	return FMatterCatalogEntry();
}

TArray<FMatterCatalogEntry> UMatterCatalog::FindByCategory(FGameplayTag Category) const
{
	TArray<FMatterCatalogEntry> Result;
	if (!Category.IsValid())
	{
		return Result;
	}
	for (const FMatterCatalogEntry& Entry : Entries)
	{
		if (Entry.Category == Category)
		{
			Result.Add(Entry);
		}
	}
	return Result;
}

const FMatterCatalogEntry* UMatterCatalog::FindByNameRaw(FName MaterialName) const
{
	if (MaterialName.IsNone())
	{
		return nullptr;
	}
	return Entries.FindByPredicate([MaterialName](const FMatterCatalogEntry& Entry)
	{
		return Entry.MaterialName == MaterialName;
	});
}
