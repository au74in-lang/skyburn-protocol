// Copyright Skyburn Protocol. All Rights Reserved.

#include "Core/SkyburnProtocolDataCatalog.h"
#include "SkyburnProtocol.h"
#include "Engine/DataTable.h"
#include "UObject/ConstructorHelpers.h"

void USkyburnProtocolDataCatalog::EnsureLoaded()
{
	if (bLoaded)
	{
		return;
	}

	LoadDefaults();
	TryLoadTables();
	bLoaded = true;
}

void USkyburnProtocolDataCatalog::LoadDefaults()
{
	Items.Reset();
	Ships.Reset();
	RaidRarities.Reset();
	ProgressionTiers.Reset();
	Planets.Reset();

	auto AddItem = [this](const TCHAR* Id, const TCHAR* Name, ESkyburnProtocolItemCategory Cat, ESkyburnProtocolRaidRarity Rarity,
		ESkyburnProtocolProgressionTier Tier, int32 Stack, int32 Value, float Damage, int32 ShieldBars, bool bRaid,
		int32 Magazine, int32 ArmorTier)
	{
		FSkyburnProtocolItemRow Row;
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
	AddItem(TEXT("scrap"), TEXT("Scrap alloy"), ESkyburnProtocolItemCategory::Material, ESkyburnProtocolRaidRarity::Common, ESkyburnProtocolProgressionTier::Common, 20, 18, 0.f, 0, true, 0, 0);
	AddItem(TEXT("plating"), TEXT("Hull plating"), ESkyburnProtocolItemCategory::Material, ESkyburnProtocolRaidRarity::Common, ESkyburnProtocolProgressionTier::Common, 20, 28, 0.f, 0, true, 0, 0);
	AddItem(TEXT("coolant"), TEXT("Coolant cells"), ESkyburnProtocolItemCategory::Material, ESkyburnProtocolRaidRarity::Uncommon, ESkyburnProtocolProgressionTier::Common, 20, 36, 0.f, 0, true, 0, 0);
	AddItem(TEXT("wafer"), TEXT("Nav wafers"), ESkyburnProtocolItemCategory::Material, ESkyburnProtocolRaidRarity::Uncommon, ESkyburnProtocolProgressionTier::Common, 20, 52, 0.f, 0, true, 0, 0);
	AddItem(TEXT("azure"), TEXT("Azure crystal"), ESkyburnProtocolItemCategory::Material, ESkyburnProtocolRaidRarity::Rare, ESkyburnProtocolProgressionTier::Uncommon, 10, 68, 0.f, 0, true, 0, 0);
	AddItem(TEXT("glyph"), TEXT("Signal glyph"), ESkyburnProtocolItemCategory::Material, ESkyburnProtocolRaidRarity::Rare, ESkyburnProtocolProgressionTier::Uncommon, 10, 74, 0.f, 0, true, 0, 0);
	AddItem(TEXT("coil"), TEXT("Pulse coil"), ESkyburnProtocolItemCategory::Material, ESkyburnProtocolRaidRarity::Epic, ESkyburnProtocolProgressionTier::Epic, 5, 96, 0.f, 0, true, 0, 0);
	AddItem(TEXT("cipher"), TEXT("Drift cipher"), ESkyburnProtocolItemCategory::Material, ESkyburnProtocolRaidRarity::Epic, ESkyburnProtocolProgressionTier::Epic, 5, 110, 0.f, 0, true, 0, 0);
	AddItem(TEXT("relic"), TEXT("Drift relic"), ESkyburnProtocolItemCategory::Quest, ESkyburnProtocolRaidRarity::Legendary, ESkyburnProtocolProgressionTier::Legendary, 1, 190, 0.f, 0, true, 0, 0);
	AddItem(TEXT("voidheart"), TEXT("Voidheart"), ESkyburnProtocolItemCategory::Quest, ESkyburnProtocolRaidRarity::Secret, ESkyburnProtocolProgressionTier::Legendary, 1, 480, 0.f, 0, true, 0, 0);
	AddItem(TEXT("prismseed"), TEXT("Prism seed"), ESkyburnProtocolItemCategory::Quest, ESkyburnProtocolRaidRarity::Secret, ESkyburnProtocolProgressionTier::Legendary, 1, 520, 0.f, 0, true, 0, 0);
	AddItem(TEXT("echomask"), TEXT("Echo mask"), ESkyburnProtocolItemCategory::Quest, ESkyburnProtocolRaidRarity::Secret, ESkyburnProtocolProgressionTier::Legendary, 1, 500, 0.f, 0, true, 0, 0);
	AddItem(TEXT("ammo"), TEXT("Ammo pack"), ESkyburnProtocolItemCategory::Ammo, ESkyburnProtocolRaidRarity::Common, ESkyburnProtocolProgressionTier::Common, 10, 12, 0.f, 0, true, 0, 0);
	AddItem(TEXT("medkit"), TEXT("Medkit"), ESkyburnProtocolItemCategory::Consumable, ESkyburnProtocolRaidRarity::Common, ESkyburnProtocolProgressionTier::Common, 5, 22, 0.f, 0, true, 0, 0);
	AddItem(TEXT("cell"), TEXT("Shield cell"), ESkyburnProtocolItemCategory::Consumable, ESkyburnProtocolRaidRarity::Uncommon, ESkyburnProtocolProgressionTier::Common, 5, 26, 0.f, 0, true, 0, 0);
	AddItem(TEXT("plate"), TEXT("Armor plate"), ESkyburnProtocolItemCategory::Consumable, ESkyburnProtocolRaidRarity::Common, ESkyburnProtocolProgressionTier::Common, 5, 18, 0.f, 0, true, 0, 0);
	AddItem(TEXT("rig-1"), TEXT("Light rig"), ESkyburnProtocolItemCategory::Rig, ESkyburnProtocolRaidRarity::Common, ESkyburnProtocolProgressionTier::Common, 1, 28, 0.f, 1, true, 0, 1);
	AddItem(TEXT("rig-2"), TEXT("Field rig"), ESkyburnProtocolItemCategory::Rig, ESkyburnProtocolRaidRarity::Uncommon, ESkyburnProtocolProgressionTier::Uncommon, 1, 48, 0.f, 2, true, 0, 2);
	AddItem(TEXT("rig-3"), TEXT("Raid rig"), ESkyburnProtocolItemCategory::Rig, ESkyburnProtocolRaidRarity::Rare, ESkyburnProtocolProgressionTier::Uncommon, 1, 72, 0.f, 3, true, 0, 3);
	AddItem(TEXT("rig-4"), TEXT("Heavy rig"), ESkyburnProtocolItemCategory::Rig, ESkyburnProtocolRaidRarity::Epic, ESkyburnProtocolProgressionTier::Epic, 1, 110, 0.f, 4, true, 0, 4);
	AddItem(TEXT("gun-1"), TEXT("Scrap pistol"), ESkyburnProtocolItemCategory::Weapon, ESkyburnProtocolRaidRarity::Common, ESkyburnProtocolProgressionTier::Common, 1, 30, 14.f, 0, true, 8, 0);
	AddItem(TEXT("gun-2"), TEXT("Drift rifle"), ESkyburnProtocolItemCategory::Weapon, ESkyburnProtocolRaidRarity::Uncommon, ESkyburnProtocolProgressionTier::Uncommon, 1, 55, 18.f, 0, true, 12, 0);
	AddItem(TEXT("gun-3"), TEXT("Pulse carbine"), ESkyburnProtocolItemCategory::Weapon, ESkyburnProtocolRaidRarity::Rare, ESkyburnProtocolProgressionTier::Uncommon, 1, 80, 24.f, 0, true, 14, 0);
	AddItem(TEXT("gun-4"), TEXT("Coil lance"), ESkyburnProtocolItemCategory::Weapon, ESkyburnProtocolRaidRarity::Epic, ESkyburnProtocolProgressionTier::Epic, 1, 120, 30.f, 0, true, 16, 0);
	AddItem(TEXT("gun-5"), TEXT("Relic sidearm"), ESkyburnProtocolItemCategory::Weapon, ESkyburnProtocolRaidRarity::Legendary, ESkyburnProtocolProgressionTier::Legendary, 1, 210, 38.f, 0, true, 18, 0);
	AddItem(TEXT("armor-1"), TEXT("Common armor kit"), ESkyburnProtocolItemCategory::Armor, ESkyburnProtocolRaidRarity::Common, ESkyburnProtocolProgressionTier::Common, 1, 34, 0.f, 1, true, 0, 1);
	AddItem(TEXT("armor-2"), TEXT("Uncommon armor kit"), ESkyburnProtocolItemCategory::Armor, ESkyburnProtocolRaidRarity::Uncommon, ESkyburnProtocolProgressionTier::Uncommon, 1, 62, 0.f, 2, true, 0, 2);
	AddItem(TEXT("armor-3"), TEXT("Rare armor kit"), ESkyburnProtocolItemCategory::Armor, ESkyburnProtocolRaidRarity::Rare, ESkyburnProtocolProgressionTier::Uncommon, 1, 88, 0.f, 2, true, 0, 2);
	AddItem(TEXT("armor-4"), TEXT("Epic armor kit"), ESkyburnProtocolItemCategory::Armor, ESkyburnProtocolRaidRarity::Epic, ESkyburnProtocolProgressionTier::Epic, 1, 140, 0.f, 3, true, 0, 3);
	AddItem(TEXT("armor-5"), TEXT("Legendary armor kit"), ESkyburnProtocolItemCategory::Armor, ESkyburnProtocolRaidRarity::Legendary, ESkyburnProtocolProgressionTier::Legendary, 1, 230, 0.f, 4, true, 0, 4);
	AddItem(TEXT("alloy"), TEXT("Refined alloy"), ESkyburnProtocolItemCategory::Material, ESkyburnProtocolRaidRarity::Uncommon, ESkyburnProtocolProgressionTier::Uncommon, 10, 58, 0.f, 0, false, 0, 0);
	AddItem(TEXT("seal"), TEXT("Sealed plate"), ESkyburnProtocolItemCategory::Material, ESkyburnProtocolRaidRarity::Rare, ESkyburnProtocolProgressionTier::Uncommon, 10, 96, 0.f, 0, false, 0, 0);
	AddItem(TEXT("core"), TEXT("Pulse core"), ESkyburnProtocolItemCategory::Material, ESkyburnProtocolRaidRarity::Epic, ESkyburnProtocolProgressionTier::Epic, 5, 150, 0.f, 0, false, 0, 0);
	AddItem(TEXT("pack-1"), TEXT("Field pack"), ESkyburnProtocolItemCategory::Backpack, ESkyburnProtocolRaidRarity::Common, ESkyburnProtocolProgressionTier::Common, 1, 26, 0.f, 0, true, 0, 0);
	AddItem(TEXT("pack-2"), TEXT("Raid pack"), ESkyburnProtocolItemCategory::Backpack, ESkyburnProtocolRaidRarity::Uncommon, ESkyburnProtocolProgressionTier::Uncommon, 1, 48, 0.f, 0, true, 0, 0);
	AddItem(TEXT("pack-3"), TEXT("Drop pack"), ESkyburnProtocolItemCategory::Backpack, ESkyburnProtocolRaidRarity::Epic, ESkyburnProtocolProgressionTier::Epic, 1, 90, 0.f, 0, true, 0, 0);
	AddItem(TEXT("pack-4"), TEXT("Exfil pack"), ESkyburnProtocolItemCategory::Backpack, ESkyburnProtocolRaidRarity::Legendary, ESkyburnProtocolProgressionTier::Legendary, 1, 160, 0.f, 0, true, 0, 0);
	AddItem(TEXT("helm-1"), TEXT("Field helmet"), ESkyburnProtocolItemCategory::Helmet, ESkyburnProtocolRaidRarity::Common, ESkyburnProtocolProgressionTier::Common, 1, 24, 0.f, 0, true, 0, 0);
	AddItem(TEXT("melee-1"), TEXT("Pry bar"), ESkyburnProtocolItemCategory::Melee, ESkyburnProtocolRaidRarity::Common, ESkyburnProtocolProgressionTier::Common, 1, 16, 8.f, 0, true, 0, 0);
	AddItem(TEXT("gadget-1"), TEXT("Signal flare"), ESkyburnProtocolItemCategory::Gadget, ESkyburnProtocolRaidRarity::Common, ESkyburnProtocolProgressionTier::Common, 1, 14, 0.f, 0, true, 0, 0);
	AddItem(TEXT("chip-1k"), TEXT("Casino chip 1K"), ESkyburnProtocolItemCategory::Currency, ESkyburnProtocolRaidRarity::Common, ESkyburnProtocolProgressionTier::Common, 100, 1000, 0.f, 0, false, 0, 0);
	AddItem(TEXT("chip-5k"), TEXT("Casino chip 5K"), ESkyburnProtocolItemCategory::Currency, ESkyburnProtocolRaidRarity::Common, ESkyburnProtocolProgressionTier::Common, 100, 5000, 0.f, 0, false, 0, 0);
	AddItem(TEXT("chip-10k"), TEXT("Casino chip 10K"), ESkyburnProtocolItemCategory::Currency, ESkyburnProtocolRaidRarity::Uncommon, ESkyburnProtocolProgressionTier::Common, 100, 10000, 0.f, 0, false, 0, 0);
	AddItem(TEXT("chip-25k"), TEXT("Casino chip 25K"), ESkyburnProtocolItemCategory::Currency, ESkyburnProtocolRaidRarity::Uncommon, ESkyburnProtocolProgressionTier::Uncommon, 100, 25000, 0.f, 0, false, 0, 0);
	AddItem(TEXT("chip-50k"), TEXT("Casino chip 50K"), ESkyburnProtocolItemCategory::Currency, ESkyburnProtocolRaidRarity::Rare, ESkyburnProtocolProgressionTier::Uncommon, 100, 50000, 0.f, 0, false, 0, 0);
	AddItem(TEXT("chip-100k"), TEXT("Casino chip 100K"), ESkyburnProtocolItemCategory::Currency, ESkyburnProtocolRaidRarity::Epic, ESkyburnProtocolProgressionTier::Epic, 100, 100000, 0.f, 0, false, 0, 0);

	auto AddShip = [this](ESkyburnProtocolShipId Id, const TCHAR* Name, ESkyburnProtocolProgressionTier Tier, float Speed, float Accel,
		float Handling, float Hull, float Shield, int32 Cargo, bool bWeapons, float WeaponDamage, float Startup, int32 Price, float Boost)
	{
		FSkyburnProtocolShipRow Row;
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
	AddShip(ESkyburnProtocolShipId::LoanSkiff, TEXT("Loan Skiff"), ESkyburnProtocolProgressionTier::Common, 5200.f, 3800.f, 1.00f, 100.f, 70.f, 6, false, 0.f, 4.8f, 0, 10000.f);
	AddShip(ESkyburnProtocolShipId::Needlewake, TEXT("Needlewake"), ESkyburnProtocolProgressionTier::Uncommon, 6800.f, 4800.f, 1.25f, 82.f, 58.f, 4, true, 16.f, 3.6f, 180, 11800.f);
	AddShip(ESkyburnProtocolShipId::Keelrunner, TEXT("Keelrunner"), ESkyburnProtocolProgressionTier::Epic, 5200.f, 3800.f, 1.00f, 100.f, 70.f, 6, true, 14.f, 4.4f, 240, 10000.f);
	AddShip(ESkyburnProtocolShipId::Holdfast, TEXT("Holdfast"), ESkyburnProtocolProgressionTier::Legendary, 4200.f, 3000.f, 0.82f, 140.f, 96.f, 10, true, 15.f, 5.4f, 340, 8400.f);

	auto AddRarity = [this](ESkyburnProtocolRaidRarity Rarity, const TCHAR* Name, FLinearColor Color, float Weight)
	{
		FSkyburnProtocolRarityRow Row;
		Row.RaidRarity = Rarity;
		Row.DisplayName = FText::FromString(Name);
		Row.Color = Color;
		Row.DropWeight = Weight;
		RaidRarities.Add(Row);
	};

	// Normal loot roll from version-3-stable, stored as weights out of 1000.
	AddRarity(ESkyburnProtocolRaidRarity::Common, TEXT("Common"), FLinearColor(0.85f, 0.87f, 0.89f), 540.f);
	AddRarity(ESkyburnProtocolRaidRarity::Uncommon, TEXT("Uncommon"), FLinearColor(0.36f, 0.81f, 0.42f), 260.f);
	AddRarity(ESkyburnProtocolRaidRarity::Rare, TEXT("Rare"), FLinearColor(0.29f, 0.64f, 1.f), 120.f);
	AddRarity(ESkyburnProtocolRaidRarity::Epic, TEXT("Epic"), FLinearColor(0.71f, 0.42f, 1.f), 60.f);
	AddRarity(ESkyburnProtocolRaidRarity::Legendary, TEXT("Legendary"), FLinearColor(1.f, 0.70f, 0.28f), 18.f);
	AddRarity(ESkyburnProtocolRaidRarity::Secret, TEXT("Secret"), FLinearColor(1.f, 0.30f, 0.43f), 2.f);

	auto AddTier = [this](ESkyburnProtocolProgressionTier Tier, const TCHAR* Name, int32 Rank)
	{
		FSkyburnProtocolTierRow Row;
		Row.Tier = Tier;
		Row.DisplayName = FText::FromString(Name);
		Row.Rank = Rank;
		ProgressionTiers.Add(Row);
	};

	AddTier(ESkyburnProtocolProgressionTier::Common, TEXT("Common"), 0);
	AddTier(ESkyburnProtocolProgressionTier::Uncommon, TEXT("Uncommon"), 1);
	AddTier(ESkyburnProtocolProgressionTier::Epic, TEXT("Epic"), 2);
	AddTier(ESkyburnProtocolProgressionTier::Legendary, TEXT("Legendary"), 3);

	auto AddPlanet = [this](ESkyburnProtocolPlanet Planet, const TCHAR* Name, const TCHAR* Summary, const TCHAR* Map, bool bSafe, bool bRaid)
	{
		FSkyburnProtocolPlanetInfo Info;
		Info.Planet = Planet;
		Info.DisplayName = FText::FromString(Name);
		Info.Summary = FText::FromString(Summary);
		Info.MapName = FName(Map);
		Info.bSafeZone = bSafe;
		Info.bRaidInstance = bRaid;
		Planets.Add(Info);
	};

	AddPlanet(ESkyburnProtocolPlanet::Haven, TEXT("Haven"), TEXT("Safe spawn. Casino, cosmetics, and quests. No combat."), TEXT("/Game/Maps/L_Haven_Island"), true, false);
	AddPlanet(ESkyburnProtocolPlanet::Homestead, TEXT("Homestead"), TEXT("Claim a plot, upgrade a home, research, and earn business income. Can be raided."), TEXT("/Game/Maps/L_Homestead"), false, false);
	AddPlanet(ESkyburnProtocolPlanet::Ashwake, TEXT("Ashwake"), TEXT("Raid planet. Loot, fight Skyburns, hack vaults, and extract in your ship."), TEXT("/Game/Maps/L_Ashwake"), false, true);
}

void USkyburnProtocolDataCatalog::TryLoadTables()
{
	if (UDataTable* ItemTable = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Items.DT_Items")))
	{
		TArray<FSkyburnProtocolItemRow*> Rows;
		ItemTable->GetAllRows<FSkyburnProtocolItemRow>(TEXT("SkyburnProtocolItems"), Rows);
		if (Rows.Num() > 0)
		{
			Items.Reset();
			for (FSkyburnProtocolItemRow* Row : Rows)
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
		TArray<FSkyburnProtocolShipRow*> Rows;
		ShipTable->GetAllRows<FSkyburnProtocolShipRow>(TEXT("SkyburnProtocolShips"), Rows);
		if (Rows.Num() > 0)
		{
			Ships.Reset();
			for (FSkyburnProtocolShipRow* Row : Rows)
			{
				if (Row)
				{
					Ships.Add(*Row);
				}
			}
		}
	}

	auto EnsureItem = [this](const TCHAR* Id, const TCHAR* Name, ESkyburnProtocolItemCategory Cat, int32 Stack, int32 Value, int32 Bars, int32 ArmorTier)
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
		Row.ArmorTier = ArmorTier;
		Row.bRaidLoot = true;
		Items.Add(Row);
	};
	EnsureItem(TEXT("plate"), TEXT("Armor plate"), ESkyburnProtocolItemCategory::Consumable, 5, 18, 0, 0);
	EnsureItem(TEXT("rig-1"), TEXT("Light rig"), ESkyburnProtocolItemCategory::Rig, 1, 28, 1, 1);
	EnsureItem(TEXT("rig-2"), TEXT("Field rig"), ESkyburnProtocolItemCategory::Rig, 1, 48, 2, 2);
	EnsureItem(TEXT("rig-3"), TEXT("Raid rig"), ESkyburnProtocolItemCategory::Rig, 1, 72, 3, 3);
	EnsureItem(TEXT("rig-4"), TEXT("Heavy rig"), ESkyburnProtocolItemCategory::Rig, 1, 110, 4, 4);
	EnsureItem(TEXT("pack-1"), TEXT("Field pack"), ESkyburnProtocolItemCategory::Backpack, 1, 26, 0, 0);
	EnsureItem(TEXT("pack-2"), TEXT("Raid pack"), ESkyburnProtocolItemCategory::Backpack, 1, 48, 0, 0);
	EnsureItem(TEXT("pack-3"), TEXT("Drop pack"), ESkyburnProtocolItemCategory::Backpack, 1, 90, 0, 0);
	EnsureItem(TEXT("pack-4"), TEXT("Exfil pack"), ESkyburnProtocolItemCategory::Backpack, 1, 160, 0, 0);
	EnsureItem(TEXT("helm-1"), TEXT("Field helmet"), ESkyburnProtocolItemCategory::Helmet, 1, 24, 0, 0);
	EnsureItem(TEXT("melee-1"), TEXT("Pry bar"), ESkyburnProtocolItemCategory::Melee, 1, 16, 0, 0);
	EnsureItem(TEXT("gadget-1"), TEXT("Signal flare"), ESkyburnProtocolItemCategory::Gadget, 1, 14, 0, 0);
	EnsureItem(TEXT("chip-1k"), TEXT("Casino chip 1K"), ESkyburnProtocolItemCategory::Currency, 100, 1000, 0, 0);
	EnsureItem(TEXT("chip-5k"), TEXT("Casino chip 5K"), ESkyburnProtocolItemCategory::Currency, 100, 5000, 0, 0);
	EnsureItem(TEXT("chip-10k"), TEXT("Casino chip 10K"), ESkyburnProtocolItemCategory::Currency, 100, 10000, 0, 0);
	EnsureItem(TEXT("chip-25k"), TEXT("Casino chip 25K"), ESkyburnProtocolItemCategory::Currency, 100, 25000, 0, 0);
	EnsureItem(TEXT("chip-50k"), TEXT("Casino chip 50K"), ESkyburnProtocolItemCategory::Currency, 100, 50000, 0, 0);
	EnsureItem(TEXT("chip-100k"), TEXT("Casino chip 100K"), ESkyburnProtocolItemCategory::Currency, 100, 100000, 0, 0);

	UE_LOG(LogSkyburnProtocol, Log, TEXT("Data catalog loaded: %d items, %d ships"), Items.Num(), Ships.Num());
}

const FSkyburnProtocolItemRow* USkyburnProtocolDataCatalog::FindItem(FName ItemId) const
{
	return Items.FindByPredicate([ItemId](const FSkyburnProtocolItemRow& Row) { return Row.ItemId == ItemId; });
}

const FSkyburnProtocolShipRow* USkyburnProtocolDataCatalog::FindShip(ESkyburnProtocolShipId ShipId) const
{
	return Ships.FindByPredicate([ShipId](const FSkyburnProtocolShipRow& Row) { return Row.ShipId == ShipId; });
}

const FSkyburnProtocolRarityRow* USkyburnProtocolDataCatalog::FindRaidRarity(ESkyburnProtocolRaidRarity Rarity) const
{
	return RaidRarities.FindByPredicate([Rarity](const FSkyburnProtocolRarityRow& Row) { return Row.RaidRarity == Rarity; });
}

const FSkyburnProtocolPlanetInfo* USkyburnProtocolDataCatalog::FindPlanet(ESkyburnProtocolPlanet Planet) const
{
	return Planets.FindByPredicate([Planet](const FSkyburnProtocolPlanetInfo& Info) { return Info.Planet == Planet; });
}

float USkyburnProtocolDataCatalog::GetHitZoneMultiplier(ESkyburnProtocolHitZone Zone)
{
	switch (Zone)
	{
	case ESkyburnProtocolHitZone::Head: return SkyburnProtocolConstants::HeadDamageMultiplier;
	case ESkyburnProtocolHitZone::Limb: return SkyburnProtocolConstants::LimbDamageMultiplier;
	case ESkyburnProtocolHitZone::Chest:
	default: return SkyburnProtocolConstants::ChestDamageMultiplier;
	}
}

float USkyburnProtocolDataCatalog::GetEngineStartupSeconds(ESkyburnProtocolProgressionTier Tier)
{
	(void)Tier;
	return 4.8f;
}
