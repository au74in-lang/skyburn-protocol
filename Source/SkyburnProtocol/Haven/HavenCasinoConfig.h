// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Haven/HavenTypes.h"

/** Loads Haven casino limits from Content/Data/HavenCasino.json, with built-in defaults. */
class SKYBURNPROTOCOL_API FHavenCasinoConfig
{
public:
	static const FHavenCasinoConfigData& Get();
	static void Reload();

	static int32 DailyWagerCap();
	static int32 MaxBetPerPlay();
	static int32 MaxBetForGame(ESkyburnProtocolCasinoGame Game);
	static int32 SlotsMaxBetPerSpin();
	static bool IsSlotsMaxBetEnabled();
	static const TArray<int32>& BetDenominations();
	static const TArray<int32>& BetDenominationsForGame(ESkyburnProtocolCasinoGame Game);
	static bool IsAllowedBetAmount(int32 Amount, ESkyburnProtocolCasinoGame Game);
	static int32 ClampBetToRules(int32 Amount, ESkyburnProtocolCasinoGame Game);
	static const FHavenBlackjackSideBetConfig& BlackjackSideBets();
	static bool IsAllowedSideBetAmount(int32 Amount);
	static const FHavenSideBetDef* FindSideBet(FName Id);
	static TArray<FHavenSideBetDef> EnabledSideBets(bool bIncludeInsurance);
	static float SideBetOdds(FName BetId, FName Outcome);

private:
	static void EnsureLoaded();
	static const FHavenGameBetRules& RulesFor(ESkyburnProtocolCasinoGame Game);
	static FHavenCasinoConfigData Cached;
	static bool bLoaded;
};
