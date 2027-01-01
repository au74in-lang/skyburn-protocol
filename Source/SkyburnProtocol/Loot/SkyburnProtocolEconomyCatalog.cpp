// Copyright Skyburn Protocol. All Rights Reserved.

#include "Loot/SkyburnProtocolEconomyCatalog.h"
#include "Core/SkyburnProtocolDataCatalog.h"
#include "Framework/SkyburnProtocolGameInstance.h"
#include "SkyburnProtocol.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace SkyburnProtocolCsv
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

void USkyburnProtocolEconomyCatalog::EnsureLoaded()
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

	UE_LOG(LogSkyburnProtocol, Log, TEXT("Economy catalog loaded: %d items, %d loot tables, %d plots"), Items.Num(), LootTables.Num(), Plots.Num());
}

USkyburnProtocolEconomyCatalog* USkyburnProtocolEconomyCatalog::Get(const UObject* WorldContext)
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

	USkyburnProtocolEconomyCatalog* Catalog = FindObject<USkyburnProtocolEconomyCatalog>(GI, TEXT("SkyburnProtocolEconomyCatalog"));
	if (!Catalog)
	{
		Catalog = NewObject<USkyburnProtocolEconomyCatalog>(GI, TEXT("SkyburnProtocolEconomyCatalog"));
	}
	if (Catalog)
	{
		Catalog->EnsureLoaded();
		Catalog->RefreshItemCache(WorldContext);
	}
	return Catalog;
}

void USkyburnProtocolEconomyCatalog::LoadDefaults()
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

	auto AddLoot = [this](ESkyburnProtocolLootContainerType Type, bool bRich, float Secret, float Legendary, float Epic, float Rare, float Uncommon, float Common, float Gear, int32 MinRolls, int32 MaxRolls)
	{
		FSkyburnProtocolLootTableRow Row;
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

	AddLoot(ESkyburnProtocolLootContainerType::Crate, false, 2.f, 18.f, 60.f, 120.f, 260.f, 540.f, 0.34f, 1, 2);
	AddLoot(ESkyburnProtocolLootContainerType::Locker, false, 2.f, 18.f, 60.f, 120.f, 260.f, 540.f, 0.34f, 1, 2);
	AddLoot(ESkyburnProtocolLootContainerType::DisplayCase, true, 3.5f, 28.f, 80.f, 150.f, 280.f, 458.5f, 0.22f, 1, 2);
	AddLoot(ESkyburnProtocolLootContainerType::Vault, true, 3.5f, 28.f, 80.f, 150.f, 280.f, 458.5f, 0.22f, 2, 4);
	AddLoot(ESkyburnProtocolLootContainerType::RaiderDrop, false, 2.f, 18.f, 60.f, 120.f, 260.f, 540.f, 0.34f, 1, 2);
	AddLoot(ESkyburnProtocolLootContainerType::DeathBag, false, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0, 0);

	auto AddPlot = [this](const TCHAR* Id, const TCHAR* Name, const TCHAR* Size, int32 Price, const TCHAR* Risk, bool bBusiness)
	{
		FSkyburnProtocolPlotRow Row;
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

	auto AddHome = [this](ESkyburnProtocolHomeTier Tier, int32 Cost, bool bOrbital)
	{
		FSkyburnProtocolHomeTierCostRow Row;
		Row.Tier = Tier;
		Row.Cost = Cost;
		Row.bAddsOrbitalStation = bOrbital;
		HomeTiers.Add(Row);
	};
	AddHome(ESkyburnProtocolHomeTier::T1, 90, false);
	AddHome(ESkyburnProtocolHomeTier::T2, 170, false);
	AddHome(ESkyburnProtocolHomeTier::T3, 280, true);
	AddHome(ESkyburnProtocolHomeTier::T4, 420, true);

	auto AddResearch = [this](ESkyburnProtocolResearchNode Node, int32 Rank, int32 Scrip, const TCHAR* Material, int32 Qty)
	{
		FSkyburnProtocolResearchCostRow Row;
		Row.Node = Node;
		Row.Rank = Rank;
		Row.ScripCost = Scrip;
		Row.MaterialId = FName(Material);
		Row.MaterialQty = Qty;
		ResearchCosts.Add(Row);
	};
	AddResearch(ESkyburnProtocolResearchNode::Guns, 1, 35, TEXT("scrap"), 1);
	AddResearch(ESkyburnProtocolResearchNode::Guns, 2, 80, TEXT("coolant"), 1);
	AddResearch(ESkyburnProtocolResearchNode::Guns, 3, 150, TEXT("azure"), 1);
	AddResearch(ESkyburnProtocolResearchNode::Guns, 4, 260, TEXT("relic"), 1);
	AddResearch(ESkyburnProtocolResearchNode::Armor, 1, 35, TEXT("scrap"), 1);
	AddResearch(ESkyburnProtocolResearchNode::Armor, 2, 85, TEXT("plating"), 2);
	AddResearch(ESkyburnProtocolResearchNode::Armor, 3, 155, TEXT("glyph"), 1);
	AddResearch(ESkyburnProtocolResearchNode::Armor, 4, 270, TEXT("relic"), 1);
	AddResearch(ESkyburnProtocolResearchNode::ShipWeapons, 1, 50, TEXT("scrap"), 2);
	AddResearch(ESkyburnProtocolResearchNode::ShipWeapons, 2, 110, TEXT("plating"), 2);
	AddResearch(ESkyburnProtocolResearchNode::ShipWeapons, 3, 190, TEXT("azure"), 1);
	AddResearch(ESkyburnProtocolResearchNode::ShipWeapons, 4, 310, TEXT("relic"), 1);
	AddResearch(ESkyburnProtocolResearchNode::Shields, 1, 50, TEXT("coolant"), 1);
	AddResearch(ESkyburnProtocolResearchNode::Shields, 2, 115, TEXT("coolant"), 2);
	AddResearch(ESkyburnProtocolResearchNode::Shields, 3, 195, TEXT("glyph"), 1);
	AddResearch(ESkyburnProtocolResearchNode::Shields, 4, 320, TEXT("relic"), 1);
	AddResearch(ESkyburnProtocolResearchNode::Engines, 1, 45, TEXT("scrap"), 2);
	AddResearch(ESkyburnProtocolResearchNode::Engines, 2, 105, TEXT("coolant"), 1);
	AddResearch(ESkyburnProtocolResearchNode::Engines, 3, 185, TEXT("azure"), 1);
	AddResearch(ESkyburnProtocolResearchNode::Engines, 4, 300, TEXT("relic"), 1);
	AddResearch(ESkyburnProtocolResearchNode::Cargo, 1, 40, TEXT("scrap"), 1);
	AddResearch(ESkyburnProtocolResearchNode::Cargo, 2, 95, TEXT("plating"), 1);
	AddResearch(ESkyburnProtocolResearchNode::Cargo, 3, 170, TEXT("glyph"), 1);
	AddResearch(ESkyburnProtocolResearchNode::Cargo, 4, 280, TEXT("relic"), 1);
	AddResearch(ESkyburnProtocolResearchNode::Defenses, 1, 40, TEXT("scrap"), 2);
	AddResearch(ESkyburnProtocolResearchNode::Defenses, 2, 100, TEXT("plating"), 2);
	AddResearch(ESkyburnProtocolResearchNode::Defenses, 3, 180, TEXT("coil"), 1);
	AddResearch(ESkyburnProtocolResearchNode::Defenses, 4, 290, TEXT("relic"), 1);
	AddResearch(ESkyburnProtocolResearchNode::Business, 1, 45, TEXT("scrap"), 1);
	AddResearch(ESkyburnProtocolResearchNode::Business, 2, 110, TEXT("wafer"), 1);
	AddResearch(ESkyburnProtocolResearchNode::Business, 3, 190, TEXT("cipher"), 1);
	AddResearch(ESkyburnProtocolResearchNode::Business, 4, 300, TEXT("relic"), 1);

	auto AddBusiness = [this](ESkyburnProtocolBusinessKind Kind, int32 Build, float R1, float R2, float R3, float R4)
	{
		FSkyburnProtocolBusinessRow Row;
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
	AddBusiness(ESkyburnProtocolBusinessKind::Shipping, 60, 0.28f, 0.48f, 0.74f, 1.10f);
	AddBusiness(ESkyburnProtocolBusinessKind::Refinery, 70, 0.10f, 0.18f, 0.28f, 0.42f);
	AddBusiness(ESkyburnProtocolBusinessKind::YardShop, 65, 0.18f, 0.32f, 0.50f, 0.76f);

	auto AddDefense = [this](const TCHAR* Id, int32 Level, int32 MaxLevel, int32 Cost)
	{
		FSkyburnProtocolDefenseCostRow Row;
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
		FSkyburnProtocolRefineRow Row;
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
		FSkyburnProtocolCosmeticRow Row;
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

	auto AddCasino = [this](ESkyburnProtocolCasinoGame Game, float Primary, float Secondary, float Tertiary, float Special)
	{
		FSkyburnProtocolCasinoPayoutRow Row;
		Row.Game = Game;
		Row.BetLow = 10;
		Row.BetHigh = 25;
		Row.PrimaryPayout = Primary;
		Row.SecondaryPayout = Secondary;
		Row.TertiaryPayout = Tertiary;
		Row.SpecialPayout = Special;
		CasinoPayouts.Add(Row);
	};
	AddCasino(ESkyburnProtocolCasinoGame::Roulette, 2.f, 14.f, 0.f, 0.f);
	AddCasino(ESkyburnProtocolCasinoGame::Slots, 8.f, 16.f, 1.5f, 0.f);
	AddCasino(ESkyburnProtocolCasinoGame::Blackjack, 2.f, 2.5f, 1.f, 0.f);
	AddCasino(ESkyburnProtocolCasinoGame::Dice, 2.f, 4.f, 0.f, 0.f);

	auto AddRarity = [this](ESkyburnProtocolRaidRarity Rarity, float Normal, float Rich)
	{
		FSkyburnProtocolRarityRow NormalRow;
		NormalRow.RaidRarity = Rarity;
		NormalRow.DropWeight = Normal;
		NormalRarity.Add(NormalRow);

		FSkyburnProtocolRichRarityRow RichRow;
		RichRow.RaidRarity = Rarity;
		RichRow.DropWeight = Rich;
		RichRarity.Add(RichRow);
	};
	AddRarity(ESkyburnProtocolRaidRarity::Common, 540.f, 458.5f);
	AddRarity(ESkyburnProtocolRaidRarity::Uncommon, 260.f, 280.f);
	AddRarity(ESkyburnProtocolRaidRarity::Rare, 120.f, 150.f);
	AddRarity(ESkyburnProtocolRaidRarity::Epic, 60.f, 80.f);
	AddRarity(ESkyburnProtocolRaidRarity::Legendary, 18.f, 28.f);
	AddRarity(ESkyburnProtocolRaidRarity::Secret, 2.f, 3.5f);
}

void USkyburnProtocolEconomyCatalog::RefreshItemCache(const UObject* WorldContext)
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
	if (USkyburnProtocolGameInstance* GI = World->GetGameInstance<USkyburnProtocolGameInstance>())
	{
		if (USkyburnProtocolDataCatalog* Shared = GI->GetCatalog())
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

void USkyburnProtocolEconomyCatalog::TryLoadTables()
{
	if (UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_LootTables.DT_LootTables")))
	{
		TArray<FSkyburnProtocolLootTableRow*> Rows;
		Table->GetAllRows<FSkyburnProtocolLootTableRow>(TEXT("LootTables"), Rows);
		if (Rows.Num() > 0)
		{
			LootTables.Reset();
			for (FSkyburnProtocolLootTableRow* Row : Rows)
			{
				if (Row) { LootTables.Add(*Row); }
			}
		}
	}
	if (UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_HomesteadPlots.DT_HomesteadPlots")))
	{
		TArray<FSkyburnProtocolPlotRow*> Rows;
		Table->GetAllRows<FSkyburnProtocolPlotRow>(TEXT("Plots"), Rows);
		if (Rows.Num() > 0)
		{
			Plots.Reset();
			for (FSkyburnProtocolPlotRow* Row : Rows)
			{
				if (Row) { Plots.Add(*Row); }
			}
		}
	}
	if (UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_HomeTiers.DT_HomeTiers")))
	{
		TArray<FSkyburnProtocolHomeTierCostRow*> Rows;
		Table->GetAllRows<FSkyburnProtocolHomeTierCostRow>(TEXT("HomeTiers"), Rows);
		if (Rows.Num() > 0)
		{
			HomeTiers.Reset();
			for (FSkyburnProtocolHomeTierCostRow* Row : Rows)
			{
				if (Row) { HomeTiers.Add(*Row); }
			}
		}
	}
	if (UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Research.DT_Research")))
	{
		TArray<FSkyburnProtocolResearchCostRow*> Rows;
		Table->GetAllRows<FSkyburnProtocolResearchCostRow>(TEXT("Research"), Rows);
		if (Rows.Num() > 0)
		{
			ResearchCosts.Reset();
			for (FSkyburnProtocolResearchCostRow* Row : Rows)
			{
				if (Row) { ResearchCosts.Add(*Row); }
			}
		}
	}
	if (UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Business.DT_Business")))
	{
		TArray<FSkyburnProtocolBusinessRow*> Rows;
		Table->GetAllRows<FSkyburnProtocolBusinessRow>(TEXT("Business"), Rows);
		if (Rows.Num() > 0)
		{
			Businesses.Reset();
			for (FSkyburnProtocolBusinessRow* Row : Rows)
			{
				if (Row) { Businesses.Add(*Row); }
			}
		}
	}
	if (UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Casino.DT_Casino")))
	{
		TArray<FSkyburnProtocolCasinoPayoutRow*> Rows;
		Table->GetAllRows<FSkyburnProtocolCasinoPayoutRow>(TEXT("Casino"), Rows);
		if (Rows.Num() > 0)
		{
			CasinoPayouts.Reset();
			for (FSkyburnProtocolCasinoPayoutRow* Row : Rows)
			{
				if (Row) { CasinoPayouts.Add(*Row); }
			}
		}
	}
	if (UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Cosmetics.DT_Cosmetics")))
	{
		TArray<FSkyburnProtocolCosmeticRow*> Rows;
		Table->GetAllRows<FSkyburnProtocolCosmeticRow>(TEXT("Cosmetics"), Rows);
		if (Rows.Num() > 0)
		{
			Cosmetics.Reset();
			for (FSkyburnProtocolCosmeticRow* Row : Rows)
			{
				if (Row) { Cosmetics.Add(*Row); }
			}
		}
	}
	if (UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Items.DT_Items")))
	{
		TArray<FSkyburnProtocolItemRow*> Rows;
		Table->GetAllRows<FSkyburnProtocolItemRow>(TEXT("Items"), Rows);
		if (Rows.Num() > 0)
		{
			Items.Reset();
			for (FSkyburnProtocolItemRow* Row : Rows)
			{
				if (Row) { Items.Add(*Row); }
			}
		}
	}
	auto EnsureGearItem = [this](const TCHAR* Id, const TCHAR* Name, ESkyburnProtocolItemCategory Cat, int32 Stack, int32 Value, int32 Bars)
	{
		const FName ItemId(Id);
		if (Items.ContainsByPredicate([ItemId](const FSkyburnProtocolItemRow& Row) { return Row.ItemId == ItemId; }))
		{
			return;
		}
		FSkyburnProtocolItemRow Row;
		Row.ItemId = ItemId;
		Row.DisplayName = FText::FromString(Name);
		Row.Category = Cat;
		Row.MaxStack = Stack;
		Row.VendorValue = Value;
		Row.ShieldBars = Bars;
		Row.ArmorTier = Bars;
		Row.bRaidLoot = true;
		Items.Add(Row);
	};
	EnsureGearItem(TEXT("plate"), TEXT("Armor plate"), ESkyburnProtocolItemCategory::Consumable, 5, 18, 0);
	EnsureGearItem(TEXT("rig-1"), TEXT("Light rig"), ESkyburnProtocolItemCategory::Rig, 1, 28, 1);
	EnsureGearItem(TEXT("rig-2"), TEXT("Field rig"), ESkyburnProtocolItemCategory::Rig, 1, 48, 2);
	EnsureGearItem(TEXT("rig-3"), TEXT("Raid rig"), ESkyburnProtocolItemCategory::Rig, 1, 72, 3);
	EnsureGearItem(TEXT("rig-4"), TEXT("Heavy rig"), ESkyburnProtocolItemCategory::Rig, 1, 110, 4);
	EnsureGearItem(TEXT("pack-1"), TEXT("Field pack"), ESkyburnProtocolItemCategory::Backpack, 1, 26, 0);
	EnsureGearItem(TEXT("pack-2"), TEXT("Raid pack"), ESkyburnProtocolItemCategory::Backpack, 1, 48, 0);
	EnsureGearItem(TEXT("pack-3"), TEXT("Drop pack"), ESkyburnProtocolItemCategory::Backpack, 1, 90, 0);
	EnsureGearItem(TEXT("pack-4"), TEXT("Exfil pack"), ESkyburnProtocolItemCategory::Backpack, 1, 160, 0);
	EnsureGearItem(TEXT("helm-1"), TEXT("Field helmet"), ESkyburnProtocolItemCategory::Helmet, 1, 24, 0);
	EnsureGearItem(TEXT("melee-1"), TEXT("Pry bar"), ESkyburnProtocolItemCategory::Melee, 1, 16, 0);
	EnsureGearItem(TEXT("gadget-1"), TEXT("Signal flare"), ESkyburnProtocolItemCategory::Gadget, 1, 14, 0);
	EnsureGearItem(TEXT("chip-1k"), TEXT("Casino chip 1K"), ESkyburnProtocolItemCategory::Currency, 100, 1000, 0);
	EnsureGearItem(TEXT("chip-5k"), TEXT("Casino chip 5K"), ESkyburnProtocolItemCategory::Currency, 100, 5000, 0);
	EnsureGearItem(TEXT("chip-10k"), TEXT("Casino chip 10K"), ESkyburnProtocolItemCategory::Currency, 100, 10000, 0);
	EnsureGearItem(TEXT("chip-25k"), TEXT("Casino chip 25K"), ESkyburnProtocolItemCategory::Currency, 100, 25000, 0);
	EnsureGearItem(TEXT("chip-50k"), TEXT("Casino chip 50K"), ESkyburnProtocolItemCategory::Currency, 100, 50000, 0);
	EnsureGearItem(TEXT("chip-100k"), TEXT("Casino chip 100K"), ESkyburnProtocolItemCategory::Currency, 100, 100000, 0);
	if (UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Ships.DT_Ships")))
	{
		TArray<FSkyburnProtocolShipRow*> Rows;
		Table->GetAllRows<FSkyburnProtocolShipRow>(TEXT("Ships"), Rows);
		if (Rows.Num() > 0)
		{
			Ships.Reset();
			for (FSkyburnProtocolShipRow* Row : Rows)
			{
				if (Row) { Ships.Add(*Row); }
			}
		}
	}
}

void USkyburnProtocolEconomyCatalog::TryLoadCsvFiles()
{
	LoadLootTablesFromCsv(SkyburnProtocolCsv::ContentCsv(TEXT("DT_LootTables.csv")));
	LoadPlotsFromCsv(SkyburnProtocolCsv::ContentCsv(TEXT("DT_HomesteadPlots.csv")));
	LoadHomeTiersFromCsv(SkyburnProtocolCsv::ContentCsv(TEXT("DT_HomeTiers.csv")));
	LoadResearchFromCsv(SkyburnProtocolCsv::ContentCsv(TEXT("DT_Research.csv")));
	LoadBusinessFromCsv(SkyburnProtocolCsv::ContentCsv(TEXT("DT_Business.csv")));
	LoadDefensesFromCsv(SkyburnProtocolCsv::ContentCsv(TEXT("DT_Defenses.csv")));
	LoadRefineFromCsv(SkyburnProtocolCsv::ContentCsv(TEXT("DT_Refine.csv")));
	LoadCosmeticsFromCsv(SkyburnProtocolCsv::ContentCsv(TEXT("DT_Cosmetics.csv")));
	LoadCasinoFromCsv(SkyburnProtocolCsv::ContentCsv(TEXT("DT_Casino.csv")));
	LoadItemsFromCsv(SkyburnProtocolCsv::ContentCsv(TEXT("DT_Items.csv")));
	LoadShipsFromCsv(SkyburnProtocolCsv::ContentCsv(TEXT("DT_Ships.csv")));
	LoadRarityFromCsv(SkyburnProtocolCsv::ContentCsv(TEXT("DT_Rarity.csv")), false);
	LoadRarityFromCsv(SkyburnProtocolCsv::ContentCsv(TEXT("DT_RarityRich.csv")), true);
}

bool USkyburnProtocolEconomyCatalog::LoadLootTablesFromCsv(const FString& Path)
{
	TArray<TArray<FString>> Rows;
	if (!SkyburnProtocolCsv::ReadRows(Path, Rows))
	{
		return false;
	}
	LootTables.Reset();
	for (const TArray<FString>& Cells : Rows)
	{
		FSkyburnProtocolLootTableRow Row;
		Row.ContainerType = SkyburnProtocolCsv::ParseEnum(SkyburnProtocolCsv::Cell(Cells, 1), ESkyburnProtocolLootContainerType::Crate);
		Row.bRich = SkyburnProtocolCsv::ParseBool(SkyburnProtocolCsv::Cell(Cells, 2));
		Row.WeightSecret = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 3));
		Row.WeightLegendary = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 4));
		Row.WeightEpic = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 5));
		Row.WeightRare = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 6));
		Row.WeightUncommon = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 7));
		Row.WeightCommon = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 8));
		Row.GearChance = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 9));
		Row.MinRolls = FCString::Atoi(*SkyburnProtocolCsv::Cell(Cells, 10));
		Row.MaxRolls = FCString::Atoi(*SkyburnProtocolCsv::Cell(Cells, 11));
		LootTables.Add(Row);
	}
	return LootTables.Num() > 0;
}

bool USkyburnProtocolEconomyCatalog::LoadPlotsFromCsv(const FString& Path)
{
	TArray<TArray<FString>> Rows;
	if (!SkyburnProtocolCsv::ReadRows(Path, Rows))
	{
		return false;
	}
	Plots.Reset();
	for (const TArray<FString>& Cells : Rows)
	{
		FSkyburnProtocolPlotRow Row;
		Row.PlotId = FName(*SkyburnProtocolCsv::Cell(Cells, 0));
		Row.DisplayName = FText::FromString(SkyburnProtocolCsv::Cell(Cells, 1));
		Row.Size = FName(*SkyburnProtocolCsv::Cell(Cells, 2));
		Row.Price = FCString::Atoi(*SkyburnProtocolCsv::Cell(Cells, 3));
		Row.RaidRisk = FName(*SkyburnProtocolCsv::Cell(Cells, 4));
		Row.bBusiness = SkyburnProtocolCsv::ParseBool(SkyburnProtocolCsv::Cell(Cells, 5));
		Plots.Add(Row);
	}
	return Plots.Num() > 0;
}

bool USkyburnProtocolEconomyCatalog::LoadHomeTiersFromCsv(const FString& Path)
{
	TArray<TArray<FString>> Rows;
	if (!SkyburnProtocolCsv::ReadRows(Path, Rows))
	{
		return false;
	}
	HomeTiers.Reset();
	for (const TArray<FString>& Cells : Rows)
	{
		FSkyburnProtocolHomeTierCostRow Row;
		Row.Tier = SkyburnProtocolCsv::ParseEnum(SkyburnProtocolCsv::Cell(Cells, 1), ESkyburnProtocolHomeTier::T1);
		Row.Cost = FCString::Atoi(*SkyburnProtocolCsv::Cell(Cells, 2));
		Row.bAddsOrbitalStation = SkyburnProtocolCsv::ParseBool(SkyburnProtocolCsv::Cell(Cells, 3));
		HomeTiers.Add(Row);
	}
	return HomeTiers.Num() > 0;
}

bool USkyburnProtocolEconomyCatalog::LoadResearchFromCsv(const FString& Path)
{
	TArray<TArray<FString>> Rows;
	if (!SkyburnProtocolCsv::ReadRows(Path, Rows))
	{
		return false;
	}
	ResearchCosts.Reset();
	for (const TArray<FString>& Cells : Rows)
	{
		FSkyburnProtocolResearchCostRow Row;
		Row.Node = SkyburnProtocolCsv::ParseEnum(SkyburnProtocolCsv::Cell(Cells, 1), ESkyburnProtocolResearchNode::Guns);
		Row.Rank = FCString::Atoi(*SkyburnProtocolCsv::Cell(Cells, 2));
		Row.ScripCost = FCString::Atoi(*SkyburnProtocolCsv::Cell(Cells, 3));
		Row.MaterialId = FName(*SkyburnProtocolCsv::Cell(Cells, 4));
		Row.MaterialQty = FCString::Atoi(*SkyburnProtocolCsv::Cell(Cells, 5));
		ResearchCosts.Add(Row);
	}
	return ResearchCosts.Num() > 0;
}

bool USkyburnProtocolEconomyCatalog::LoadBusinessFromCsv(const FString& Path)
{
	TArray<TArray<FString>> Rows;
	if (!SkyburnProtocolCsv::ReadRows(Path, Rows))
	{
		return false;
	}
	Businesses.Reset();
	for (const TArray<FString>& Cells : Rows)
	{
		FSkyburnProtocolBusinessRow Row;
		Row.Kind = SkyburnProtocolCsv::ParseEnum(SkyburnProtocolCsv::Cell(Cells, 1), ESkyburnProtocolBusinessKind::Shipping);
		Row.BuildCost = FCString::Atoi(*SkyburnProtocolCsv::Cell(Cells, 2));
		Row.IncomeRank1 = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 3));
		Row.IncomeRank2 = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 4));
		Row.IncomeRank3 = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 5));
		Row.IncomeRank4 = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 6));
		Row.PendingCap = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 7));
		Row.OfflineCatchupSeconds = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 8));
		Businesses.Add(Row);
	}
	return Businesses.Num() > 0;
}

bool USkyburnProtocolEconomyCatalog::LoadDefensesFromCsv(const FString& Path)
{
	TArray<TArray<FString>> Rows;
	if (!SkyburnProtocolCsv::ReadRows(Path, Rows))
	{
		return false;
	}
	Defenses.Reset();
	for (const TArray<FString>& Cells : Rows)
	{
		FSkyburnProtocolDefenseCostRow Row;
		Row.DefenseId = FName(*SkyburnProtocolCsv::Cell(Cells, 1));
		Row.Level = FCString::Atoi(*SkyburnProtocolCsv::Cell(Cells, 2));
		Row.MaxLevel = FCString::Atoi(*SkyburnProtocolCsv::Cell(Cells, 3));
		Row.Cost = FCString::Atoi(*SkyburnProtocolCsv::Cell(Cells, 4));
		Defenses.Add(Row);
	}
	return Defenses.Num() > 0;
}

bool USkyburnProtocolEconomyCatalog::LoadRefineFromCsv(const FString& Path)
{
	TArray<TArray<FString>> Rows;
	if (!SkyburnProtocolCsv::ReadRows(Path, Rows))
	{
		return false;
	}
	RefineRecipes.Reset();
	for (const TArray<FString>& Cells : Rows)
	{
		FSkyburnProtocolRefineRow Row;
		Row.InputA = FName(*SkyburnProtocolCsv::Cell(Cells, 1));
		Row.InputAQty = FCString::Atoi(*SkyburnProtocolCsv::Cell(Cells, 2));
		const FString InputB = SkyburnProtocolCsv::Cell(Cells, 3);
		Row.InputB = InputB.IsEmpty() ? NAME_None : FName(*InputB);
		Row.InputBQty = FCString::Atoi(*SkyburnProtocolCsv::Cell(Cells, 4));
		Row.OutputId = FName(*SkyburnProtocolCsv::Cell(Cells, 5));
		Row.OutputValue = FCString::Atoi(*SkyburnProtocolCsv::Cell(Cells, 6));
		RefineRecipes.Add(Row);
	}
	return RefineRecipes.Num() > 0;
}

bool USkyburnProtocolEconomyCatalog::LoadCosmeticsFromCsv(const FString& Path)
{
	TArray<TArray<FString>> Rows;
	if (!SkyburnProtocolCsv::ReadRows(Path, Rows))
	{
		return false;
	}
	Cosmetics.Reset();
	for (const TArray<FString>& Cells : Rows)
	{
		FSkyburnProtocolCosmeticRow Row;
		Row.CosmeticId = FName(*SkyburnProtocolCsv::Cell(Cells, 1));
		Row.DisplayName = FText::FromString(SkyburnProtocolCsv::Cell(Cells, 2));
		Row.Slot = FName(*SkyburnProtocolCsv::Cell(Cells, 3));
		Row.Price = FCString::Atoi(*SkyburnProtocolCsv::Cell(Cells, 4));
		Row.bSecretUnlock = SkyburnProtocolCsv::ParseBool(SkyburnProtocolCsv::Cell(Cells, 5));
		Cosmetics.Add(Row);
	}
	return Cosmetics.Num() > 0;
}

bool USkyburnProtocolEconomyCatalog::LoadCasinoFromCsv(const FString& Path)
{
	TArray<TArray<FString>> Rows;
	if (!SkyburnProtocolCsv::ReadRows(Path, Rows))
	{
		return false;
	}
	CasinoPayouts.Reset();
	for (const TArray<FString>& Cells : Rows)
	{
		FSkyburnProtocolCasinoPayoutRow Row;
		Row.Game = SkyburnProtocolCsv::ParseEnum(SkyburnProtocolCsv::Cell(Cells, 1), ESkyburnProtocolCasinoGame::Roulette);
		Row.BetLow = FCString::Atoi(*SkyburnProtocolCsv::Cell(Cells, 2));
		Row.BetHigh = FCString::Atoi(*SkyburnProtocolCsv::Cell(Cells, 3));
		Row.PrimaryPayout = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 4));
		Row.SecondaryPayout = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 5));
		Row.TertiaryPayout = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 6));
		Row.SpecialPayout = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 7));
		CasinoPayouts.Add(Row);
	}
	return CasinoPayouts.Num() > 0;
}

bool USkyburnProtocolEconomyCatalog::LoadItemsFromCsv(const FString& Path)
{
	TArray<TArray<FString>> Rows;
	if (!SkyburnProtocolCsv::ReadRows(Path, Rows))
	{
		return false;
	}
	Items.Reset();
	for (const TArray<FString>& Cells : Rows)
	{
		FSkyburnProtocolItemRow Row;
		Row.ItemId = FName(*SkyburnProtocolCsv::Cell(Cells, 1));
		Row.DisplayName = FText::FromString(SkyburnProtocolCsv::Cell(Cells, 2));
		Row.Category = SkyburnProtocolCsv::ParseEnum(SkyburnProtocolCsv::Cell(Cells, 3), ESkyburnProtocolItemCategory::Material);
		Row.DefaultRaidRarity = SkyburnProtocolCsv::ParseEnum(SkyburnProtocolCsv::Cell(Cells, 4), ESkyburnProtocolRaidRarity::Common);
		Row.ProgressionTier = SkyburnProtocolCsv::ParseEnum(SkyburnProtocolCsv::Cell(Cells, 5), ESkyburnProtocolProgressionTier::Common);
		Row.MaxStack = FCString::Atoi(*SkyburnProtocolCsv::Cell(Cells, 6));
		Row.VendorValue = FCString::Atoi(*SkyburnProtocolCsv::Cell(Cells, 7));
		Row.Damage = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 8));
		Row.ShieldBars = FCString::Atoi(*SkyburnProtocolCsv::Cell(Cells, 9));
		Row.bRaidLoot = SkyburnProtocolCsv::ParseBool(SkyburnProtocolCsv::Cell(Cells, 10));
		Row.MagazineSize = FCString::Atoi(*SkyburnProtocolCsv::Cell(Cells, 11));
		Row.ArmorTier = FCString::Atoi(*SkyburnProtocolCsv::Cell(Cells, 12));
		Items.Add(Row);
	}
	return Items.Num() > 0;
}

bool USkyburnProtocolEconomyCatalog::LoadShipsFromCsv(const FString& Path)
{
	TArray<TArray<FString>> Rows;
	if (!SkyburnProtocolCsv::ReadRows(Path, Rows))
	{
		return false;
	}
	Ships.Reset();
	for (const TArray<FString>& Cells : Rows)
	{
		FSkyburnProtocolShipRow Row;
		Row.ShipId = SkyburnProtocolCsv::ParseEnum(SkyburnProtocolCsv::Cell(Cells, 1), ESkyburnProtocolShipId::LoanSkiff);
		Row.DisplayName = FText::FromString(SkyburnProtocolCsv::Cell(Cells, 2));
		Row.Tier = SkyburnProtocolCsv::ParseEnum(SkyburnProtocolCsv::Cell(Cells, 3), ESkyburnProtocolProgressionTier::Common);
		Row.MaxSpeed = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 4));
		Row.Acceleration = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 5));
		Row.Handling = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 6));
		Row.Hull = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 7));
		Row.CargoSlots = FCString::Atoi(*SkyburnProtocolCsv::Cell(Cells, 8));
		Row.bHasWeapons = SkyburnProtocolCsv::ParseBool(SkyburnProtocolCsv::Cell(Cells, 9));
		Row.WeaponDamage = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 10));
		Row.EngineStartupSeconds = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 11));
		Row.Price = FCString::Atoi(*SkyburnProtocolCsv::Cell(Cells, 12));
		Row.Shield = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 13));
		Row.BoostSpeed = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 14));
		Ships.Add(Row);
	}
	return Ships.Num() > 0;
}

bool USkyburnProtocolEconomyCatalog::LoadRarityFromCsv(const FString& Path, bool bRich)
{
	TArray<TArray<FString>> Rows;
	if (!SkyburnProtocolCsv::ReadRows(Path, Rows))
	{
		return false;
	}
	if (bRich)
	{
		RichRarity.Reset();
		for (const TArray<FString>& Cells : Rows)
		{
			FSkyburnProtocolRichRarityRow Row;
			Row.RaidRarity = SkyburnProtocolCsv::ParseEnum(SkyburnProtocolCsv::Cell(Cells, 1), ESkyburnProtocolRaidRarity::Common);
			Row.DropWeight = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 2));
			RichRarity.Add(Row);
		}
		return RichRarity.Num() > 0;
	}

	NormalRarity.Reset();
	for (const TArray<FString>& Cells : Rows)
	{
		FSkyburnProtocolRarityRow Row;
		Row.RaidRarity = SkyburnProtocolCsv::ParseEnum(SkyburnProtocolCsv::Cell(Cells, 1), ESkyburnProtocolRaidRarity::Common);
		Row.DisplayName = FText::FromString(SkyburnProtocolCsv::Cell(Cells, 2));
		Row.DropWeight = FCString::Atof(*SkyburnProtocolCsv::Cell(Cells, 4));
		NormalRarity.Add(Row);
	}
	return NormalRarity.Num() > 0;
}

const FSkyburnProtocolLootTableRow* USkyburnProtocolEconomyCatalog::FindLootTable(ESkyburnProtocolLootContainerType Type) const
{
	return LootTables.FindByPredicate([Type](const FSkyburnProtocolLootTableRow& Row) { return Row.ContainerType == Type; });
}

const FSkyburnProtocolPlotRow* USkyburnProtocolEconomyCatalog::FindPlot(FName PlotId) const
{
	return Plots.FindByPredicate([PlotId](const FSkyburnProtocolPlotRow& Row) { return Row.PlotId == PlotId; });
}

const FSkyburnProtocolHomeTierCostRow* USkyburnProtocolEconomyCatalog::FindHomeTierCost(ESkyburnProtocolHomeTier Tier) const
{
	return HomeTiers.FindByPredicate([Tier](const FSkyburnProtocolHomeTierCostRow& Row) { return Row.Tier == Tier; });
}

const FSkyburnProtocolResearchCostRow* USkyburnProtocolEconomyCatalog::FindResearchCost(ESkyburnProtocolResearchNode Node, int32 Rank) const
{
	return ResearchCosts.FindByPredicate([Node, Rank](const FSkyburnProtocolResearchCostRow& Row) { return Row.Node == Node && Row.Rank == Rank; });
}

const FSkyburnProtocolBusinessRow* USkyburnProtocolEconomyCatalog::FindBusiness(ESkyburnProtocolBusinessKind Kind) const
{
	return Businesses.FindByPredicate([Kind](const FSkyburnProtocolBusinessRow& Row) { return Row.Kind == Kind; });
}

const FSkyburnProtocolDefenseCostRow* USkyburnProtocolEconomyCatalog::FindDefenseCost(FName DefenseId, int32 Level) const
{
	return Defenses.FindByPredicate([DefenseId, Level](const FSkyburnProtocolDefenseCostRow& Row) { return Row.DefenseId == DefenseId && Row.Level == Level; });
}

const FSkyburnProtocolCosmeticRow* USkyburnProtocolEconomyCatalog::FindCosmetic(FName CosmeticId) const
{
	return Cosmetics.FindByPredicate([CosmeticId](const FSkyburnProtocolCosmeticRow& Row) { return Row.CosmeticId == CosmeticId; });
}

const FSkyburnProtocolCasinoPayoutRow* USkyburnProtocolEconomyCatalog::FindCasino(ESkyburnProtocolCasinoGame Game) const
{
	return CasinoPayouts.FindByPredicate([Game](const FSkyburnProtocolCasinoPayoutRow& Row) { return Row.Game == Game; });
}

const FSkyburnProtocolShipRow* USkyburnProtocolEconomyCatalog::FindShipPrice(ESkyburnProtocolShipId ShipId) const
{
	return Ships.FindByPredicate([ShipId](const FSkyburnProtocolShipRow& Row) { return Row.ShipId == ShipId; });
}

int32 USkyburnProtocolEconomyCatalog::GetItemSellPrice(FName ItemId) const
{
	if (const FSkyburnProtocolItemRow* Row = Items.FindByPredicate([ItemId](const FSkyburnProtocolItemRow& Item) { return Item.ItemId == ItemId; }))
	{
		return Row->VendorValue;
	}
	return 0;
}

float USkyburnProtocolEconomyCatalog::GetNormalRarityWeight(ESkyburnProtocolRaidRarity Rarity) const
{
	if (const FSkyburnProtocolRarityRow* Row = NormalRarity.FindByPredicate([Rarity](const FSkyburnProtocolRarityRow& Entry) { return Entry.RaidRarity == Rarity; }))
	{
		return Row->DropWeight;
	}
	return 0.f;
}

float USkyburnProtocolEconomyCatalog::GetRichRarityWeight(ESkyburnProtocolRaidRarity Rarity) const
{
	if (const FSkyburnProtocolRichRarityRow* Row = RichRarity.FindByPredicate([Rarity](const FSkyburnProtocolRichRarityRow& Entry) { return Entry.RaidRarity == Rarity; }))
	{
		return Row->DropWeight;
	}
	return 0.f;
}
