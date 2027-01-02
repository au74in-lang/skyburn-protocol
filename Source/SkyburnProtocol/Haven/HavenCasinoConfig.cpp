// Copyright Skyburn Protocol. All Rights Reserved.

#include "Haven/HavenCasinoConfig.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

FHavenCasinoConfigData FHavenCasinoConfig::Cached;
bool FHavenCasinoConfig::bLoaded = false;

static void HavenFillRules(FHavenGameBetRules& Rules, int32 MaxBet, const TArray<int32>& Denoms)
{
	Rules.MaxBet = MaxBet;
	Rules.Denominations = Denoms;
}

static void HavenCasinoApplyDefaults(FHavenCasinoConfigData& Config)
{
	const TArray<int32> Standard = { 1000, 5000, 10000, 25000, 50000 };
	const TArray<int32> HighTable = { 1000, 5000, 10000, 25000, 50000, 100000 };
	Config.DailyWagerCap = HavenInteract::DailyWagerCapDefault;
	Config.MaxBetPerPlay = HavenInteract::MaxBetPerPlayDefault;
	Config.SlotsMaxBetPerSpin = 0;
	Config.BetDenominations = Standard;
	HavenFillRules(Config.Roulette, HavenInteract::RouletteMaxBetPerSpotDefault, HighTable);
	HavenFillRules(Config.Slots, HavenInteract::MaxBetPerPlayDefault, Standard);
	HavenFillRules(Config.Blackjack, HavenInteract::BlackjackMaxBetDefault, HighTable);
	HavenFillRules(Config.Dice, HavenInteract::MaxBetPerPlayDefault, Standard);
	Config.BlackjackSideBets.MaxBet = HavenInteract::MaxBetPerPlayDefault;
	Config.BlackjackSideBets.Denominations = Standard;
	auto AddBet = [&](const TCHAR* Id, const TCHAR* Name, std::initializer_list<TPair<const TCHAR*, float>> Pays)
	{
		FHavenSideBetDef Bet;
		Bet.Id = FName(Id);
		Bet.DisplayName = Name;
		Bet.bEnabled = true;
		for (const TPair<const TCHAR*, float>& Pay : Pays)
		{
			Bet.PayTable.Add(FName(Pay.Key), Pay.Value);
		}
		Config.BlackjackSideBets.Bets.Add(Bet);
	};
	AddBet(TEXT("perfectPairs"), TEXT("Perfect Pairs"), { {TEXT("mixed"), 5.f}, {TEXT("colored"), 12.f}, {TEXT("perfect"), 25.f} });
	AddBet(TEXT("twentyOnePlusThree"), TEXT("21+3"), { {TEXT("flush"), 5.f}, {TEXT("straight"), 10.f}, {TEXT("trips"), 30.f}, {TEXT("straightFlush"), 40.f}, {TEXT("suitedTrips"), 100.f} });
	AddBet(TEXT("luckyLadies"), TEXT("Lucky Ladies"), { {TEXT("any20"), 4.f}, {TEXT("suited20"), 10.f}, {TEXT("matched20"), 25.f}, {TEXT("queenHearts"), 200.f}, {TEXT("queenHeartsDealerBJ"), 1000.f} });
	AddBet(TEXT("busterBlackjack"), TEXT("Buster Blackjack"), { {TEXT("bust3"), 1.f}, {TEXT("bust4"), 2.f}, {TEXT("bust5"), 9.f}, {TEXT("bust6"), 50.f}, {TEXT("bust7"), 100.f}, {TEXT("bust8"), 250.f} });
	AddBet(TEXT("royalMatch"), TEXT("Royal Match"), { {TEXT("suited"), 2.5f}, {TEXT("suitedKQ"), 25.f} });
	AddBet(TEXT("matchTheDealer"), TEXT("Match the Dealer"), { {TEXT("nonSuited"), 4.f}, {TEXT("suited"), 11.f} });
	AddBet(TEXT("luckyLucky"), TEXT("Lucky Lucky"), { {TEXT("total1920"), 2.f}, {TEXT("total21"), 3.f}, {TEXT("suited21"), 15.f}, {TEXT("678mixed"), 30.f}, {TEXT("777mixed"), 50.f}, {TEXT("678suited"), 100.f}, {TEXT("777suited"), 200.f} });
	AddBet(TEXT("hot3"), TEXT("Hot 3"), { {TEXT("total19"), 1.f}, {TEXT("total20"), 2.f}, {TEXT("suited20"), 4.f}, {TEXT("total21"), 10.f}, {TEXT("suited21"), 20.f}, {TEXT("777"), 100.f} });
	AddBet(TEXT("insurance"), TEXT("Insurance"), { {TEXT("dealerBlackjack"), 2.f} });
	Config.MaxSplitHands = 4;
	Config.bDoubleAfterSplit = true;
	Config.bResplitAces = false;
	Config.bHitSplitAces = false;
	Config.RouletteBetSeconds = 20;
	Config.RouletteSpinSeconds = 15;
	Config.RouletteResultSeconds = 5;
	Config.RoulettePayoutSeconds = 3;
	Config.BlackjackAutoDealSeconds = 3.f;
	Config.BlackjackDecks = 6;
	Config.BlackjackCutCardPenetration = .75f;
	Config.BlackjackShuffleSeconds = 4.f;
	Config.SlotsSpinSeconds = 2.2f;
	Config.DiceRollSeconds = 1.4f;
}

static void HavenCasinoReadIntArray(const TSharedPtr<FJsonObject>& Root, const TCHAR* Field, TArray<int32>& OutValues)
{
	const TArray<TSharedPtr<FJsonValue>>* Array = nullptr;
	if (!Root.IsValid() || !Root->TryGetArrayField(Field, Array) || !Array)
	{
		return;
	}
	TArray<int32> Loaded;
	for (const TSharedPtr<FJsonValue>& Value : *Array)
	{
		if (Value.IsValid())
		{
			const int32 Number = static_cast<int32>(Value->AsNumber());
			if (Number > 0)
			{
				Loaded.Add(Number);
			}
		}
	}
	if (Loaded.Num() > 0)
	{
		OutValues = Loaded;
	}
}

static void HavenCasinoReadGameRules(const TSharedPtr<FJsonObject>& Root, const TCHAR* Field, FHavenGameBetRules& Rules)
{
	const TSharedPtr<FJsonObject>* GameObj = nullptr;
	if (!Root.IsValid() || !Root->TryGetObjectField(Field, GameObj) || !GameObj || !GameObj->IsValid())
	{
		return;
	}
	if ((*GameObj)->HasField(TEXT("maxBet")))
	{
		Rules.MaxBet = FMath::Max(0, static_cast<int32>((*GameObj)->GetNumberField(TEXT("maxBet"))));
	}
	HavenCasinoReadIntArray(*GameObj, TEXT("denominations"), Rules.Denominations);
}

void FHavenCasinoConfig::EnsureLoaded()
{
	if (bLoaded)
	{
		return;
	}
	bLoaded = true;
	HavenCasinoApplyDefaults(Cached);

	const FString Path = FPaths::ProjectContentDir() / TEXT("Data/HavenCasino.json");
	FString JsonText;
	if (!FFileHelper::LoadFileToString(JsonText, *Path))
	{
		return;
	}

	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		return;
	}

	if (Root->HasField(TEXT("dailyWagerCap")))
	{
		Cached.DailyWagerCap = FMath::Max(0, static_cast<int32>(Root->GetNumberField(TEXT("dailyWagerCap"))));
	}
	if (Root->HasField(TEXT("maxBetPerPlay")))
	{
		Cached.MaxBetPerPlay = FMath::Max(0, static_cast<int32>(Root->GetNumberField(TEXT("maxBetPerPlay"))));
	}
	if (Root->HasField(TEXT("slotsMaxBetPerSpin")))
	{
		Cached.SlotsMaxBetPerSpin = FMath::Max(0, static_cast<int32>(Root->GetNumberField(TEXT("slotsMaxBetPerSpin"))));
	}
	if (Root->HasField(TEXT("rouletteBetSeconds")))
	{
		Cached.RouletteBetSeconds = FMath::Max(1, static_cast<int32>(Root->GetNumberField(TEXT("rouletteBetSeconds"))));
	}
	if (Root->HasField(TEXT("rouletteSpinSeconds")))
	{
		Cached.RouletteSpinSeconds = FMath::Max(1, static_cast<int32>(Root->GetNumberField(TEXT("rouletteSpinSeconds"))));
	}
	if (Root->HasField(TEXT("rouletteResultSeconds")))
	{
		Cached.RouletteResultSeconds = FMath::Max(1, static_cast<int32>(Root->GetNumberField(TEXT("rouletteResultSeconds"))));
	}
	if (Root->HasField(TEXT("roulettePayoutSeconds")))
	{
		Cached.RoulettePayoutSeconds = FMath::Max(1, static_cast<int32>(Root->GetNumberField(TEXT("roulettePayoutSeconds"))));
	}
	if (Root->HasField(TEXT("blackjackAutoDealSeconds")))
	{
		Cached.BlackjackAutoDealSeconds = FMath::Max(0.5f, static_cast<float>(Root->GetNumberField(TEXT("blackjackAutoDealSeconds"))));
	}
	const TSharedPtr<FJsonObject>* ShoeConfig = nullptr;
	if (Root->TryGetObjectField(TEXT("blackjackShoe"), ShoeConfig) && ShoeConfig && ShoeConfig->IsValid())
	{
		double Value = 0;
		if ((*ShoeConfig)->TryGetNumberField(TEXT("decks"), Value)) Cached.BlackjackDecks = FMath::Clamp(FMath::RoundToInt(Value), 1, 8);
		if ((*ShoeConfig)->TryGetNumberField(TEXT("cutCardPenetration"), Value)) Cached.BlackjackCutCardPenetration = FMath::Clamp(static_cast<float>(Value), .1f, .95f);
		if ((*ShoeConfig)->TryGetNumberField(TEXT("shuffleSeconds"), Value)) Cached.BlackjackShuffleSeconds = FMath::Clamp(static_cast<float>(Value), .5f, 15.f);
	}
	if (Root->HasField(TEXT("slotsSpinSeconds")))
	{
		Cached.SlotsSpinSeconds = FMath::Max(0.4f, static_cast<float>(Root->GetNumberField(TEXT("slotsSpinSeconds"))));
	}
	if (Root->HasField(TEXT("diceRollSeconds")))
	{
		Cached.DiceRollSeconds = FMath::Max(0.3f, static_cast<float>(Root->GetNumberField(TEXT("diceRollSeconds"))));
	}
	if (Root->HasField(TEXT("maxSplitHands")))
	{
		Cached.MaxSplitHands = FMath::Clamp(static_cast<int32>(Root->GetNumberField(TEXT("maxSplitHands"))), 1, 4);
	}
	if (Root->HasField(TEXT("doubleAfterSplit")))
	{
		Cached.bDoubleAfterSplit = Root->GetBoolField(TEXT("doubleAfterSplit"));
	}
	if (Root->HasField(TEXT("resplitAces")))
	{
		Cached.bResplitAces = Root->GetBoolField(TEXT("resplitAces"));
	}
	if (Root->HasField(TEXT("hitSplitAces")))
	{
		Cached.bHitSplitAces = Root->GetBoolField(TEXT("hitSplitAces"));
	}

	HavenCasinoReadIntArray(Root, TEXT("betDenominations"), Cached.BetDenominations);
	HavenCasinoReadGameRules(Root, TEXT("roulette"), Cached.Roulette);
	HavenCasinoReadGameRules(Root, TEXT("slots"), Cached.Slots);
	HavenCasinoReadGameRules(Root, TEXT("blackjack"), Cached.Blackjack);
	HavenCasinoReadGameRules(Root, TEXT("dice"), Cached.Dice);

	const TSharedPtr<FJsonObject>* SideObj = nullptr;
	if (Root->TryGetObjectField(TEXT("blackjackSideBets"), SideObj) && SideObj && SideObj->IsValid())
	{
		if ((*SideObj)->HasField(TEXT("maxBet")))
		{
			Cached.BlackjackSideBets.MaxBet = FMath::Max(0, static_cast<int32>((*SideObj)->GetNumberField(TEXT("maxBet"))));
		}
		HavenCasinoReadIntArray(*SideObj, TEXT("denominations"), Cached.BlackjackSideBets.Denominations);
		const TArray<TSharedPtr<FJsonValue>>* BetArray = nullptr;
		if ((*SideObj)->TryGetArrayField(TEXT("bets"), BetArray) && BetArray)
		{
			TArray<FHavenSideBetDef> Loaded;
			for (const TSharedPtr<FJsonValue>& Value : *BetArray)
			{
				const TSharedPtr<FJsonObject> Obj = Value.IsValid() ? Value->AsObject() : nullptr;
				if (!Obj.IsValid())
				{
					continue;
				}
				FHavenSideBetDef Bet;
				Bet.Id = FName(*Obj->GetStringField(TEXT("id")));
				Bet.DisplayName = Obj->HasField(TEXT("name")) ? Obj->GetStringField(TEXT("name")) : Bet.Id.ToString();
				Bet.bEnabled = !Obj->HasField(TEXT("enabled")) || Obj->GetBoolField(TEXT("enabled"));
				if (const FHavenSideBetDef* DefaultBet = Cached.BlackjackSideBets.Bets.FindByPredicate([&Bet](const FHavenSideBetDef& Existing) { return Existing.Id == Bet.Id; }))
				{
					Bet.PayTable = DefaultBet->PayTable;
				}
				const TSharedPtr<FJsonObject>* PayObj = nullptr;
				if (Obj->TryGetObjectField(TEXT("payTable"), PayObj) && PayObj && PayObj->IsValid())
				{
					TArray<FName> Keys;
					Bet.PayTable.GetKeys(Keys);
					for (const FName& Key : Keys)
					{
						const FString KeyString = Key.ToString();
						if ((*PayObj)->HasField(KeyString))
						{
							Bet.PayTable.Add(Key, static_cast<float>((*PayObj)->GetNumberField(KeyString)));
						}
					}
				}
				if (!Bet.Id.IsNone())
				{
					Loaded.Add(Bet);
				}
			}
			if (Loaded.Num() > 0)
			{
				Cached.BlackjackSideBets.Bets = MoveTemp(Loaded);
			}
		}
	}
}

const FHavenCasinoConfigData& FHavenCasinoConfig::Get()
{
	EnsureLoaded();
	return Cached;
}

void FHavenCasinoConfig::Reload()
{
	bLoaded = false;
	EnsureLoaded();
}

int32 FHavenCasinoConfig::DailyWagerCap()
{
	return Get().DailyWagerCap;
}

int32 FHavenCasinoConfig::MaxBetPerPlay()
{
	return Get().MaxBetPerPlay;
}

const FHavenGameBetRules& FHavenCasinoConfig::RulesFor(ESkyburnProtocolCasinoGame Game)
{
	const FHavenCasinoConfigData& Config = Get();
	switch (Game)
	{
	case ESkyburnProtocolCasinoGame::Slots: return Config.Slots;
	case ESkyburnProtocolCasinoGame::Blackjack: return Config.Blackjack;
	case ESkyburnProtocolCasinoGame::Dice: return Config.Dice;
	case ESkyburnProtocolCasinoGame::Roulette:
	default: return Config.Roulette;
	}
}

int32 FHavenCasinoConfig::MaxBetForGame(ESkyburnProtocolCasinoGame Game)
{
	const int32 GameMax = RulesFor(Game).MaxBet;
	int32 Cap = GameMax > 0 ? GameMax : MaxBetPerPlay();
	if (Game == ESkyburnProtocolCasinoGame::Slots && IsSlotsMaxBetEnabled())
	{
		Cap = Cap > 0 ? FMath::Min(Cap, SlotsMaxBetPerSpin()) : SlotsMaxBetPerSpin();
	}
	return Cap;
}

int32 FHavenCasinoConfig::SlotsMaxBetPerSpin()
{
	return Get().SlotsMaxBetPerSpin;
}

bool FHavenCasinoConfig::IsSlotsMaxBetEnabled()
{
	return SlotsMaxBetPerSpin() > 0;
}

const TArray<int32>& FHavenCasinoConfig::BetDenominations()
{
	return Get().BetDenominations;
}

const TArray<int32>& FHavenCasinoConfig::BetDenominationsForGame(ESkyburnProtocolCasinoGame Game)
{
	const TArray<int32>& GameDenoms = RulesFor(Game).Denominations;
	return GameDenoms.Num() > 0 ? GameDenoms : BetDenominations();
}

bool FHavenCasinoConfig::IsAllowedBetAmount(int32 Amount, ESkyburnProtocolCasinoGame Game)
{
	return BetDenominationsForGame(Game).Contains(Amount);
}

int32 FHavenCasinoConfig::ClampBetToRules(int32 Amount, ESkyburnProtocolCasinoGame Game)
{
	const int32 Cap = MaxBetForGame(Game);
	if (Cap > 0)
	{
		return FMath::Min(Amount, Cap);
	}
	return Amount;
}

const FHavenBlackjackSideBetConfig& FHavenCasinoConfig::BlackjackSideBets()
{
	return Get().BlackjackSideBets;
}

bool FHavenCasinoConfig::IsAllowedSideBetAmount(int32 Amount)
{
	return BlackjackSideBets().Denominations.Contains(Amount);
}

const FHavenSideBetDef* FHavenCasinoConfig::FindSideBet(FName Id)
{
	return BlackjackSideBets().Bets.FindByPredicate([Id](const FHavenSideBetDef& Bet) { return Bet.Id == Id; });
}

TArray<FHavenSideBetDef> FHavenCasinoConfig::EnabledSideBets(bool bIncludeInsurance)
{
	TArray<FHavenSideBetDef> Out;
	for (const FHavenSideBetDef& Bet : BlackjackSideBets().Bets)
	{
		if (!Bet.bEnabled)
		{
			continue;
		}
		if (!bIncludeInsurance && Bet.Id == TEXT("insurance"))
		{
			continue;
		}
		Out.Add(Bet);
	}
	return Out;
}

float FHavenCasinoConfig::SideBetOdds(FName BetId, FName Outcome)
{
	if (const FHavenSideBetDef* Bet = FindSideBet(BetId))
	{
		if (const float* Odds = Bet->PayTable.Find(Outcome))
		{
			return *Odds;
		}
	}
	return 0.f;
}
