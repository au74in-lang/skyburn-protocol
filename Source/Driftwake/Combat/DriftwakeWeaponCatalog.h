// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Combat/DriftwakeWeaponTypes.h"

/** Built-in gun feel. Loads /Game/Data/DT_Weapons when that table exists. */
struct DRIFTWAKE_API FDriftwakeWeaponCatalog
{
	static FDriftwakeWeaponStats GetStats(FName ItemId, int32 GunsResearchRank, int32 ShipWeaponResearchRank);
	static FDriftwakeCasinoPayoutRow GetCasinoPayouts(EDriftwakeCasinoGame Game, const UObject* WorldContext = nullptr);
	static float FootFireDelay(int32 ShipWeaponResearchRank);
};
