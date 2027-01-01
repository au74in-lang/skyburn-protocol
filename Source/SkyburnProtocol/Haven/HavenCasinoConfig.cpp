// Copyright Skyburn Protocol. All Rights Reserved.

#include "Haven/HavenCasinoConfig.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

FHavenCasinoConfig FHavenCasinoConfig::Cached;
bool FHavenCasinoConfig::bLoaded = false;

static void HavenFillRules(FHavenGameBetRules& Rules, int32 MaxBet, const TArray<int32>& Denoms)
{
	Rules.MaxBet = MaxBet;
	Rules.Denominations = Denoms;
}

static void HavenCasinoApplyDefaults(FHavenCasinoConfig& Config)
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
	Config.RouletteBetSeconds = 20;
	Config.RouletteSpinSeconds = 15;
	Config.RouletteResultSeconds = 5;
	Config.RoulettePayoutSeconds = 3;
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

	HavenCasinoReadIntArray(Root, TEXT("betDenominations"), Cached.BetDenominations);
	HavenCasinoReadGameRules(Root, TEXT("roulette"), Cached.Roulette);
	HavenCasinoReadGameRules(Root, TEXT("slots"), Cached.Slots);
	HavenCasinoReadGameRules(Root, TEXT("blackjack"), Cached.Blackjack);
	HavenCasinoReadGameRules(Root, TEXT("dice"), Cached.Dice);
}

const FHavenCasinoConfig& FHavenCasinoConfig::Get()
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
	const FHavenCasinoConfig& Config = Get();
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
