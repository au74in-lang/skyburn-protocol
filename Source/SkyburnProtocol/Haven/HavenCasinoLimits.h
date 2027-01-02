// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include <algorithm>

/** Pure casino limit and walk-away helpers. Safe to compile outside Unreal for rule tests. */
namespace HavenCasinoLimits
{
	constexpr int DailyWagerCap = 1000000;
	constexpr int GeneralMaxBet = 50000;
	constexpr int BlackjackHandMax = 100000;
	constexpr int RouletteSpotMax = 100000;
	constexpr int SideBetMax = 50000;

	inline bool ExceedsDailyCap(int AlreadyWagered, int Amount, int Cap = DailyWagerCap)
	{
		return Cap > 0 && AlreadyWagered + Amount > Cap;
	}

	inline bool ExceedsSpotOrHand(int AlreadyOnSpot, int Amount, int Cap)
	{
		return Cap > 0 && AlreadyOnSpot + Amount > Cap;
	}

	inline int BlackjackWalkAwayCredit(int HandValue, int DealerValue, int Bet, bool bFromSplit, int CardCount)
	{
		if (HandValue > 21)
		{
			return 0;
		}
		if (DealerValue > 21 || HandValue > DealerValue)
		{
			const bool bNatural = !bFromSplit && HandValue == 21 && CardCount == 2;
			return bNatural ? (Bet * 5) / 2 : Bet * 2;
		}
		if (HandValue == DealerValue)
		{
			return Bet;
		}
		return 0;
	}

	inline int SlotsCredit(int A, int B, int C, int Bet)
	{
		if (A == B && B == C)
		{
			return Bet * (A == 3 ? 16 : 8);
		}
		if (A == B || B == C || A == C)
		{
			return (Bet * 3) / 2;
		}
		return 0;
	}

	inline int DiceCredit(int Total, int Choice, int Bet)
	{
		if (Choice == 0 && Total <= 6) return Bet * 2;
		if (Choice == 1 && Total >= 8) return Bet * 2;
		if (Choice == 2 && Total == 7) return Bet * 5;
		return 0;
	}
}
