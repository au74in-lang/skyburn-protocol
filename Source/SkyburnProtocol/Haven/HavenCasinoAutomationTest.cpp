// Copyright Skyburn Protocol. All Rights Reserved.

#include "Haven/HavenCasinoLimits.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHavenCasinoLimitsTest, "Skyburn.Haven.Casino.Limits", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHavenCasinoLimitsTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Daily cap"), HavenCasinoLimits::DailyWagerCap, 1000000);
	TestEqual(TEXT("General max"), HavenCasinoLimits::GeneralMaxBet, 50000);
	TestEqual(TEXT("Blackjack hand max"), HavenCasinoLimits::BlackjackHandMax, 100000);
	TestEqual(TEXT("Roulette spot max"), HavenCasinoLimits::RouletteSpotMax, 100000);
	TestEqual(TEXT("Side bet max"), HavenCasinoLimits::SideBetMax, 50000);

	TestFalse(TEXT("Daily under cap"), HavenCasinoLimits::ExceedsDailyCap(999000, 1000));
	TestTrue(TEXT("Daily over cap"), HavenCasinoLimits::ExceedsDailyCap(999000, 5000));
	TestTrue(TEXT("Roulette spot over 100K"), HavenCasinoLimits::ExceedsSpotOrHand(75000, 50000, HavenCasinoLimits::RouletteSpotMax));
	TestFalse(TEXT("Roulette spot at 100K"), HavenCasinoLimits::ExceedsSpotOrHand(50000, 50000, HavenCasinoLimits::RouletteSpotMax));
	TestTrue(TEXT("Blackjack hand over 100K"), HavenCasinoLimits::ExceedsSpotOrHand(100000, 1000, HavenCasinoLimits::BlackjackHandMax));
	TestTrue(TEXT("Side bet over 50K"), HavenCasinoLimits::ExceedsSpotOrHand(25000, 50000, HavenCasinoLimits::SideBetMax));
	TestTrue(TEXT("Slots/dice over 50K"), HavenCasinoLimits::ExceedsSpotOrHand(0, 100000, HavenCasinoLimits::GeneralMaxBet));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHavenCasinoWalkAwayTest, "Skyburn.Haven.Casino.WalkAway", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHavenCasinoWalkAwayTest::RunTest(const FString& Parameters)
{
	// Leaving mid-hand auto-stands. A winning 20 pays 1:1 plus stake.
	TestEqual(TEXT("Walk-away win"), HavenCasinoLimits::BlackjackWalkAwayCredit(20, 18, 10000, false, 2), 20000);
	// Natural blackjack pays 3:2.
	TestEqual(TEXT("Natural"), HavenCasinoLimits::BlackjackWalkAwayCredit(21, 18, 10000, false, 2), 25000);
	// 21 after a split pays 1:1, not blackjack.
	TestEqual(TEXT("Split 21"), HavenCasinoLimits::BlackjackWalkAwayCredit(21, 18, 10000, true, 2), 20000);
	TestEqual(TEXT("Push"), HavenCasinoLimits::BlackjackWalkAwayCredit(17, 17, 5000, false, 3), 5000);
	TestEqual(TEXT("Loss"), HavenCasinoLimits::BlackjackWalkAwayCredit(16, 19, 5000, false, 2), 0);
	TestEqual(TEXT("Bust"), HavenCasinoLimits::BlackjackWalkAwayCredit(22, 18, 5000, false, 3), 0);

	// Slots spin completes after walk-away.
	TestEqual(TEXT("Slots trips"), HavenCasinoLimits::SlotsCredit(2, 2, 2, 1000), 8000);
	TestEqual(TEXT("Slots relic"), HavenCasinoLimits::SlotsCredit(3, 3, 3, 1000), 16000);
	TestEqual(TEXT("Slots pair"), HavenCasinoLimits::SlotsCredit(1, 1, 4, 1000), 1500);
	TestEqual(TEXT("Slots miss"), HavenCasinoLimits::SlotsCredit(1, 2, 3, 1000), 0);

	// Dice resolves after walk-away.
	TestEqual(TEXT("Dice low"), HavenCasinoLimits::DiceCredit(5, 0, 1000), 2000);
	TestEqual(TEXT("Dice seven"), HavenCasinoLimits::DiceCredit(7, 2, 1000), 5000);
	TestEqual(TEXT("Dice miss"), HavenCasinoLimits::DiceCredit(7, 0, 1000), 0);
	return true;
}

#endif
