// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Loot/SkyburnProtocolLootTypes.h"
#include "SkyburnProtocolEconomyCatalog.generated.h"

class UDataTable;
class UWorld;

/**
 * Loot and economy tables. Loads /Game/Data DataTables when imported,
 * otherwise CSV under Content/Data, otherwise built-in version-3-stable defaults.
 */
UCLASS()
class SKYBURNPROTOCOL_API USkyburnProtocolEconomyCatalog : public UObject
{
	GENERATED_BODY()

public:
	void EnsureLoaded();

	const FSkyburnProtocolLootTableRow* FindLootTable(ESkyburnProtocolLootContainerType Type) const;
	const FSkyburnProtocolPlotRow* FindPlot(FName PlotId) const;
	const FSkyburnProtocolHomeTierCostRow* FindHomeTierCost(ESkyburnProtocolHomeTier Tier) const;
	const FSkyburnProtocolResearchCostRow* FindResearchCost(ESkyburnProtocolResearchNode Node, int32 Rank) const;
	const FSkyburnProtocolBusinessRow* FindBusiness(ESkyburnProtocolBusinessKind Kind) const;
	const FSkyburnProtocolDefenseCostRow* FindDefenseCost(FName DefenseId, int32 Level) const;
	const FSkyburnProtocolCosmeticRow* FindCosmetic(FName CosmeticId) const;
	const FSkyburnProtocolCasinoPayoutRow* FindCasino(ESkyburnProtocolCasinoGame Game) const;
	const FSkyburnProtocolShipRow* FindShipPrice(ESkyburnProtocolShipId ShipId) const;
	int32 GetItemSellPrice(FName ItemId) const;
	float GetNormalRarityWeight(ESkyburnProtocolRaidRarity Rarity) const;
	float GetRichRarityWeight(ESkyburnProtocolRaidRarity Rarity) const;

	const TArray<FSkyburnProtocolItemRow>& GetItems() const { return Items; }
	const TArray<FSkyburnProtocolPlotRow>& GetPlots() const { return Plots; }
	const TArray<FSkyburnProtocolCosmeticRow>& GetCosmetics() const { return Cosmetics; }
	const TArray<FSkyburnProtocolRefineRow>& GetRefineRecipes() const { return RefineRecipes; }
	const TArray<FSkyburnProtocolResearchCostRow>& GetResearchCosts() const { return ResearchCosts; }

	static USkyburnProtocolEconomyCatalog* Get(const UObject* WorldContext);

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
	TArray<FSkyburnProtocolItemRow> Items;

	UPROPERTY()
	TArray<FSkyburnProtocolShipRow> Ships;

	UPROPERTY()
	TArray<FSkyburnProtocolLootTableRow> LootTables;

	UPROPERTY()
	TArray<FSkyburnProtocolPlotRow> Plots;

	UPROPERTY()
	TArray<FSkyburnProtocolHomeTierCostRow> HomeTiers;

	UPROPERTY()
	TArray<FSkyburnProtocolResearchCostRow> ResearchCosts;

	UPROPERTY()
	TArray<FSkyburnProtocolBusinessRow> Businesses;

	UPROPERTY()
	TArray<FSkyburnProtocolDefenseCostRow> Defenses;

	UPROPERTY()
	TArray<FSkyburnProtocolRefineRow> RefineRecipes;

	UPROPERTY()
	TArray<FSkyburnProtocolCosmeticRow> Cosmetics;

	UPROPERTY()
	TArray<FSkyburnProtocolCasinoPayoutRow> CasinoPayouts;

	UPROPERTY()
	TArray<FSkyburnProtocolRarityRow> NormalRarity;

	UPROPERTY()
	TArray<FSkyburnProtocolRichRarityRow> RichRarity;

	bool bLoaded = false;
};
