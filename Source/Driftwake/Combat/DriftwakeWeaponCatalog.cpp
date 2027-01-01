// Copyright Driftwake. All Rights Reserved.

#include "Combat/DriftwakeWeaponCatalog.h"
#include "Loot/DriftwakeEconomyCatalog.h"
#include "Engine/DataTable.h"

namespace
{
	FDriftwakeWeaponStats MakeGun(const TCHAR* Id, float Damage, int32 Mag, EDriftwakeFireMode Mode,
		float Hip, float ADS, float Pitch, float Yaw, float Speed)
	{
		FDriftwakeWeaponStats Stats;
		Stats.ItemId = FName(Id);
		Stats.Damage = Damage;
		Stats.MagazineSize = Mag;
		Stats.FireMode = Mode;
		Stats.HipSpreadDegrees = Hip;
		Stats.ADSSpreadDegrees = ADS;
		Stats.RecoilPitch = Pitch;
		Stats.RecoilYaw = Yaw;
		Stats.ProjectileSpeed = Speed;
		Stats.Range = (Mode == EDriftwakeFireMode::Projectile) ? 9000.f : 12000.f;
		Stats.NoiseRange = 4200.f;
		return Stats;
	}

	FDriftwakeWeaponStats LookupBuiltin(FName ItemId)
	{
		if (ItemId == TEXT("gun-2"))
		{
			return MakeGun(TEXT("gun-2"), 18.f, 12, EDriftwakeFireMode::Hitscan, 2.1f, 0.38f, 0.95f, 0.22f, 0.f);
		}
		if (ItemId == TEXT("gun-3"))
		{
			return MakeGun(TEXT("gun-3"), 24.f, 14, EDriftwakeFireMode::Hitscan, 1.8f, 0.32f, 1.05f, 0.26f, 0.f);
		}
		if (ItemId == TEXT("gun-4"))
		{
			return MakeGun(TEXT("gun-4"), 30.f, 16, EDriftwakeFireMode::Projectile, 1.4f, 0.22f, 1.2f, 0.18f, 22000.f);
		}
		if (ItemId == TEXT("gun-5"))
		{
			return MakeGun(TEXT("gun-5"), 38.f, 18, EDriftwakeFireMode::Hitscan, 1.6f, 0.28f, 1.35f, 0.3f, 0.f);
		}
		return MakeGun(TEXT("gun-1"), 14.f, 8, EDriftwakeFireMode::Hitscan, 2.6f, 0.55f, 0.72f, 0.24f, 0.f);
	}
}

float FDriftwakeWeaponCatalog::FootFireDelay(int32 ShipWeaponResearchRank)
{
	return FMath::Max(0.09f, 0.18f - static_cast<float>(ShipWeaponResearchRank) * 0.018f);
}

FDriftwakeWeaponStats FDriftwakeWeaponCatalog::GetStats(FName ItemId, int32 GunsResearchRank, int32 ShipWeaponResearchRank)
{
	FDriftwakeWeaponStats Stats = LookupBuiltin(ItemId.IsNone() ? FName(TEXT("gun-1")) : ItemId);

	if (UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Weapons.DT_Weapons")))
	{
		if (const FDriftwakeItemRow* Row = Table->FindRow<FDriftwakeItemRow>(Stats.ItemId, TEXT("DriftwakeWeapons"), false))
		{
			if (Row->Damage > 0.f)
			{
				Stats.Damage = Row->Damage;
			}
			if (Row->MagazineSize > 0)
			{
				Stats.MagazineSize = Row->MagazineSize;
			}
		}
	}

	Stats.Damage += 2.f * static_cast<float>(FMath::Max(0, GunsResearchRank));
	Stats.FireDelay = FootFireDelay(ShipWeaponResearchRank);
	return Stats;
}

FDriftwakeCasinoPayoutRow FDriftwakeWeaponCatalog::GetCasinoPayouts(EDriftwakeCasinoGame Game, const UObject* WorldContext)
{
	if (UDriftwakeEconomyCatalog* Catalog = UDriftwakeEconomyCatalog::Get(WorldContext))
	{
		if (const FDriftwakeCasinoPayoutRow* Found = Catalog->FindCasino(Game))
		{
			return *Found;
		}
	}

	FDriftwakeCasinoPayoutRow Row;
	Row.Game = Game;
	Row.BetLow = 10;
	Row.BetHigh = 25;
	switch (Game)
	{
	case EDriftwakeCasinoGame::Slots:
		Row.PrimaryPayout = 8.f;
		Row.SecondaryPayout = 16.f;
		Row.TertiaryPayout = 1.5f;
		break;
	case EDriftwakeCasinoGame::Blackjack:
		Row.PrimaryPayout = 2.f;
		Row.SecondaryPayout = 2.5f;
		Row.TertiaryPayout = 1.f;
		break;
	case EDriftwakeCasinoGame::Dice:
		Row.PrimaryPayout = 2.f;
		Row.SecondaryPayout = 4.f;
		break;
	case EDriftwakeCasinoGame::Roulette:
	default:
		Row.PrimaryPayout = 2.f;
		Row.SecondaryPayout = 14.f;
		break;
	}
	return Row;
}
