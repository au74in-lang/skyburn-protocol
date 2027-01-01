// Copyright Driftwake. All Rights Reserved.

#include "Core/DriftwakeDataCatalog.h"
#include "Driftwake.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"

void UDriftwakeDataCatalog::EnsureLoaded()
{
	if (bLoaded)
	{
		return;
	}

	LoadDefaults();
	TryLoadTables();
	bLoaded = true;
}

void UDriftwakeDataCatalog::LoadDefaults()
{
	Items.Reset();
	Ships.Reset();
	RaidRarities.Reset();
	ProgressionTiers.Reset();
	Planets.Reset();

	auto AddItem = [this](const TCHAR* Id, const TCHAR* Name, EDriftwakeItemCategory Cat, EDriftwakeRaidRarity Rarity,
		EDriftwakeProgressionTier Tier, int32 Stack, int32 Value, float Damage, int32 ShieldBars, bool bRaid,
		int32 Magazine, int32 ArmorTier)
	{
		FDriftwakeItemRow Row;
		Row.ItemId = FName(Id);
		Row.DisplayName = FText::FromString(Name);
		Row.Category = Cat;
		Row.DefaultRaidRarity = Rarity;
		Row.ProgressionTier = Tier;
		Row.MaxStack = Stack;
		Row.VendorValue = Value;
		Row.Damage = Damage;
		Row.ShieldBars = ShieldBars;
		Row.bRaidLoot = bRaid;
		Row.MagazineSize = Magazine;
		Row.ArmorTier = ArmorTier;
		Items.Add(Row);
	};

	// Values and rarities from version-3-stable config.js / Docs/DesignBlueprint.md.
	AddItem(TEXT("scrap"), TEXT("Scrap alloy"), EDriftwakeItemCategory::Material, EDriftwakeRaidRarity::Common, EDriftwakeProgressionTier::Common, 20, 18, 0.f, 0, true, 0, 0);
	AddItem(TEXT("plating"), TEXT("Hull plating"), EDriftwakeItemCategory::Material, EDriftwakeRaidRarity::Common, EDriftwakeProgressionTier::Common, 20, 28, 0.f, 0, true, 0, 0);
	AddItem(TEXT("coolant"), TEXT("Coolant cells"), EDriftwakeItemCategory::Material, EDriftwakeRaidRarity::Uncommon, EDriftwakeProgressionTier::Common, 20, 36, 0.f, 0, true, 0, 0);
	AddItem(TEXT("wafer"), TEXT("Nav wafers"), EDriftwakeItemCategory::Material, EDriftwakeRaidRarity::Uncommon, EDriftwakeProgressionTier::Common, 20, 52, 0.f, 0, true, 0, 0);
	AddItem(TEXT("azure"), TEXT("Azure crystal"), EDriftwakeItemCategory::Material, EDriftwakeRaidRarity::Rare, EDriftwakeProgressionTier::Uncommon, 10, 68, 0.f, 0, true, 0, 0);
	AddItem(TEXT("glyph"), TEXT("Signal glyph"), EDriftwakeItemCategory::Material, EDriftwakeRaidRarity::Rare, EDriftwakeProgressionTier::Uncommon, 10, 74, 0.f, 0, true, 0, 0);
	AddItem(TEXT("coil"), TEXT("Pulse coil"), EDriftwakeItemCategory::Material, EDriftwakeRaidRarity::Epic, EDriftwakeProgressionTier::Epic, 5, 96, 0.f, 0, true, 0, 0);
	AddItem(TEXT("cipher"), TEXT("Drift cipher"), EDriftwakeItemCategory::Material, EDriftwakeRaidRarity::Epic, EDriftwakeProgressionTier::Epic, 5, 110, 0.f, 0, true, 0, 0);
	AddItem(TEXT("relic"), TEXT("Drift relic"), EDriftwakeItemCategory::Quest, EDriftwakeRaidRarity::Legendary, EDriftwakeProgressionTier::Legendary, 1, 190, 0.f, 0, true, 0, 0);
	AddItem(TEXT("voidheart"), TEXT("Voidheart"), EDriftwakeItemCategory::Quest, EDriftwakeRaidRarity::Secret, EDriftwakeProgressionTier::Legendary, 1, 480, 0.f, 0, true, 0, 0);
	AddItem(TEXT("prismseed"), TEXT("Prism seed"), EDriftwakeItemCategory::Quest, EDriftwakeRaidRarity::Secret, EDriftwakeProgressionTier::Legendary, 1, 520, 0.f, 0, true, 0, 0);
	AddItem(TEXT("echomask"), TEXT("Echo mask"), EDriftwakeItemCategory::Quest, EDriftwakeRaidRarity::Secret, EDriftwakeProgressionTier::Legendary, 1, 500, 0.f, 0, true, 0, 0);
	AddItem(TEXT("ammo"), TEXT("Ammo pack"), EDriftwakeItemCategory::Ammo, EDriftwakeRaidRarity::Common, EDriftwakeProgressionTier::Common, 10, 12, 0.f, 0, true, 0, 0);
	AddItem(TEXT("medkit"), TEXT("Medkit"), EDriftwakeItemCategory::Consumable, EDriftwakeRaidRarity::Common, EDriftwakeProgressionTier::Common, 5, 22, 0.f, 0, true, 0, 0);
	AddItem(TEXT("cell"), TEXT("Shield cell"), EDriftwakeItemCategory::Consumable, EDriftwakeRaidRarity::Uncommon, EDriftwakeProgressionTier::Common, 5, 26, 0.f, 0, true, 0, 0);
	AddItem(TEXT("gun-1"), TEXT("Scrap pistol"), EDriftwakeItemCategory::Weapon, EDriftwakeRaidRarity::Common, EDriftwakeProgressionTier::Common, 1, 30, 14.f, 0, true, 8, 0);
	AddItem(TEXT("gun-2"), TEXT("Drift rifle"), EDriftwakeItemCategory::Weapon, EDriftwakeRaidRarity::Uncommon, EDriftwakeProgressionTier::Uncommon, 1, 55, 18.f, 0, true, 12, 0);
	AddItem(TEXT("gun-3"), TEXT("Pulse carbine"), EDriftwakeItemCategory::Weapon, EDriftwakeRaidRarity::Rare, EDriftwakeProgressionTier::Uncommon, 1, 80, 24.f, 0, true, 14, 0);
	AddItem(TEXT("gun-4"), TEXT("Coil lance"), EDriftwakeItemCategory::Weapon, EDriftwakeRaidRarity::Epic, EDriftwakeProgressionTier::Epic, 1, 120, 30.f, 0, true, 16, 0);
	AddItem(TEXT("gun-5"), TEXT("Relic sidearm"), EDriftwakeItemCategory::Weapon, EDriftwakeRaidRarity::Legendary, EDriftwakeProgressionTier::Legendary, 1, 210, 38.f, 0, true, 18, 0);
	AddItem(TEXT("armor-1"), TEXT("Common armor kit"), EDriftwakeItemCategory::Armor, EDriftwakeRaidRarity::Common, EDriftwakeProgressionTier::Common, 1, 34, 0.f, 1, true, 0, 1);
	AddItem(TEXT("armor-2"), TEXT("Uncommon armor kit"), EDriftwakeItemCategory::Armor, EDriftwakeRaidRarity::Uncommon, EDriftwakeProgressionTier::Uncommon, 1, 62, 0.f, 2, true, 0, 2);
	AddItem(TEXT("armor-3"), TEXT("Rare armor kit"), EDriftwakeItemCategory::Armor, EDriftwakeRaidRarity::Rare, EDriftwakeProgressionTier::Uncommon, 1, 88, 0.f, 2, true, 0, 2);
	AddItem(TEXT("armor-4"), TEXT("Epic armor kit"), EDriftwakeItemCategory::Armor, EDriftwakeRaidRarity::Epic, EDriftwakeProgressionTier::Epic, 1, 140, 0.f, 3, true, 0, 3);
	AddItem(TEXT("armor-5"), TEXT("Legendary armor kit"), EDriftwakeItemCategory::Armor, EDriftwakeRaidRarity::Legendary, EDriftwakeProgressionTier::Legendary, 1, 230, 0.f, 4, true, 0, 4);
	AddItem(TEXT("alloy"), TEXT("Refined alloy"), EDriftwakeItemCategory::Material, EDriftwakeRaidRarity::Uncommon, EDriftwakeProgressionTier::Uncommon, 10, 58, 0.f, 0, false, 0, 0);
	AddItem(TEXT("seal"), TEXT("Sealed plate"), EDriftwakeItemCategory::Material, EDriftwakeRaidRarity::Rare, EDriftwakeProgressionTier::Uncommon, 10, 96, 0.f, 0, false, 0, 0);
	AddItem(TEXT("core"), TEXT("Pulse core"), EDriftwakeItemCategory::Material, EDriftwakeRaidRarity::Epic, EDriftwakeProgressionTier::Epic, 5, 150, 0.f, 0, false, 0, 0);

	auto AddShip = [this](EDriftwakeShipId Id, const TCHAR* Name, EDriftwakeProgressionTier Tier, float Speed, float Accel,
		float Handling, float Hull, float Shield, int32 Cargo, bool bWeapons, float WeaponDamage, float Startup, int32 Price, float Boost)
	{
		FDriftwakeShipRow Row;
		Row.ShipId = Id;
		Row.DisplayName = FText::FromString(Name);
		Row.Tier = Tier;
		Row.MaxSpeed = Speed;
		Row.Acceleration = Accel;
		Row.Handling = Handling;
		Row.Hull = Hull;
		Row.Shield = Shield;
		Row.CargoSlots = Cargo;
		Row.bHasWeapons = bWeapons;
		Row.WeaponDamage = WeaponDamage;
		Row.EngineStartupSeconds = Startup;
		Row.Price = Price;
		Row.BoostSpeed = Boost;
		Ships.Add(Row);
	};

	// Prototype speeds are meters per second. Unreal uses centimeters, so multiply by 100.
	AddShip(EDriftwakeShipId::LoanSkiff, TEXT("Loan Skiff"), EDriftwakeProgressionTier::Common, 5200.f, 3800.f, 1.00f, 100.f, 70.f, 6, false, 0.f, 4.8f, 0, 10000.f);
	AddShip(EDriftwakeShipId::Needlewake, TEXT("Needlewake"), EDriftwakeProgressionTier::Uncommon, 6800.f, 4800.f, 1.25f, 82.f, 58.f, 4, true, 16.f, 3.6f, 180, 11800.f);
	AddShip(EDriftwakeShipId::Keelrunner, TEXT("Keelrunner"), EDriftwakeProgressionTier::Epic, 5200.f, 3800.f, 1.00f, 100.f, 70.f, 6, true, 14.f, 4.4f, 240, 10000.f);
	AddShip(EDriftwakeShipId::Holdfast, TEXT("Holdfast"), EDriftwakeProgressionTier::Legendary, 4200.f, 3000.f, 0.82f, 140.f, 96.f, 10, true, 15.f, 5.4f, 340, 8400.f);

	auto AddRarity = [this](EDriftwakeRaidRarity Rarity, const TCHAR* Name, FLinearColor Color, float Weight)
	{
		FDriftwakeRarityRow Row;
		Row.RaidRarity = Rarity;
		Row.DisplayName = FText::FromString(Name);
		Row.Color = Color;
		Row.DropWeight = Weight;
		RaidRarities.Add(Row);
	};

	// Normal loot roll from version-3-stable, stored as weights out of 1000.
	AddRarity(EDriftwakeRaidRarity::Common, TEXT("Common"), FLinearColor(0.85f, 0.87f, 0.89f), 540.f);
	AddRarity(EDriftwakeRaidRarity::Uncommon, TEXT("Uncommon"), FLinearColor(0.36f, 0.81f, 0.42f), 260.f);
	AddRarity(EDriftwakeRaidRarity::Rare, TEXT("Rare"), FLinearColor(0.29f, 0.64f, 1.f), 120.f);
	AddRarity(EDriftwakeRaidRarity::Epic, TEXT("Epic"), FLinearColor(0.71f, 0.42f, 1.f), 60.f);
	AddRarity(EDriftwakeRaidRarity::Legendary, TEXT("Legendary"), FLinearColor(1.f, 0.70f, 0.28f), 18.f);
	AddRarity(EDriftwakeRaidRarity::Secret, TEXT("Secret"), FLinearColor(1.f, 0.30f, 0.43f), 2.f);

	auto AddTier = [this](EDriftwakeProgressionTier Tier, const TCHAR* Name, int32 Rank)
	{
		FDriftwakeTierRow Row;
		Row.Tier = Tier;
		Row.DisplayName = FText::FromString(Name);
		Row.Rank = Rank;
		ProgressionTiers.Add(Row);
	};

	AddTier(EDriftwakeProgressionTier::Common, TEXT("Common"), 0);
	AddTier(EDriftwakeProgressionTier::Uncommon, TEXT("Uncommon"), 1);
	AddTier(EDriftwakeProgressionTier::Epic, TEXT("Epic"), 2);
	AddTier(EDriftwakeProgressionTier::Legendary, TEXT("Legendary"), 3);

	auto AddPlanet = [this](EDriftwakePlanet Planet, const TCHAR* Name, const TCHAR* Summary, const TCHAR* Map, bool bSafe, bool bRaid)
	{
		FDriftwakePlanetInfo Info;
		Info.Planet = Planet;
		Info.DisplayName = FText::FromString(Name);
		Info.Summary = FText::FromString(Summary);
		Info.MapName = FName(Map);
		Info.bSafeZone = bSafe;
		Info.bRaidInstance = bRaid;
		Planets.Add(Info);
	};

	AddPlanet(EDriftwakePlanet::Haven, TEXT("Haven"), TEXT("Safe spawn. Casino, cosmetics, and quests. No combat."), TEXT("/Game/Maps/L_Haven"), true, false);
	AddPlanet(EDriftwakePlanet::Homestead, TEXT("Homestead"), TEXT("Claim a plot, upgrade a home, research, and earn business income. Can be raided."), TEXT("/Game/Maps/L_Homestead"), false, false);
	AddPlanet(EDriftwakePlanet::Ashwake, TEXT("Ashwake"), TEXT("Raid planet. Loot, fight raiders, hack vaults, and extract in your ship."), TEXT("/Game/Maps/L_Ashwake"), false, true);
}

void UDriftwakeDataCatalog::TryLoadTables()
{
	if (UDataTable* ItemTable = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Items.DT_Items")))
	{
		TArray<FDriftwakeItemRow*> Rows;
		ItemTable->GetAllRows<FDriftwakeItemRow>(TEXT("DriftwakeItems"), Rows);
		if (Rows.Num() > 0)
		{
			Items.Reset();
			for (FDriftwakeItemRow* Row : Rows)
			{
				if (Row)
				{
					Items.Add(*Row);
				}
			}
		}
	}

	if (UDataTable* ShipTable = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Ships.DT_Ships")))
	{
		TArray<FDriftwakeShipRow*> Rows;
		ShipTable->GetAllRows<FDriftwakeShipRow>(TEXT("DriftwakeShips"), Rows);
		if (Rows.Num() > 0)
		{
			Ships.Reset();
			for (FDriftwakeShipRow* Row : Rows)
			{
				if (Row)
				{
					Ships.Add(*Row);
				}
			}
		}
	}

	UE_LOG(LogDriftwake, Log, TEXT("Data catalog loaded: %d items, %d ships"), Items.Num(), Ships.Num());
}

const FDriftwakeItemRow* UDriftwakeDataCatalog::FindItem(FName ItemId) const
{
	return Items.FindByPredicate([ItemId](const FDriftwakeItemRow& Row) { return Row.ItemId == ItemId; });
}

const FDriftwakeShipRow* UDriftwakeDataCatalog::FindShip(EDriftwakeShipId ShipId) const
{
	return Ships.FindByPredicate([ShipId](const FDriftwakeShipRow& Row) { return Row.ShipId == ShipId; });
}

const FDriftwakeRarityRow* UDriftwakeDataCatalog::FindRaidRarity(EDriftwakeRaidRarity Rarity) const
{
	return RaidRarities.FindByPredicate([Rarity](const FDriftwakeRarityRow& Row) { return Row.RaidRarity == Rarity; });
}

const FDriftwakePlanetInfo* UDriftwakeDataCatalog::FindPlanet(EDriftwakePlanet Planet) const
{
	return Planets.FindByPredicate([Planet](const FDriftwakePlanetInfo& Info) { return Info.Planet == Planet; });
}

float UDriftwakeDataCatalog::GetHitZoneMultiplier(EDriftwakeHitZone Zone)
{
	switch (Zone)
	{
	case EDriftwakeHitZone::Head: return DriftwakeConstants::HeadDamageMultiplier;
	case EDriftwakeHitZone::Limb: return DriftwakeConstants::LimbDamageMultiplier;
	case EDriftwakeHitZone::Chest:
	default: return DriftwakeConstants::ChestDamageMultiplier;
	}
}

float UDriftwakeDataCatalog::GetEngineStartupSeconds(EDriftwakeProgressionTier Tier)
{
	(void)Tier;
	return 4.8f;
}
