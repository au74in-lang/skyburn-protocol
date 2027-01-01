// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Core/SkyburnProtocolTypes.h"
#include "SkyburnProtocolDataCatalog.generated.h"

class UDataTable;

/**
 * Runtime catalog. Uses DataTables from /Game/Data when present,
 * otherwise falls back to built-in defaults so Play works before assets exist.
 */
UCLASS()
class SKYBURNPROTOCOL_API USkyburnProtocolDataCatalog : public UObject
{
	GENERATED_BODY()

public:
	void EnsureLoaded();

	const FSkyburnProtocolItemRow* FindItem(FName ItemId) const;
	const FSkyburnProtocolShipRow* FindShip(ESkyburnProtocolShipId ShipId) const;
	const FSkyburnProtocolRarityRow* FindRaidRarity(ESkyburnProtocolRaidRarity Rarity) const;
	const FSkyburnProtocolPlanetInfo* FindPlanet(ESkyburnProtocolPlanet Planet) const;

	const TArray<FSkyburnProtocolItemRow>& GetItems() const { return Items; }
	const TArray<FSkyburnProtocolShipRow>& GetShips() const { return Ships; }
	const TArray<FSkyburnProtocolPlanetInfo>& GetPlanets() const { return Planets; }

	static float GetHitZoneMultiplier(ESkyburnProtocolHitZone Zone);
	static float GetEngineStartupSeconds(ESkyburnProtocolProgressionTier Tier);

private:
	void LoadDefaults();
	void TryLoadTables();

	UPROPERTY()
	TArray<FSkyburnProtocolItemRow> Items;

	UPROPERTY()
	TArray<FSkyburnProtocolShipRow> Ships;

	UPROPERTY()
	TArray<FSkyburnProtocolRarityRow> RaidRarities;

	UPROPERTY()
	TArray<FSkyburnProtocolTierRow> ProgressionTiers;

	UPROPERTY()
	TArray<FSkyburnProtocolPlanetInfo> Planets;

	bool bLoaded = false;
};
