// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

/**
 * One shared chip look for every casino chip spawner.
 * Mapping lives in Content/Data/HavenChipVisuals.json: denomination -> mesh + material.
 */
namespace HavenChipVisuals
{
	struct FEntry
	{
		int32 Denomination = 0;
		FString MeshPath;
		FString MaterialPath;
	};

	struct FTable
	{
		FString DefaultMesh = TEXT("/Game/Art/CasinoProps/Meshes/SM_Haven_Chip.SM_Haven_Chip");
		TArray<FEntry> Entries;
		bool bLoaded = false;
	};

	inline FTable& Get()
	{
		static FTable Table;
		if (Table.bLoaded)
		{
			return Table;
		}
		Table.bLoaded = true;

		auto Add = [&](int32 Denom, const TCHAR* Material)
		{
			FEntry Entry;
			Entry.Denomination = Denom;
			Entry.MeshPath = Table.DefaultMesh;
			Entry.MaterialPath = Material;
			Table.Entries.Add(Entry);
		};
		Add(1000, TEXT("/Game/Art/CasinoProps/Materials/M_Chip_1K_Green.M_Chip_1K_Green"));
		Add(5000, TEXT("/Game/Art/CasinoProps/Materials/M_Chip_5K_Blue.M_Chip_5K_Blue"));
		Add(10000, TEXT("/Game/Art/CasinoProps/Materials/M_Chip_10K_Red.M_Chip_10K_Red"));
		Add(25000, TEXT("/Game/Art/CasinoProps/Materials/M_Chip_25K_Pink.M_Chip_25K_Pink"));
		Add(50000, TEXT("/Game/Art/CasinoProps/Materials/M_Chip_50K_Gold.M_Chip_50K_Gold"));
		Add(100000, TEXT("/Game/Art/CasinoProps/Materials/M_Chip_100K_Black.M_Chip_100K_Black"));

		FString Json;
		const FString Path = FPaths::ProjectContentDir() / TEXT("Data/HavenChipVisuals.json");
		if (FFileHelper::LoadFileToString(Json, *Path))
		{
			TSharedPtr<FJsonObject> Root;
			const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
			if (FJsonSerializer::Deserialize(Reader, Root) && Root.IsValid())
			{
				FString Mesh;
				if (Root->TryGetStringField(TEXT("mesh"), Mesh) && !Mesh.IsEmpty())
				{
					Table.DefaultMesh = Mesh;
					for (FEntry& Entry : Table.Entries)
					{
						Entry.MeshPath = Mesh;
					}
				}
				const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
				if (Root->TryGetArrayField(TEXT("denominations"), Rows) && Rows)
				{
					for (const TSharedPtr<FJsonValue>& Value : *Rows)
					{
						const TSharedPtr<FJsonObject> Row = Value.IsValid() ? Value->AsObject() : nullptr;
						if (!Row.IsValid()) continue;
						const int32 Denom = static_cast<int32>(Row->GetNumberField(TEXT("denomination")));
						FEntry* Found = Table.Entries.FindByPredicate([&](const FEntry& Entry) { return Entry.Denomination == Denom; });
						if (!Found)
						{
							FEntry Entry;
							Entry.Denomination = Denom;
							Entry.MeshPath = Table.DefaultMesh;
							Table.Entries.Add(Entry);
							Found = &Table.Entries.Last();
						}
						FString RowMesh;
						if (Row->TryGetStringField(TEXT("mesh"), RowMesh) && !RowMesh.IsEmpty()) Found->MeshPath = RowMesh;
						FString Material;
						if (Row->TryGetStringField(TEXT("material"), Material) && !Material.IsEmpty()) Found->MaterialPath = Material;
					}
				}
			}
		}
		Table.Entries.Sort([](const FEntry& A, const FEntry& B) { return A.Denomination > B.Denomination; });
		return Table;
	}

	inline const FEntry* Find(int32 Denomination)
	{
		for (const FEntry& Entry : Get().Entries)
		{
			if (Entry.Denomination == Denomination) return &Entry;
		}
		return nullptr;
	}

	inline UStaticMesh* MeshFor(int32 Denomination)
	{
		const FEntry* Entry = Find(Denomination);
		const FString Path = Entry ? Entry->MeshPath : Get().DefaultMesh;
		return LoadObject<UStaticMesh>(nullptr, *Path);
	}

	inline UMaterialInterface* MaterialFor(int32 Denomination)
	{
		const FEntry* Entry = Find(Denomination);
		return Entry ? LoadObject<UMaterialInterface>(nullptr, *Entry->MaterialPath) : nullptr;
	}

	
	inline float DiameterMultiplier(int32 Denomination)
	{
		switch (Denomination)
		{
		case 5000: return 1.05f;
		case 10000: return 1.10f;
		case 25000: return 1.15f;
		case 50000: return 1.22f;
		case 100000: return 1.30f;
		default: return 1.00f;
		}
	}

	inline float ThicknessMultiplier(int32 Denomination)
	{
		return Denomination == 100000 ? 1.15f : 1.f;
	}

	/** 2.0x overall, times the denomination diameter multiplier. */
	inline FVector DisplayScale(int32 Denomination, float Overall = 2.0f)
	{
		const float Diameter = Overall * DiameterMultiplier(Denomination);
		const float Thickness = Diameter * ThicknessMultiplier(Denomination);
		return FVector(Diameter, Diameter, Thickness);
	}

	inline float DisplayDiameter(int32 Denomination, float Overall = 2.0f)
	{
		// SM_Haven_Chip radius is about 2.4 cm at scale 1.
		return 4.8f * Overall * DiameterMultiplier(Denomination);
	}

	/** Apply the shared mesh and material for a denomination to a chip component. */
	inline void Apply(UStaticMeshComponent* Chip, int32 Denomination)
	{
		if (!Chip) return;
		if (UStaticMesh* Mesh = MeshFor(Denomination))
		{
			Chip->SetStaticMesh(Mesh);
		}
		if (UMaterialInterface* Material = MaterialFor(Denomination))
		{
			Chip->SetMaterial(0, Material);
		}
	}

	/** Break an amount into chip counts, largest denomination first. Returns denominations parallel to counts. */
	inline void Breakdown(int32 Amount, TArray<int32>& OutDenoms, TArray<int32>& OutCounts)
	{
		OutDenoms.Reset();
		OutCounts.Reset();
		int32 Remaining = FMath::Max(0, Amount);
		for (const FEntry& Entry : Get().Entries)
		{
			if (Entry.Denomination <= 0) continue;
			const int32 Count = Remaining / Entry.Denomination;
			Remaining -= Count * Entry.Denomination;
			if (Count > 0)
			{
				OutDenoms.Add(Entry.Denomination);
				OutCounts.Add(Count);
			}
		}
	}
}
