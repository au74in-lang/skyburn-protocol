// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Loot/DriftwakeLootTypes.h"
#include "DriftwakeEconomyCatalog.generated.h"

class UDataTable;
class UWorld;

/**
 * Loot and economy tables. Loads /Game/Data DataTables when imported,
 * otherwise CSV under Content/Data, otherwise built-in version-3-stable defaults.
 */
UCLASS()
class DRIFTWAKE_API UDriftwakeEconomyCatalog : public UObject
{
	GENERATED_BODY()

public:
	void EnsureLoaded();

	const FDriftwakeLootTableRow* FindLootTable(EDriftwakeLootContainerType Type) const;
	const FDriftwakePlotRow* FindPlot(FName PlotId) const;
	const FDriftwakeHomeTierCostRow* FindHomeTierCost(EDriftwakeHomeTier Tier) const;
	const FDriftwakeResearchCostRow* FindResearchCost(EDriftwakeResearchNode Node, int32 Rank) const;
	const FDriftwakeBusinessRow* FindBusiness(EDriftwakeBusinessKind Kind) const;
	const FDriftwakeDefenseCostRow* FindDefenseCost(FName DefenseId, int32 Level) const;
	const FDriftwakeCosmeticRow* FindCosmetic(FName CosmeticId) const;
	const FDriftwakeCasinoPayoutRow* FindCasino(EDriftwakeCasinoGame Game) const;
	const FDriftwakeShipRow* FindShipPrice(EDriftwakeShipId ShipId) const;
	int32 GetItemSellPrice(FName ItemId) const;
	float GetNormalRarityWeight(EDriftwakeRaidRarity Rarity) const;
	float GetRichRarityWeight(EDriftwakeRaidRarity Rarity) const;

	const TArray<FDriftwakeItemRow>& GetItems() const { return Items; }
	const TArray<FDriftwakePlotRow>& GetPlots() const { return Plots; }
	const TArray<FDriftwakeCosmeticRow>& GetCosmetics() const { return Cosmetics; }
	const TArray<FDriftwakeRefineRow>& GetRefineRecipes() const { return RefineRecipes; }
	const TArray<FDriftwakeResearchCostRow>& GetResearchCosts() const { return ResearchCosts; }

	static UDriftwakeEconomyCatalog* Get(const UObject* WorldContext);

private:
	void LoadDefaults();
	void TryLoadTables();
	void TryLoadCsvFiles();
	void RefreshItemCache(const UObject* WorldContext);

	bool LoadLootTablesFromCsv(const FString& Path);
	bool LoadPlotsFromCsv(const FString& Path);
	bool LoadHomeTiersFromCsv(const FString& Path);
	bool LoadResearchFromCsv(const FString& Path);
	bool LoadBusinessFromCsv(const FString& Path);
	bool LoadDefensesFromCsv(const FString& Path);
	bool LoadRefineFromCsv(const FString& Path);
	bool LoadCosmeticsFromCsv(const FString& Path);
	bool LoadCasinoFromCsv(const FString& Path);
	bool LoadItemsFromCsv(const FString& Path);
	bool LoadShipsFromCsv(const FString& Path);
	bool LoadRarityFromCsv(const FString& Path, bool bRich);

	UPROPERTY()
	TArray<FDriftwakeItemRow> Items;

	UPROPERTY()
	TArray<FDriftwakeShipRow> Ships;

	UPROPERTY()
	TArray<FDriftwakeLootTableRow> LootTables;

	UPROPERTY()
	TArray<FDriftwakePlotRow> Plots;

	UPROPERTY()
	TArray<FDriftwakeHomeTierCostRow> HomeTiers;

	UPROPERTY()
	TArray<FDriftwakeResearchCostRow> ResearchCosts;

	UPROPERTY()
	TArray<FDriftwakeBusinessRow> Businesses;

	UPROPERTY()
	TArray<FDriftwakeDefenseCostRow> Defenses;

	UPROPERTY()
	TArray<FDriftwakeRefineRow> RefineRecipes;

	UPROPERTY()
	TArray<FDriftwakeCosmeticRow> Cosmetics;

	UPROPERTY()
	TArray<FDriftwakeCasinoPayoutRow> CasinoPayouts;

	UPROPERTY()
	TArray<FDriftwakeRarityRow> NormalRarity;

	UPROPERTY()
	TArray<FDriftwakeRichRarityRow> RichRarity;

	bool bLoaded = false;
};
