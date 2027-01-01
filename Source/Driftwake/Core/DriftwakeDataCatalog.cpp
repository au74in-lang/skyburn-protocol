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
		EDriftwakeProgressionTier Tier, int32 Stack, int32 Value, float Damage, int32 ShieldBars, bool bRaid)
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
		Items.Add(Row);
	};

	AddItem(TEXT("scrap_plate"), TEXT("Scrap Plate"), EDriftwakeItemCategory::Material, EDriftwakeRaidRarity::Common, EDriftwakeProgressionTier::Common, 20, 8, 0.f, 0, true);
	AddItem(TEXT("coil_wire"), TEXT("Coil Wire"), EDriftwakeItemCategory::Material, EDriftwakeRaidRarity::Uncommon, EDriftwakeProgressionTier::Common, 20, 18, 0.f, 0, true);
	AddItem(TEXT("pulse_cell"), TEXT("Pulse Cell"), EDriftwakeItemCategory::Material, EDriftwakeRaidRarity::Rare, EDriftwakeProgressionTier::Uncommon, 10, 40, 0.f, 0, true);
	AddItem(TEXT("wake_core"), TEXT("Wake Core"), EDriftwakeItemCategory::Material, EDriftwakeRaidRarity::Epic, EDriftwakeProgressionTier::Epic, 5, 120, 0.f, 0, true);
	AddItem(TEXT("ash_relic"), TEXT("Ash Relic"), EDriftwakeItemCategory::Quest, EDriftwakeRaidRarity::Legendary, EDriftwakeProgressionTier::Legendary, 1, 400, 0.f, 0, true);
	AddItem(TEXT("null_shard"), TEXT("Null Shard"), EDriftwakeItemCategory::Quest, EDriftwakeRaidRarity::Secret, EDriftwakeProgressionTier::Legendary, 1, 900, 0.f, 0, true);
	AddItem(TEXT("service_pistol"), TEXT("Service Pistol"), EDriftwakeItemCategory::Weapon, EDriftwakeRaidRarity::Common, EDriftwakeProgressionTier::Common, 1, 60, 18.f, 0, true);
	AddItem(TEXT("ridge_carbine"), TEXT("Ridge Carbine"), EDriftwakeItemCategory::Weapon, EDriftwakeRaidRarity::Rare, EDriftwakeProgressionTier::Uncommon, 1, 180, 24.f, 0, true);
	AddItem(TEXT("patch_vest"), TEXT("Patch Vest"), EDriftwakeItemCategory::Armor, EDriftwakeRaidRarity::Uncommon, EDriftwakeProgressionTier::Common, 1, 70, 0.f, 0, true);
	AddItem(TEXT("bar_shield_1"), TEXT("Field Shield I"), EDriftwakeItemCategory::Shield, EDriftwakeRaidRarity::Uncommon, EDriftwakeProgressionTier::Common, 1, 90, 0.f, 1, true);
	AddItem(TEXT("bar_shield_2"), TEXT("Field Shield II"), EDriftwakeItemCategory::Shield, EDriftwakeRaidRarity::Rare, EDriftwakeProgressionTier::Uncommon, 1, 160, 0.f, 2, true);
	AddItem(TEXT("bar_shield_3"), TEXT("Field Shield III"), EDriftwakeItemCategory::Shield, EDriftwakeRaidRarity::Epic, EDriftwakeProgressionTier::Epic, 1, 280, 0.f, 3, true);
	AddItem(TEXT("bar_shield_4"), TEXT("Field Shield IV"), EDriftwakeItemCategory::Shield, EDriftwakeRaidRarity::Legendary, EDriftwakeProgressionTier::Legendary, 1, 500, 0.f, 4, true);
	AddItem(TEXT("haven_chip"), TEXT("Haven Chip"), EDriftwakeItemCategory::Cosmetic, EDriftwakeRaidRarity::Common, EDriftwakeProgressionTier::Common, 1, 25, 0.f, 0, false);

	auto AddShip = [this](EDriftwakeShipId Id, const TCHAR* Name, EDriftwakeProgressionTier Tier, float Speed, float Accel,
		float Handling, float Hull, int32 Cargo, bool bWeapons, float WeaponDamage, float Startup)
	{
		FDriftwakeShipRow Row;
		Row.ShipId = Id;
		Row.DisplayName = FText::FromString(Name);
		Row.Tier = Tier;
		Row.MaxSpeed = Speed;
		Row.Acceleration = Accel;
		Row.Handling = Handling;
		Row.Hull = Hull;
		Row.CargoSlots = Cargo;
		Row.bHasWeapons = bWeapons;
		Row.WeaponDamage = WeaponDamage;
		Row.EngineStartupSeconds = Startup;
		Ships.Add(Row);
	};

	// Loan Skiff: rental, average stats, no weapons.
	AddShip(EDriftwakeShipId::LoanSkiff, TEXT("Loan Skiff"), EDriftwakeProgressionTier::Common, 2400.f, 1800.f, 1.0f, 100.f, 8, false, 0.f, 4.0f);
	AddShip(EDriftwakeShipId::Needlewake, TEXT("Needlewake"), EDriftwakeProgressionTier::Uncommon, 3400.f, 2600.f, 1.4f, 80.f, 4, true, 16.f, 3.0f);
	AddShip(EDriftwakeShipId::Keelrunner, TEXT("Keelrunner"), EDriftwakeProgressionTier::Epic, 2800.f, 2100.f, 1.15f, 130.f, 12, true, 20.f, 2.2f);
	AddShip(EDriftwakeShipId::Holdfast, TEXT("Holdfast"), EDriftwakeProgressionTier::Legendary, 2000.f, 1400.f, 0.8f, 180.f, 24, true, 22.f, 1.6f);

	auto AddRarity = [this](EDriftwakeRaidRarity Rarity, const TCHAR* Name, FLinearColor Color, float Weight)
	{
		FDriftwakeRarityRow Row;
		Row.RaidRarity = Rarity;
		Row.DisplayName = FText::FromString(Name);
		Row.Color = Color;
		Row.DropWeight = Weight;
		RaidRarities.Add(Row);
	};

	AddRarity(EDriftwakeRaidRarity::Common, TEXT("Common"), FLinearColor(0.75f, 0.75f, 0.75f), 50.f);
	AddRarity(EDriftwakeRaidRarity::Uncommon, TEXT("Uncommon"), FLinearColor(0.25f, 0.7f, 0.3f), 25.f);
	AddRarity(EDriftwakeRaidRarity::Rare, TEXT("Rare"), FLinearColor(0.2f, 0.4f, 0.9f), 14.f);
	AddRarity(EDriftwakeRaidRarity::Epic, TEXT("Epic"), FLinearColor(0.6f, 0.25f, 0.85f), 7.f);
	AddRarity(EDriftwakeRaidRarity::Legendary, TEXT("Legendary"), FLinearColor(0.95f, 0.7f, 0.15f), 3.f);
	AddRarity(EDriftwakeRaidRarity::Secret, TEXT("Secret"), FLinearColor(0.9f, 0.15f, 0.2f), 1.f);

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
	switch (Tier)
	{
	case EDriftwakeProgressionTier::Uncommon: return 3.0f;
	case EDriftwakeProgressionTier::Epic: return 2.2f;
	case EDriftwakeProgressionTier::Legendary: return 1.6f;
	case EDriftwakeProgressionTier::Common:
	default: return 4.0f;
	}
}
