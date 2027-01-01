// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Combat/SkyburnProtocolWeaponTypes.h"

/** Built-in gun feel. Loads /Game/Data/DT_Weapons when that table exists. */
struct SKYBURNPROTOCOL_API FSkyburnProtocolWeaponCatalog
{
	static FSkyburnProtocolWeaponStats GetStats(FName ItemId, int32 GunsResearchRank, int32 ShipWeaponResearchRank);
	static FSkyburnProtocolCasinoPayoutRow GetCasinoPayouts(ESkyburnProtocolCasinoGame Game, const UObject* WorldContext = nullptr);
	static float FootFireDelay(int32 ShipWeaponResearchRank);
};
