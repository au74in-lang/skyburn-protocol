// Copyright Skyburn Protocol. All Rights Reserved.

#include "Combat/SkyburnProtocolWeaponCatalog.h"
#include "Loot/SkyburnProtocolEconomyCatalog.h"
#include "Engine/DataTable.h"

namespace
{
	FSkyburnProtocolWeaponStats MakeGun(const TCHAR* Id, float Damage, int32 Mag, ESkyburnProtocolFireMode Mode,
		float Hip, float ADS, float Pitch, float Yaw, float Speed)
	{
		FSkyburnProtocolWeaponStats Stats;
		Stats.ItemId = FName(Id);
		Stats.Damage = Damage;
		Stats.MagazineSize = Mag;
		Stats.FireMode = Mode;
		Stats.HipSpreadDegrees = Hip;
		Stats.ADSSpreadDegrees = ADS;
		Stats.RecoilPitch = Pitch;
		Stats.RecoilYaw = Yaw;
		Stats.ProjectileSpeed = Speed;
		Stats.Range = (Mode == ESkyburnProtocolFireMode::Projectile) ? 9000.f : 12000.f;
		Stats.NoiseRange = 4200.f;
		return Stats;
	}

	FSkyburnProtocolWeaponStats LookupBuiltin(FName ItemId)
	{
		if (ItemId == TEXT("gun-2"))
		{
			return MakeGun(TEXT("gun-2"), 18.f, 12, ESkyburnProtocolFireMode::Hitscan, 2.1f, 0.38f, 0.95f, 0.22f, 0.f);
		}
		if (ItemId == TEXT("gun-3"))
		{
			return MakeGun(TEXT("gun-3"), 24.f, 14, ESkyburnProtocolFireMode::Hitscan, 1.8f, 0.32f, 1.05f, 0.26f, 0.f);
		}
		if (ItemId == TEXT("gun-4"))
		{
			return MakeGun(TEXT("gun-4"), 30.f, 16, ESkyburnProtocolFireMode::Projectile, 1.4f, 0.22f, 1.2f, 0.18f, 22000.f);
		}
		if (ItemId == TEXT("gun-5"))
		{
			return MakeGun(TEXT("gun-5"), 38.f, 18, ESkyburnProtocolFireMode::Hitscan, 1.6f, 0.28f, 1.35f, 0.3f, 0.f);
		}
		return MakeGun(TEXT("gun-1"), 14.f, 8, ESkyburnProtocolFireMode::Hitscan, 2.6f, 0.55f, 0.72f, 0.24f, 0.f);
	}
}

float FSkyburnProtocolWeaponCatalog::FootFireDelay(int32 ShipWeaponResearchRank)
{
	return FMath::Max(0.09f, 0.18f - static_cast<float>(ShipWeaponResearchRank) * 0.018f);
}

FSkyburnProtocolWeaponStats FSkyburnProtocolWeaponCatalog::GetStats(FName ItemId, int32 GunsResearchRank, int32 ShipWeaponResearchRank)
{
	FSkyburnProtocolWeaponStats Stats = LookupBuiltin(ItemId.IsNone() ? FName(TEXT("gun-1")) : ItemId);

	if (UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/Data/DT_Weapons.DT_Weapons")))
	{
		if (const FSkyburnProtocolItemRow* Row = Table->FindRow<FSkyburnProtocolItemRow>(Stats.ItemId, TEXT("SkyburnProtocolWeapons"), false))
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

FSkyburnProtocolCasinoPayoutRow FSkyburnProtocolWeaponCatalog::GetCasinoPayouts(ESkyburnProtocolCasinoGame Game, const UObject* WorldContext)
{
	if (USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(WorldContext))
	{
		if (const FSkyburnProtocolCasinoPayoutRow* Found = Catalog->FindCasino(Game))
		{
			return *Found;
		}
	}

	FSkyburnProtocolCasinoPayoutRow Row;
	Row.Game = Game;
	Row.BetLow = 10;
	Row.BetHigh = 25;
	switch (Game)
	{
	case ESkyburnProtocolCasinoGame::Slots:
		Row.PrimaryPayout = 8.f;
		Row.SecondaryPayout = 16.f;
		Row.TertiaryPayout = 1.5f;
		break;
	case ESkyburnProtocolCasinoGame::Blackjack:
		Row.PrimaryPayout = 2.f;
		Row.SecondaryPayout = 2.5f;
		Row.TertiaryPayout = 1.f;
		break;
	case ESkyburnProtocolCasinoGame::Dice:
		Row.PrimaryPayout = 2.f;
		Row.SecondaryPayout = 4.f;
		break;
	case ESkyburnProtocolCasinoGame::Roulette:
	default:
		Row.PrimaryPayout = 2.f;
		Row.SecondaryPayout = 14.f;
		break;
	}
	return Row;
}
