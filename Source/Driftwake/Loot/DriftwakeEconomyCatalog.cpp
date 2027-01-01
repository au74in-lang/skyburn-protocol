// Copyright Driftwake. All Rights Reserved.

#include "Loot/DriftwakeEconomyCatalog.h"
#include "Core/DriftwakeDataCatalog.h"
#include "Framework/DriftwakeGameInstance.h"
#include "Driftwake.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace DriftwakeCsv
{
	static void SplitLine(const FString& Line, TArray<FString>& OutCells)
	{
		OutCells.Reset();
		FString Current;
		bool bQuoted = false;
		for (int32 i = 0; i < Line.Len(); ++i)
		{
			const TCHAR C = Line[i];
			if (C == TCHAR('"'))
			{
				bQuoted = !bQuoted;
				continue;
			}
			if (C == TCHAR(',') && !bQuoted)
			{
				OutCells.Add(Current.TrimStartAndEnd());
				Current.Reset();
				continue;
			}
			Current.AppendChar(C);
		}
		OutCells.Add(Current.TrimStartAndEnd());
	}

	static bool ReadRows(const FString& Path, TArray<TArray<FString>>& OutRows)
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *Path))
		{
			return false;
		}

		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines, true);
		if (Lines.Num() < 2)
		{
			return false;
		}

		for (int32 i = 1; i < Lines.Num(); ++i)
		{
			if (Lines[i].TrimStartAndEnd().IsEmpty())
			{
				continue;
			}
			TArray<FString> Cells;
			SplitLine(Lines[i], Cells);
			if (Cells.Num() > 0)
			{
				OutRows.Add(MoveTemp(Cells));
			}
		}
		return OutRows.Num() > 0;
	}

	static FString Cell(const TArray<FString>& Row, int32 Index)
	{
		return Row.IsValidIndex(Index) ? Row[Index] : FString();
	}

	static bool ParseBool(const FString& Value)
	{
		return Value.Equals(TEXT("True"), ESearchCase::IgnoreCase) || Value.Equals(TEXT("1")) || Value.Equals(TEXT("Yes"), ESearchCase::IgnoreCase);
	}

	template <typename TEnum>
	static TEnum ParseEnum(const FString& Value, TEnum Fallback)
	{
		if (const UEnum* Enum = StaticEnum<TEnum>())
		{
			const int64 Found = Enum->GetValueByNameString(Value);
			if (Found != INDEX_NONE)
			{
				return static_cast<TEnum>(Found);
			}
			const FString Prefixed = FString::Printf(TEXT("%s::%s"), *Enum->GetName(), *Value);
			const int64 FoundPrefixed = Enum->GetValueByNameString(Prefixed);
			if (FoundPrefixed != INDEX_NONE)
			{
				return static_cast<TEnum>(FoundPrefixed);
			}
		}
		return Fallback;
	}

	static FString ContentCsv(const TCHAR* FileName)
	{
		return FPaths::ProjectContentDir() / TEXT("Data") / FileName;
	}
}

void UDriftwakeEconomyCatalog::EnsureLoaded()
{
	if (bLoaded)
	{
		return;
	}

	LoadDefaults();
	TryLoadCsvFiles();
	TryLoadTables();
	RefreshItemCache(this);
	bLoaded = true;

	UE_LOG(LogDriftwake, Log, TEXT("Economy catalog loaded: %d items, %d loot tables, %d plots"), Items.Num(), LootTables.Num(), Plots.Num());
}

UDriftwakeEconomyCatalog* UDriftwakeEconomyCatalog::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World && WorldContext)
	{
		World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	}
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	if (!GI)
	{
		return nullptr;
	}

	UDriftwakeEconomyCatalog* Catalog = FindObject<UDriftwakeEconomyCatalog>(GI, TEXT("DriftwakeEconomyCatalog"));
	if (!Catalog)
	{
		Catalog = NewObject<UDriftwakeEconomyCatalog>(GI, TEXT("DriftwakeEconomyCatalog"));
	}
	if (Catalog)
	{
		Catalog->EnsureLoaded();
		Catalog->RefreshItemCache(WorldContext);
	}
	return Catalog;
}

void UDriftwakeEconomyCatalog::LoadDefaults()
{
	Items.Reset();
	Ships.Reset();
	LootTables.Reset();
	Plots.Reset();
	HomeTiers.Reset();
	ResearchCosts.Reset();
	Businesses.Reset();
	Defenses.Reset();
	RefineRecipes.Reset();
	Cosmetics.Reset();
	CasinoPayouts.Reset();
	NormalRarity.Reset();
	RichRarity.Reset();

	auto AddLoot = [this](EDriftwakeLootContainerType Type, bool bRich, float Secret, float Legendary, float Epic, float Rare, float Uncommon, float Common, float Gear, int32 MinRolls, int32 MaxRolls)
	{
		FDriftwakeLootTableRow Row;
		Row.ContainerType = Type;
		Row.bRich = bRich;
		Row.WeightSecret = Secret;
		Row.WeightLegendary = Legendary;
		Row.WeightEpic = Epic;
		Row.WeightRare = Rare;
		Row.WeightUncommon = Uncommon;
		Row.WeightCommon = Common;
		Row.GearChance = Gear;
		Row.MinRolls = MinRolls;
		Row.MaxRolls = MaxRolls;
		LootTables.Add(Row);
	};

	AddLoot(EDriftwakeLootContainerType::Crate, false, 2.f, 18.f, 60.f, 120.f, 260.f, 540.f, 0.34f, 1, 2);
	AddLoot(EDriftwakeLootContainerType::Locker, false, 2.f, 18.f, 60.f, 120.f, 260.f, 540.f, 0.34f, 1, 2);
	AddLoot(EDriftwakeLootContainerType::DisplayCase, true, 3.5f, 28.f, 80.f, 150.f, 280.f, 458.5f, 0.22f, 1, 2);
	AddLoot(EDriftwakeLootContainerType::Vault, true, 3.5f, 28.f, 80.f, 150.f, 280.f, 458.5f, 0.22f, 2, 4);
	AddLoot(EDriftwakeLootContainerType::RaiderDrop, false, 2.f, 18.f, 60.f, 120.f, 260.f, 540.f, 0.34f, 1, 2);
	AddLoot(EDriftwakeLootContainerType::DeathBag, false, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0, 0);

	auto AddPlot = [this](const TCHAR* Id, const TCHAR* Name, const TCHAR* Size, int32 Price, const TCHAR* Risk, bool bBusiness)
	{
		FDriftwakePlotRow Row;
		Row.PlotId = FName(Id);
		Row.DisplayName = FText::FromString(Name);
		Row.Size = FName(Size);
		Row.Price = Price;
		Row.RaidRisk = FName(Risk);
		Row.bBusiness = bBusiness;
		Plots.Add(Row);
	};
	AddPlot(TEXT("plot-local-1"), TEXT("Amber Meadow"), TEXT("Medium"), 90, TEXT("Low"), true);
	AddPlot(TEXT("plot-shore"), TEXT("Glass Shore"), TEXT("Small"), 75, TEXT("Medium"), false);
	AddPlot(TEXT("plot-ridge"), TEXT("Wind Ridge"), TEXT("Large"), 125, TEXT("High"), false);
	AddPlot(TEXT("plot-cross"), TEXT("Crosswind Flat"), TEXT("Medium"), 110, TEXT("Medium"), true);
	AddPlot(TEXT("plot-cove"), TEXT("Quiet Cove"), TEXT("Small"), 80, TEXT("Low"), false);

	auto AddHome = [this](EDriftwakeHomeTier Tier, int32 Cost, bool bOrbital)
	{
		FDriftwakeHomeTierCostRow Row;
		Row.Tier = Tier;
		Row.Cost = Cost;
		Row.bAddsOrbitalStation = bOrbital;
		HomeTiers.Add(Row);
	};
	AddHome(EDriftwakeHomeTier::T1, 90, false);
	AddHome(EDriftwakeHomeTier::T2, 170, false);
	AddHome(EDriftwakeHomeTier::T3, 280, true);
	AddHome(EDriftwakeHomeTier::T4, 420, true);

	auto AddResearch = [this](EDriftwakeResearchNode Node, int32 Rank, int32 Scrip, const TCHAR* Material, int32 Qty)
	{
		FDriftwakeResearchCostRow Row;
		Row.Node = Node;
		Row.Rank = Rank;
		Row.ScripCost = Scrip;
		Row.MaterialId = FName(Material);
		Row.MaterialQty = Qty;
		ResearchCosts.Add(Row);
	};
	AddResearch(EDriftwakeResearchNode::Guns, 1, 35, TEXT("scrap"), 1);
	AddResearch(EDriftwakeResearchNode::Guns, 2, 80, TEXT("coolant"), 1);
	AddResearch(EDriftwakeResearchNode::Guns, 3, 150, TEXT("azure"), 1);
	AddResearch(EDriftwakeResearchNode::Guns, 4, 260, TEXT("relic"), 1);
	AddResearch(EDriftwakeResearchNode::Armor, 1, 35, TEXT("scrap"), 1);
	AddResearch(EDriftwakeResearchNode::Armor, 2, 85, TEXT("plating"), 2);
	AddResearch(EDriftwakeResearchNode::Armor, 3, 155, TEXT("glyph"), 1);
	AddResearch(EDriftwakeResearchNode::Armor, 4, 270, TEXT("relic"), 1);
	AddResearch(EDriftwakeResearchNode::ShipWeapons, 1, 50, TEXT("scrap"), 2);
	AddResearch(EDriftwakeResearchNode::ShipWeapons, 2, 110, TEXT("plating"), 2);
	AddResearch(EDriftwakeResearchNode::ShipWeapons, 3, 190, TEXT("azure"), 1);
	AddResearch(EDriftwakeResearchNode::ShipWeapons, 4, 310, TEXT("relic"), 1);
	AddResearch(EDriftwakeResearchNode::Shields, 1, 50, TEXT("coolant"), 1);
	AddResearch(EDriftwakeResearchNode::Shields, 2, 115, TEXT("coolant"), 2);
	AddResearch(EDriftwakeResearchNode::Shields, 3, 195, TEXT("glyph"), 1);
	AddResearch(EDriftwakeResearchNode::Shields, 4, 320, TEXT("relic"), 1);
	AddResearch(EDriftwakeResearchNode::Engines, 1, 45, TEXT("scrap"), 2);
	AddResearch(EDriftwakeResearchNode::Engines, 2, 105, TEXT("coolant"), 1);
	AddResearch(EDriftwakeResearchNode::Engines, 3, 185, TEXT("azure"), 1);
	AddResearch(EDriftwakeResearchNode::Engines, 4, 300, TEXT("relic"), 1);
	AddResearch(EDriftwakeResearchNode::Cargo, 1, 40, TEXT("scrap"), 1);
	AddResearch(EDriftwakeResearchNode::Cargo, 2, 95, TEXT("plating"), 1);
	AddResearch(EDriftwakeResearchNode::Cargo, 3, 170, TEXT("glyph"), 1);
	AddResearch(EDriftwakeResearchNode::Cargo, 4, 280, TEXT("relic"), 1);
	AddResearch(EDriftwakeResearchNode::Defenses, 1, 40, TEXT("scrap"), 2);
	AddResearch(EDriftwakeResearchNode::Defenses, 2, 100, TEXT("plating"), 2);
	AddResearch(EDriftwakeResearchNode::Defenses, 3, 180, TEXT("coil"), 1);
	AddResearch(EDriftwakeResearchNode::Defenses, 4, 290, TEXT("relic"), 1);
	AddResearch(EDriftwakeResearchNode::Business, 1, 45, TEXT("scrap"), 1);
	AddResearch(EDriftwakeResearchNode::Business, 2, 110, TEXT("wafer"), 1);
	AddResearch(EDriftwakeResearchNode::Business, 3, 190, TEXT("cipher"), 1);
	AddResearch(EDriftwakeResearchNode::Business, 4, 300, TEXT("relic"), 1);

	auto AddBusiness = [this](EDriftwakeBusinessKind Kind, int32 Build, float R1, float R2, float R3, float R4)
	{
		FDriftwakeBusinessRow Row;
		Row.Kind = Kind;
		Row.BuildCost = Build;
		Row.IncomeRank1 = R1;
		Row.IncomeRank2 = R2;
		Row.IncomeRank3 = R3;
		Row.IncomeRank4 = R4;
		Row.PendingCap = 180.f;
		Row.OfflineCatchupSeconds = 600.f;
		Businesses.Add(Row);
	};
	AddBusiness(EDriftwakeBusinessKind::Shipping, 60, 0.28f, 0.48f, 0.74f, 1.10f);
	AddBusiness(EDriftwakeBusinessKind::Refinery, 70, 0.10f, 0.18f, 0.28f, 0.42f);
	AddBusiness(EDriftwakeBusinessKind::YardShop, 65, 0.18f, 0.32f, 0.50f, 0.76f);

	auto AddDefense = [this](const TCHAR* Id, int32 Level, int32 MaxLevel, int32 Cost)
	{
		FDriftwakeDefenseCostRow Row;
		Row.DefenseId = FName(Id);
		Row.Level = Level;
		Row.MaxLevel = MaxLevel;
		Row.Cost = Cost;
		Defenses.Add(Row);
	};
	AddDefense(TEXT("walls"), 1, 3, 70);
	AddDefense(TEXT("walls"), 2, 3, 100);
	AddDefense(TEXT("walls"), 3, 3, 130);
	AddDefense(TEXT("locks"), 1, 3, 65);
	AddDefense(TEXT("locks"), 2, 3, 95);
	AddDefense(TEXT("locks"), 3, 3, 125);
	AddDefense(TEXT("turrets"), 1, 2, 100);
	AddDefense(TEXT("turrets"), 2, 2, 130);

	auto AddRefine = [this](const TCHAR* A, int32 AQty, const TCHAR* B, int32 BQty, const TCHAR* Out, int32 Value)
	{
		FDriftwakeRefineRow Row;
		Row.InputA = FName(A);
		Row.InputAQty = AQty;
		Row.InputB = B && B[0] ? FName(B) : NAME_None;
		Row.InputBQty = BQty;
		Row.OutputId = FName(Out);
		Row.OutputValue = Value;
		RefineRecipes.Add(Row);
	};
	AddRefine(TEXT("scrap"), 2, TEXT(""), 0, TEXT("alloy"), 58);
	AddRefine(TEXT("plating"), 1, TEXT("coolant"), 1, TEXT("seal"), 96);
	AddRefine(TEXT("coil"), 1, TEXT(""), 0, TEXT("core"), 150);

	auto AddCosmetic = [this](const TCHAR* Id, const TCHAR* Name, const TCHAR* Slot, int32 Price, bool bSecret)
	{
		FDriftwakeCosmeticRow Row;
		Row.CosmeticId = FName(Id);
		Row.DisplayName = FText::FromString(Name);
		Row.Slot = FName(Slot);
		Row.Price = Price;
		Row.bSecretUnlock = bSecret;
		Cosmetics.Add(Row);
	};
	AddCosmetic(TEXT("frame-male"), TEXT("Male frame"), TEXT("Frame"), 0, false);
	AddCosmetic(TEXT("frame-female"), TEXT("Female frame"), TEXT("Frame"), 0, false);
	AddCosmetic(TEXT("helmet-stock"), TEXT("Stock helmet"), TEXT("Helmet"), 0, false);
	AddCosmetic(TEXT("helmet-dusk"), TEXT("Dusk helmet"), TEXT("Helmet"), 45, false);
	AddCosmetic(TEXT("suit-a"), TEXT("Suit A"), TEXT("Suit"), 40, false);
	AddCosmetic(TEXT("suit-b"), TEXT("Suit B"), TEXT("Suit"), 40, false);
	AddCosmetic(TEXT("suit-c"), TEXT("Suit C"), TEXT("Suit"), 55, false);
	AddCosmetic(TEXT("suit-d"), TEXT("Suit D"), TEXT("Suit"), 70, false);
	AddCosmetic(TEXT("scarf"), TEXT("Scarf"), TEXT("Scarf"), 35, false);
	AddCosmetic(TEXT("visor"), TEXT("Visor"), TEXT("Visor"), 50, false);
	AddCosmetic(TEXT("skin-ion"), TEXT("Ion"), TEXT("ShipSkin"), 0, false);
	AddCosmetic(TEXT("skin-ember"), TEXT("Ember"), TEXT("ShipSkin"), 45, false);
	AddCosmetic(TEXT("skin-bloom"), TEXT("Bloom"), TEXT("ShipSkin"), 45, false);
	AddCosmetic(TEXT("skin-moss"), TEXT("Moss"), TEXT("ShipSkin"), 60, false);
	AddCosmetic(TEXT("skin-frost"), TEXT("Frost"), TEXT("ShipSkin"), 60, false);
	AddCosmetic(TEXT("skin-nightwake"), TEXT("Nightwake"), TEXT("ShipSkin"), 90, false);
	AddCosmetic(TEXT("secret-voidheart"), TEXT("Voidheart cosmetic"), TEXT("Secret"), 0, true);
	AddCosmetic(TEXT("secret-prismseed"), TEXT("Prism seed cosmetic"), TEXT("Secret"), 0, true);
	AddCosmetic(TEXT("secret-echomask"), TEXT("Echo mask cosmetic"), TEXT("Secret"), 0, true);

	auto AddCasino = [this](EDriftwakeCasinoGame Game, float Primary, float Secondary, float Tertiary, float Special)
	{
		FDriftwakeCasinoPayoutRow Row;
		Row.Game = Game;
		Row.BetLow = 10;
		Row.BetHigh = 25;
		Row.PrimaryPayout = Primary;
		Row.SecondaryPayout = Secondary;
		Row.TertiaryPayout = Tertiary;
		Row.SpecialPayout = Special;
		CasinoPayouts.Add(Row);
	};
	AddCasino(EDriftwakeCasinoGame::Roulette, 2.f, 14.f, 0.f, 0.f);
	AddCasino(EDriftwakeCasinoGame::Slots, 8.f, 16.f, 1.5f, 0.f);
	AddCasino(EDriftwakeCasinoGame::Blackjack, 2.f, 2.5f, 1.f, 0.f);
	AddCasino(EDriftwakeCasinoGame::Dice, 2.f, 4.f, 0.f, 0.f);

	auto AddRarity = [this](EDriftwakeRaidRarity Rarity, float Normal, float Rich)
	{
		FDriftwakeRarityRow NormalRow;
		NormalRow.RaidRarity = Rarity;
		NormalRow.DropWeight = Normal;
		NormalRarity.Add(NormalRow);

		FDriftwakeRichRarityRow RichRow;
		RichRow.RaidRarity = Rarity;
		RichRow.DropWeight = Rich;
		RichRarity.Add(RichRow);
	};
	AddRarity(EDriftwakeRaidRarity::Common, 540.f, 458.5f);
	AddRarity(EDriftwakeRaidRarity::Uncommon, 260.f, 280.f);
	AddRarity(EDriftwakeRaidRarity::Rare, 120.f, 150.f);
	AddRarity(EDriftwakeRaidRarity::Epic, 60.f, 80.f);
	AddRarity(EDriftwakeRaidRarity::Legendary, 18.f, 28.f);
	AddRarity(EDriftwakeRaidRarity::Secret, 2.f, 3.5f);
}

void UDriftwakeEconomyCatalog::RefreshItemCache(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		World = GetWorld();
	}
	if (!World && GEngine)
	{
		World = GEngine->GetWorldFromContextObject(WorldContext ? WorldContext : this, EGetWorldErrorMode::ReturnNull);
	}
	if (!World)
	{
		return;
	}
	if (UDriftwakeGameInstance* GI = World->GetGameInstance<UDriftwakeGameInstance>())
	{
		if (UDriftwakeDataCatalog* Shared = GI->GetCatalog())
		{
			if (Items.Num() == 0 && Shared->GetItems().Num() > 0)
			{
				Items = Shared->GetItems();
			}
			if (Ships.Num() == 0 && Shared->GetShips().Num() > 0)
			{
				Ships = Shared->GetShips();
			}
		}
	}
}

void UDriftwakeEconomyCatalog::TryLoadTables()
{
	if (UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_LootTables.DT_LootTables")))
	{
		TArray<FDriftwakeLootTableRow*> Rows;
		Table->GetAllRows<FDriftwakeLootTableRow>(TEXT("LootTables"), Rows);
		if (Rows.Num() > 0)
		{
			LootTables.Reset();
			for (FDriftwakeLootTableRow* Row : Rows)
			{
				if (Row) { LootTables.Add(*Row); }
			}
		}
	}
	if (UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_HomesteadPlots.DT_HomesteadPlots")))
	{
		TArray<FDriftwakePlotRow*> Rows;
		Table->GetAllRows<FDriftwakePlotRow>(TEXT("Plots"), Rows);
		if (Rows.Num() > 0)
		{
			Plots.Reset();
			for (FDriftwakePlotRow* Row : Rows)
			{
				if (Row) { Plots.Add(*Row); }
			}
		}
	}
	if (UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_HomeTiers.DT_HomeTiers")))
	{
		TArray<FDriftwakeHomeTierCostRow*> Rows;
		Table->GetAllRows<FDriftwakeHomeTierCostRow>(TEXT("HomeTiers"), Rows);
		if (Rows.Num() > 0)
		{
			HomeTiers.Reset();
			for (FDriftwakeHomeTierCostRow* Row : Rows)
			{
				if (Row) { HomeTiers.Add(*Row); }
			}
		}
	}
	if (UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Research.DT_Research")))
	{
		TArray<FDriftwakeResearchCostRow*> Rows;
		Table->GetAllRows<FDriftwakeResearchCostRow>(TEXT("Research"), Rows);
		if (Rows.Num() > 0)
		{
			ResearchCosts.Reset();
			for (FDriftwakeResearchCostRow* Row : Rows)
			{
				if (Row) { ResearchCosts.Add(*Row); }
			}
		}
	}
	if (UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Business.DT_Business")))
	{
		TArray<FDriftwakeBusinessRow*> Rows;
		Table->GetAllRows<FDriftwakeBusinessRow>(TEXT("Business"), Rows);
		if (Rows.Num() > 0)
		{
			Businesses.Reset();
			for (FDriftwakeBusinessRow* Row : Rows)
			{
				if (Row) { Businesses.Add(*Row); }
			}
		}
	}
	if (UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Casino.DT_Casino")))
	{
		TArray<FDriftwakeCasinoPayoutRow*> Rows;
		Table->GetAllRows<FDriftwakeCasinoPayoutRow>(TEXT("Casino"), Rows);
		if (Rows.Num() > 0)
		{
			CasinoPayouts.Reset();
			for (FDriftwakeCasinoPayoutRow* Row : Rows)
			{
				if (Row) { CasinoPayouts.Add(*Row); }
			}
		}
	}
	if (UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Cosmetics.DT_Cosmetics")))
	{
		TArray<FDriftwakeCosmeticRow*> Rows;
		Table->GetAllRows<FDriftwakeCosmeticRow>(TEXT("Cosmetics"), Rows);
		if (Rows.Num() > 0)
		{
			Cosmetics.Reset();
			for (FDriftwakeCosmeticRow* Row : Rows)
			{
				if (Row) { Cosmetics.Add(*Row); }
			}
		}
	}
	if (UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Items.DT_Items")))
	{
		TArray<FDriftwakeItemRow*> Rows;
		Table->GetAllRows<FDriftwakeItemRow>(TEXT("Items"), Rows);
		if (Rows.Num() > 0)
		{
			Items.Reset();
			for (FDriftwakeItemRow* Row : Rows)
			{
				if (Row) { Items.Add(*Row); }
			}
		}
	}
	if (UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Ships.DT_Ships")))
	{
		TArray<FDriftwakeShipRow*> Rows;
		Table->GetAllRows<FDriftwakeShipRow>(TEXT("Ships"), Rows);
		if (Rows.Num() > 0)
		{
			Ships.Reset();
			for (FDriftwakeShipRow* Row : Rows)
			{
				if (Row) { Ships.Add(*Row); }
			}
		}
	}
}

void UDriftwakeEconomyCatalog::TryLoadCsvFiles()
{
	LoadLootTablesFromCsv(DriftwakeCsv::ContentCsv(TEXT("DT_LootTables.csv")));
	LoadPlotsFromCsv(DriftwakeCsv::ContentCsv(TEXT("DT_HomesteadPlots.csv")));
	LoadHomeTiersFromCsv(DriftwakeCsv::ContentCsv(TEXT("DT_HomeTiers.csv")));
	LoadResearchFromCsv(DriftwakeCsv::ContentCsv(TEXT("DT_Research.csv")));
	LoadBusinessFromCsv(DriftwakeCsv::ContentCsv(TEXT("DT_Business.csv")));
	LoadDefensesFromCsv(DriftwakeCsv::ContentCsv(TEXT("DT_Defenses.csv")));
	LoadRefineFromCsv(DriftwakeCsv::ContentCsv(TEXT("DT_Refine.csv")));
	LoadCosmeticsFromCsv(DriftwakeCsv::ContentCsv(TEXT("DT_Cosmetics.csv")));
	LoadCasinoFromCsv(DriftwakeCsv::ContentCsv(TEXT("DT_Casino.csv")));
	LoadItemsFromCsv(DriftwakeCsv::ContentCsv(TEXT("DT_Items.csv")));
	LoadShipsFromCsv(DriftwakeCsv::ContentCsv(TEXT("DT_Ships.csv")));
	LoadRarityFromCsv(DriftwakeCsv::ContentCsv(TEXT("DT_Rarity.csv")), false);
	LoadRarityFromCsv(DriftwakeCsv::ContentCsv(TEXT("DT_RarityRich.csv")), true);
}

bool UDriftwakeEconomyCatalog::LoadLootTablesFromCsv(const FString& Path)
{
	TArray<TArray<FString>> Rows;
	if (!DriftwakeCsv::ReadRows(Path, Rows))
	{
		return false;
	}
	LootTables.Reset();
	for (const TArray<FString>& Cells : Rows)
	{
		FDriftwakeLootTableRow Row;
		Row.ContainerType = DriftwakeCsv::ParseEnum(DriftwakeCsv::Cell(Cells, 1), EDriftwakeLootContainerType::Crate);
		Row.bRich = DriftwakeCsv::ParseBool(DriftwakeCsv::Cell(Cells, 2));
		Row.WeightSecret = FCString::Atof(*DriftwakeCsv::Cell(Cells, 3));
		Row.WeightLegendary = FCString::Atof(*DriftwakeCsv::Cell(Cells, 4));
		Row.WeightEpic = FCString::Atof(*DriftwakeCsv::Cell(Cells, 5));
		Row.WeightRare = FCString::Atof(*DriftwakeCsv::Cell(Cells, 6));
		Row.WeightUncommon = FCString::Atof(*DriftwakeCsv::Cell(Cells, 7));
		Row.WeightCommon = FCString::Atof(*DriftwakeCsv::Cell(Cells, 8));
		Row.GearChance = FCString::Atof(*DriftwakeCsv::Cell(Cells, 9));
		Row.MinRolls = FCString::Atoi(*DriftwakeCsv::Cell(Cells, 10));
		Row.MaxRolls = FCString::Atoi(*DriftwakeCsv::Cell(Cells, 11));
		LootTables.Add(Row);
	}
	return LootTables.Num() > 0;
}

bool UDriftwakeEconomyCatalog::LoadPlotsFromCsv(const FString& Path)
{
	TArray<TArray<FString>> Rows;
	if (!DriftwakeCsv::ReadRows(Path, Rows))
	{
		return false;
	}
	Plots.Reset();
	for (const TArray<FString>& Cells : Rows)
	{
		FDriftwakePlotRow Row;
		Row.PlotId = FName(*DriftwakeCsv::Cell(Cells, 0));
		Row.DisplayName = FText::FromString(DriftwakeCsv::Cell(Cells, 1));
		Row.Size = FName(*DriftwakeCsv::Cell(Cells, 2));
		Row.Price = FCString::Atoi(*DriftwakeCsv::Cell(Cells, 3));
		Row.RaidRisk = FName(*DriftwakeCsv::Cell(Cells, 4));
		Row.bBusiness = DriftwakeCsv::ParseBool(DriftwakeCsv::Cell(Cells, 5));
		Plots.Add(Row);
	}
	return Plots.Num() > 0;
}

bool UDriftwakeEconomyCatalog::LoadHomeTiersFromCsv(const FString& Path)
{
	TArray<TArray<FString>> Rows;
	if (!DriftwakeCsv::ReadRows(Path, Rows))
	{
		return false;
	}
	HomeTiers.Reset();
	for (const TArray<FString>& Cells : Rows)
	{
		FDriftwakeHomeTierCostRow Row;
		Row.Tier = DriftwakeCsv::ParseEnum(DriftwakeCsv::Cell(Cells, 1), EDriftwakeHomeTier::T1);
		Row.Cost = FCString::Atoi(*DriftwakeCsv::Cell(Cells, 2));
		Row.bAddsOrbitalStation = DriftwakeCsv::ParseBool(DriftwakeCsv::Cell(Cells, 3));
		HomeTiers.Add(Row);
	}
	return HomeTiers.Num() > 0;
}

bool UDriftwakeEconomyCatalog::LoadResearchFromCsv(const FString& Path)
{
	TArray<TArray<FString>> Rows;
	if (!DriftwakeCsv::ReadRows(Path, Rows))
	{
		return false;
	}
	ResearchCosts.Reset();
	for (const TArray<FString>& Cells : Rows)
	{
		FDriftwakeResearchCostRow Row;
		Row.Node = DriftwakeCsv::ParseEnum(DriftwakeCsv::Cell(Cells, 1), EDriftwakeResearchNode::Guns);
		Row.Rank = FCString::Atoi(*DriftwakeCsv::Cell(Cells, 2));
		Row.ScripCost = FCString::Atoi(*DriftwakeCsv::Cell(Cells, 3));
		Row.MaterialId = FName(*DriftwakeCsv::Cell(Cells, 4));
		Row.MaterialQty = FCString::Atoi(*DriftwakeCsv::Cell(Cells, 5));
		ResearchCosts.Add(Row);
	}
	return ResearchCosts.Num() > 0;
}

bool UDriftwakeEconomyCatalog::LoadBusinessFromCsv(const FString& Path)
{
	TArray<TArray<FString>> Rows;
	if (!DriftwakeCsv::ReadRows(Path, Rows))
	{
		return false;
	}
	Businesses.Reset();
	for (const TArray<FString>& Cells : Rows)
	{
		FDriftwakeBusinessRow Row;
		Row.Kind = DriftwakeCsv::ParseEnum(DriftwakeCsv::Cell(Cells, 1), EDriftwakeBusinessKind::Shipping);
		Row.BuildCost = FCString::Atoi(*DriftwakeCsv::Cell(Cells, 2));
		Row.IncomeRank1 = FCString::Atof(*DriftwakeCsv::Cell(Cells, 3));
		Row.IncomeRank2 = FCString::Atof(*DriftwakeCsv::Cell(Cells, 4));
		Row.IncomeRank3 = FCString::Atof(*DriftwakeCsv::Cell(Cells, 5));
		Row.IncomeRank4 = FCString::Atof(*DriftwakeCsv::Cell(Cells, 6));
		Row.PendingCap = FCString::Atof(*DriftwakeCsv::Cell(Cells, 7));
		Row.OfflineCatchupSeconds = FCString::Atof(*DriftwakeCsv::Cell(Cells, 8));
		Businesses.Add(Row);
	}
	return Businesses.Num() > 0;
}

bool UDriftwakeEconomyCatalog::LoadDefensesFromCsv(const FString& Path)
{
	TArray<TArray<FString>> Rows;
	if (!DriftwakeCsv::ReadRows(Path, Rows))
	{
		return false;
	}
	Defenses.Reset();
	for (const TArray<FString>& Cells : Rows)
	{
		FDriftwakeDefenseCostRow Row;
		Row.DefenseId = FName(*DriftwakeCsv::Cell(Cells, 1));
		Row.Level = FCString::Atoi(*DriftwakeCsv::Cell(Cells, 2));
		Row.MaxLevel = FCString::Atoi(*DriftwakeCsv::Cell(Cells, 3));
		Row.Cost = FCString::Atoi(*DriftwakeCsv::Cell(Cells, 4));
		Defenses.Add(Row);
	}
	return Defenses.Num() > 0;
}

bool UDriftwakeEconomyCatalog::LoadRefineFromCsv(const FString& Path)
{
	TArray<TArray<FString>> Rows;
	if (!DriftwakeCsv::ReadRows(Path, Rows))
	{
		return false;
	}
	RefineRecipes.Reset();
	for (const TArray<FString>& Cells : Rows)
	{
		FDriftwakeRefineRow Row;
		Row.InputA = FName(*DriftwakeCsv::Cell(Cells, 1));
		Row.InputAQty = FCString::Atoi(*DriftwakeCsv::Cell(Cells, 2));
		const FString InputB = DriftwakeCsv::Cell(Cells, 3);
		Row.InputB = InputB.IsEmpty() ? NAME_None : FName(*InputB);
		Row.InputBQty = FCString::Atoi(*DriftwakeCsv::Cell(Cells, 4));
		Row.OutputId = FName(*DriftwakeCsv::Cell(Cells, 5));
		Row.OutputValue = FCString::Atoi(*DriftwakeCsv::Cell(Cells, 6));
		RefineRecipes.Add(Row);
	}
	return RefineRecipes.Num() > 0;
}

bool UDriftwakeEconomyCatalog::LoadCosmeticsFromCsv(const FString& Path)
{
	TArray<TArray<FString>> Rows;
	if (!DriftwakeCsv::ReadRows(Path, Rows))
	{
		return false;
	}
	Cosmetics.Reset();
	for (const TArray<FString>& Cells : Rows)
	{
		FDriftwakeCosmeticRow Row;
		Row.CosmeticId = FName(*DriftwakeCsv::Cell(Cells, 1));
		Row.DisplayName = FText::FromString(DriftwakeCsv::Cell(Cells, 2));
		Row.Slot = FName(*DriftwakeCsv::Cell(Cells, 3));
		Row.Price = FCString::Atoi(*DriftwakeCsv::Cell(Cells, 4));
		Row.bSecretUnlock = DriftwakeCsv::ParseBool(DriftwakeCsv::Cell(Cells, 5));
		Cosmetics.Add(Row);
	}
	return Cosmetics.Num() > 0;
}

bool UDriftwakeEconomyCatalog::LoadCasinoFromCsv(const FString& Path)
{
	TArray<TArray<FString>> Rows;
	if (!DriftwakeCsv::ReadRows(Path, Rows))
	{
		return false;
	}
	CasinoPayouts.Reset();
	for (const TArray<FString>& Cells : Rows)
	{
		FDriftwakeCasinoPayoutRow Row;
		Row.Game = DriftwakeCsv::ParseEnum(DriftwakeCsv::Cell(Cells, 1), EDriftwakeCasinoGame::Roulette);
		Row.BetLow = FCString::Atoi(*DriftwakeCsv::Cell(Cells, 2));
		Row.BetHigh = FCString::Atoi(*DriftwakeCsv::Cell(Cells, 3));
		Row.PrimaryPayout = FCString::Atof(*DriftwakeCsv::Cell(Cells, 4));
		Row.SecondaryPayout = FCString::Atof(*DriftwakeCsv::Cell(Cells, 5));
		Row.TertiaryPayout = FCString::Atof(*DriftwakeCsv::Cell(Cells, 6));
		Row.SpecialPayout = FCString::Atof(*DriftwakeCsv::Cell(Cells, 7));
		CasinoPayouts.Add(Row);
	}
	return CasinoPayouts.Num() > 0;
}

bool UDriftwakeEconomyCatalog::LoadItemsFromCsv(const FString& Path)
{
	TArray<TArray<FString>> Rows;
	if (!DriftwakeCsv::ReadRows(Path, Rows))
	{
		return false;
	}
	Items.Reset();
	for (const TArray<FString>& Cells : Rows)
	{
		FDriftwakeItemRow Row;
		Row.ItemId = FName(*DriftwakeCsv::Cell(Cells, 1));
		Row.DisplayName = FText::FromString(DriftwakeCsv::Cell(Cells, 2));
		Row.Category = DriftwakeCsv::ParseEnum(DriftwakeCsv::Cell(Cells, 3), EDriftwakeItemCategory::Material);
		Row.DefaultRaidRarity = DriftwakeCsv::ParseEnum(DriftwakeCsv::Cell(Cells, 4), EDriftwakeRaidRarity::Common);
		Row.ProgressionTier = DriftwakeCsv::ParseEnum(DriftwakeCsv::Cell(Cells, 5), EDriftwakeProgressionTier::Common);
		Row.MaxStack = FCString::Atoi(*DriftwakeCsv::Cell(Cells, 6));
		Row.VendorValue = FCString::Atoi(*DriftwakeCsv::Cell(Cells, 7));
		Row.Damage = FCString::Atof(*DriftwakeCsv::Cell(Cells, 8));
		Row.ShieldBars = FCString::Atoi(*DriftwakeCsv::Cell(Cells, 9));
		Row.bRaidLoot = DriftwakeCsv::ParseBool(DriftwakeCsv::Cell(Cells, 10));
		Row.MagazineSize = FCString::Atoi(*DriftwakeCsv::Cell(Cells, 11));
		Row.ArmorTier = FCString::Atoi(*DriftwakeCsv::Cell(Cells, 12));
		Items.Add(Row);
	}
	return Items.Num() > 0;
}

bool UDriftwakeEconomyCatalog::LoadShipsFromCsv(const FString& Path)
{
	TArray<TArray<FString>> Rows;
	if (!DriftwakeCsv::ReadRows(Path, Rows))
	{
		return false;
	}
	Ships.Reset();
	for (const TArray<FString>& Cells : Rows)
	{
		FDriftwakeShipRow Row;
		Row.ShipId = DriftwakeCsv::ParseEnum(DriftwakeCsv::Cell(Cells, 1), EDriftwakeShipId::LoanSkiff);
		Row.DisplayName = FText::FromString(DriftwakeCsv::Cell(Cells, 2));
		Row.Tier = DriftwakeCsv::ParseEnum(DriftwakeCsv::Cell(Cells, 3), EDriftwakeProgressionTier::Common);
		Row.MaxSpeed = FCString::Atof(*DriftwakeCsv::Cell(Cells, 4));
		Row.Acceleration = FCString::Atof(*DriftwakeCsv::Cell(Cells, 5));
		Row.Handling = FCString::Atof(*DriftwakeCsv::Cell(Cells, 6));
		Row.Hull = FCString::Atof(*DriftwakeCsv::Cell(Cells, 7));
		Row.CargoSlots = FCString::Atoi(*DriftwakeCsv::Cell(Cells, 8));
		Row.bHasWeapons = DriftwakeCsv::ParseBool(DriftwakeCsv::Cell(Cells, 9));
		Row.WeaponDamage = FCString::Atof(*DriftwakeCsv::Cell(Cells, 10));
		Row.EngineStartupSeconds = FCString::Atof(*DriftwakeCsv::Cell(Cells, 11));
		Row.Price = FCString::Atoi(*DriftwakeCsv::Cell(Cells, 12));
		Row.Shield = FCString::Atof(*DriftwakeCsv::Cell(Cells, 13));
		Row.BoostSpeed = FCString::Atof(*DriftwakeCsv::Cell(Cells, 14));
		Ships.Add(Row);
	}
	return Ships.Num() > 0;
}

bool UDriftwakeEconomyCatalog::LoadRarityFromCsv(const FString& Path, bool bRich)
{
	TArray<TArray<FString>> Rows;
	if (!DriftwakeCsv::ReadRows(Path, Rows))
	{
		return false;
	}
	if (bRich)
	{
		RichRarity.Reset();
		for (const TArray<FString>& Cells : Rows)
		{
			FDriftwakeRichRarityRow Row;
			Row.RaidRarity = DriftwakeCsv::ParseEnum(DriftwakeCsv::Cell(Cells, 1), EDriftwakeRaidRarity::Common);
			Row.DropWeight = FCString::Atof(*DriftwakeCsv::Cell(Cells, 2));
			RichRarity.Add(Row);
		}
		return RichRarity.Num() > 0;
	}

	NormalRarity.Reset();
	for (const TArray<FString>& Cells : Rows)
	{
		FDriftwakeRarityRow Row;
		Row.RaidRarity = DriftwakeCsv::ParseEnum(DriftwakeCsv::Cell(Cells, 1), EDriftwakeRaidRarity::Common);
		Row.DisplayName = FText::FromString(DriftwakeCsv::Cell(Cells, 2));
		Row.DropWeight = FCString::Atof(*DriftwakeCsv::Cell(Cells, 4));
		NormalRarity.Add(Row);
	}
	return NormalRarity.Num() > 0;
}

const FDriftwakeLootTableRow* UDriftwakeEconomyCatalog::FindLootTable(EDriftwakeLootContainerType Type) const
{
	return LootTables.FindByPredicate([Type](const FDriftwakeLootTableRow& Row) { return Row.ContainerType == Type; });
}

const FDriftwakePlotRow* UDriftwakeEconomyCatalog::FindPlot(FName PlotId) const
{
	return Plots.FindByPredicate([PlotId](const FDriftwakePlotRow& Row) { return Row.PlotId == PlotId; });
}

const FDriftwakeHomeTierCostRow* UDriftwakeEconomyCatalog::FindHomeTierCost(EDriftwakeHomeTier Tier) const
{
	return HomeTiers.FindByPredicate([Tier](const FDriftwakeHomeTierCostRow& Row) { return Row.Tier == Tier; });
}

const FDriftwakeResearchCostRow* UDriftwakeEconomyCatalog::FindResearchCost(EDriftwakeResearchNode Node, int32 Rank) const
{
	return ResearchCosts.FindByPredicate([Node, Rank](const FDriftwakeResearchCostRow& Row) { return Row.Node == Node && Row.Rank == Rank; });
}

const FDriftwakeBusinessRow* UDriftwakeEconomyCatalog::FindBusiness(EDriftwakeBusinessKind Kind) const
{
	return Businesses.FindByPredicate([Kind](const FDriftwakeBusinessRow& Row) { return Row.Kind == Kind; });
}

const FDriftwakeDefenseCostRow* UDriftwakeEconomyCatalog::FindDefenseCost(FName DefenseId, int32 Level) const
{
	return Defenses.FindByPredicate([DefenseId, Level](const FDriftwakeDefenseCostRow& Row) { return Row.DefenseId == DefenseId && Row.Level == Level; });
}

const FDriftwakeCosmeticRow* UDriftwakeEconomyCatalog::FindCosmetic(FName CosmeticId) const
{
	return Cosmetics.FindByPredicate([CosmeticId](const FDriftwakeCosmeticRow& Row) { return Row.CosmeticId == CosmeticId; });
}

const FDriftwakeCasinoPayoutRow* UDriftwakeEconomyCatalog::FindCasino(EDriftwakeCasinoGame Game) const
{
	return CasinoPayouts.FindByPredicate([Game](const FDriftwakeCasinoPayoutRow& Row) { return Row.Game == Game; });
}

const FDriftwakeShipRow* UDriftwakeEconomyCatalog::FindShipPrice(EDriftwakeShipId ShipId) const
{
	return Ships.FindByPredicate([ShipId](const FDriftwakeShipRow& Row) { return Row.ShipId == ShipId; });
}

int32 UDriftwakeEconomyCatalog::GetItemSellPrice(FName ItemId) const
{
	if (const FDriftwakeItemRow* Row = Items.FindByPredicate([ItemId](const FDriftwakeItemRow& Item) { return Item.ItemId == ItemId; }))
	{
		return Row->VendorValue;
	}
	return 0;
}

float UDriftwakeEconomyCatalog::GetNormalRarityWeight(EDriftwakeRaidRarity Rarity) const
{
	if (const FDriftwakeRarityRow* Row = NormalRarity.FindByPredicate([Rarity](const FDriftwakeRarityRow& Entry) { return Entry.RaidRarity == Rarity; }))
	{
		return Row->DropWeight;
	}
	return 0.f;
}

float UDriftwakeEconomyCatalog::GetRichRarityWeight(EDriftwakeRaidRarity Rarity) const
{
	if (const FDriftwakeRichRarityRow* Row = RichRarity.FindByPredicate([Rarity](const FDriftwakeRichRarityRow& Entry) { return Entry.RaidRarity == Rarity; }))
	{
		return Row->DropWeight;
	}
	return 0.f;
}
