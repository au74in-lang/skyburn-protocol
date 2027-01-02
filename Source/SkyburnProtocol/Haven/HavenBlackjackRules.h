// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Haven/HavenCasinoConfig.h"

struct FHavenCard
{
	int32 Rank = 1;
	int32 Suit = 0;
};

namespace HavenBlackjackRules
{
	inline FHavenCard DrawCard()
	{
		FHavenCard Card;
		Card.Rank = FMath::RandRange(1, 13);
		Card.Suit = FMath::RandRange(0, 3);
		return Card;
	}

	inline bool IsRed(int32 Suit) { return Suit == 0 || Suit == 1; }
	inline bool IsQueenHearts(const FHavenCard& Card) { return Card.Rank == 12 && Card.Suit == 0; }
	inline int32 FaceValue(int32 Rank) { return Rank == 1 ? 11 : FMath::Min(Rank, 10); }

	inline int32 BestTotal(const TArray<int32>& Ranks)
	{
		int32 Total = 0;
		int32 Aces = 0;
		for (const int32 Rank : Ranks)
		{
			if (Rank == 1) { ++Aces; Total += 11; }
			else { Total += FMath::Min(Rank, 10); }
		}
		while (Total > 21 && Aces > 0) { Total -= 10; --Aces; }
		return Total;
	}

	inline bool IsBlackjack(const FHavenCard& A, const FHavenCard& B)
	{
		return BestTotal({ A.Rank, B.Rank }) == 21;
	}

	inline bool DealerShouldHit(const TArray<int32>& Ranks)
	{
		// S17: draw on 16 or less, including soft 16. Stand on every 17, including soft 17.
		return BestTotal(Ranks) < 17;
	}

	inline bool IsTenValue(int32 Rank)
	{
		return Rank >= 10;
	}

	inline bool CanSplitRanks(int32 RankA, int32 RankB)
	{
		return RankA == RankB || (IsTenValue(RankA) && IsTenValue(RankB));
	}

	inline bool IsStraight(int32 R0, int32 R1, int32 R2)
	{
		TArray<int32> Ranks = { R0, R1, R2 };
		Ranks.Sort();
		if (Ranks[1] == Ranks[0] + 1 && Ranks[2] == Ranks[1] + 1) return true;
		return Ranks[0] == 1 && Ranks[1] == 12 && Ranks[2] == 13;
	}

	inline bool Is678(int32 R0, int32 R1, int32 R2)
	{
		TArray<int32> Ranks = { R0, R1, R2 };
		Ranks.Sort();
		return Ranks[0] == 6 && Ranks[1] == 7 && Ranks[2] == 8;
	}

	inline bool AllSuited(const FHavenCard& A, const FHavenCard& B, const FHavenCard& C)
	{
		return A.Suit == B.Suit && B.Suit == C.Suit;
	}

	inline FName PerfectPairsOutcome(const FHavenCard& A, const FHavenCard& B)
	{
		if (A.Rank != B.Rank) return NAME_None;
		if (A.Suit == B.Suit) return TEXT("perfect");
		if (IsRed(A.Suit) == IsRed(B.Suit)) return TEXT("colored");
		return TEXT("mixed");
	}

	inline FName TwentyOnePlusThreeOutcome(const FHavenCard& A, const FHavenCard& B, const FHavenCard& Up)
	{
		const bool bTrips = A.Rank == B.Rank && B.Rank == Up.Rank;
		const bool bFlush = AllSuited(A, B, Up);
		const bool bStraight = IsStraight(A.Rank, B.Rank, Up.Rank);
		if (bTrips && bFlush) return TEXT("suitedTrips");
		if (bStraight && bFlush) return TEXT("straightFlush");
		if (bTrips) return TEXT("trips");
		if (bStraight) return TEXT("straight");
		if (bFlush) return TEXT("flush");
		return NAME_None;
	}

	inline FName LuckyLadiesOutcome(const FHavenCard& A, const FHavenCard& B, bool bDealerBlackjack)
	{
		if (BestTotal({ A.Rank, B.Rank }) != 20) return NAME_None;
		if (IsQueenHearts(A) && IsQueenHearts(B))
		{
			return bDealerBlackjack ? TEXT("queenHeartsDealerBJ") : TEXT("queenHearts");
		}
		if (A.Rank == B.Rank) return TEXT("matched20");
		if (A.Suit == B.Suit) return TEXT("suited20");
		return TEXT("any20");
	}

	inline FName RoyalMatchOutcome(const FHavenCard& A, const FHavenCard& B)
	{
		if (A.Suit != B.Suit) return NAME_None;
		const bool bKQ = (A.Rank == 13 && B.Rank == 12) || (A.Rank == 12 && B.Rank == 13);
		return bKQ ? TEXT("suitedKQ") : TEXT("suited");
	}

	inline float MatchTheDealerOdds(const FHavenCard& Player, const FHavenCard& Up)
	{
		if (Player.Rank != Up.Rank) return 0.f;
		return FHavenCasinoConfig::SideBetOdds(TEXT("matchTheDealer"), Player.Suit == Up.Suit ? TEXT("suited") : TEXT("nonSuited"));
	}

	inline FName LuckyLuckyOutcome(const FHavenCard& A, const FHavenCard& B, const FHavenCard& Up)
	{
		const bool bSuited = AllSuited(A, B, Up);
		if (A.Rank == 7 && B.Rank == 7 && Up.Rank == 7) return bSuited ? TEXT("777suited") : TEXT("777mixed");
		if (Is678(A.Rank, B.Rank, Up.Rank)) return bSuited ? TEXT("678suited") : TEXT("678mixed");
		const int32 Total = BestTotal({ A.Rank, B.Rank, Up.Rank });
		if (Total == 21) return bSuited ? TEXT("suited21") : TEXT("total21");
		if (Total == 19 || Total == 20) return TEXT("total1920");
		return NAME_None;
	}

	inline FName Hot3Outcome(const FHavenCard& A, const FHavenCard& B, const FHavenCard& Up)
	{
		if (A.Rank == 7 && B.Rank == 7 && Up.Rank == 7) return TEXT("777");
		const bool bSuited = AllSuited(A, B, Up);
		const int32 Total = BestTotal({ A.Rank, B.Rank, Up.Rank });
		if (Total == 21) return bSuited ? TEXT("suited21") : TEXT("total21");
		if (Total == 20) return bSuited ? TEXT("suited20") : TEXT("total20");
		if (Total == 19) return TEXT("total19");
		return NAME_None;
	}

	inline FName BusterOutcome(int32 DealerCards)
	{
		if (DealerCards >= 8) return TEXT("bust8");
		if (DealerCards == 7) return TEXT("bust7");
		if (DealerCards == 6) return TEXT("bust6");
		if (DealerCards == 5) return TEXT("bust5");
		if (DealerCards == 4) return TEXT("bust4");
		if (DealerCards == 3) return TEXT("bust3");
		return NAME_None;
	}

	inline int32 CreditFromOdds(int32 Stake, float OddsToOne)
	{
		return OddsToOne > 0.f ? Stake + FMath::RoundToInt(Stake * OddsToOne) : 0;
	}
}
