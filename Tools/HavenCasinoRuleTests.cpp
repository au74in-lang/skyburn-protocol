// Standalone rule check for Haven casino limits and walk-away payouts.
// Build: g++ -std=c++17 Tools/HavenCasinoRuleTests.cpp -I Source/SkyburnProtocol -o /tmp/haven_casino_rule_tests

#include "Haven/HavenCasinoLimits.h"
#include <cstdio>
#include <cstdlib>

static int Failures = 0;

static void Expect(bool bOk, const char* Name)
{
	if (!bOk)
	{
		std::printf("FAIL %s\n", Name);
		++Failures;
	}
}

int main()
{
	Expect(HavenCasinoLimits::DailyWagerCap == 1000000, "daily cap");
	Expect(HavenCasinoLimits::GeneralMaxBet == 50000, "general max");
	Expect(HavenCasinoLimits::BlackjackHandMax == 100000, "blackjack max");
	Expect(HavenCasinoLimits::RouletteSpotMax == 100000, "roulette max");
	Expect(HavenCasinoLimits::SideBetMax == 50000, "side bet max");
	Expect(!HavenCasinoLimits::ExceedsDailyCap(999000, 1000), "daily under");
	Expect(HavenCasinoLimits::ExceedsDailyCap(999000, 5000), "daily over");
	Expect(HavenCasinoLimits::ExceedsSpotOrHand(75000, 50000, HavenCasinoLimits::RouletteSpotMax), "spot over");
	Expect(!HavenCasinoLimits::ExceedsSpotOrHand(50000, 50000, HavenCasinoLimits::RouletteSpotMax), "spot at cap");
	Expect(HavenCasinoLimits::BlackjackWalkAwayCredit(20, 18, 10000, false, 2) == 20000, "walk win");
	Expect(HavenCasinoLimits::BlackjackWalkAwayCredit(21, 18, 10000, false, 2) == 25000, "natural");
	Expect(HavenCasinoLimits::BlackjackWalkAwayCredit(21, 18, 10000, true, 2) == 20000, "split 21");
	Expect(HavenCasinoLimits::BlackjackWalkAwayCredit(22, 18, 5000, false, 3) == 0, "bust");
	Expect(HavenCasinoLimits::SlotsCredit(3, 3, 3, 1000) == 16000, "slots relic");
	Expect(HavenCasinoLimits::DiceCredit(7, 2, 1000) == 5000, "dice seven");
	if (Failures == 0)
	{
		std::printf("Haven casino rule tests passed\n");
		return 0;
	}
	std::printf("%d failures\n", Failures);
	return 1;
}
