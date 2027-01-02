// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Core/SkyburnProtocolTypes.h"
#include "HavenTypes.generated.h"

UENUM(BlueprintType)
enum class EHavenStationKind : uint8
{
	CasinoDealer	UMETA(DisplayName = "Casino Dealer"),
	CasinoTable		UMETA(DisplayName = "Casino Table"),
	SlotMachine		UMETA(DisplayName = "Slot Machine"),
	RouletteTable	UMETA(DisplayName = "Roulette Table"),
	CosmeticsKiosk	UMETA(DisplayName = "Cosmetics Kiosk"),
	QuestTerminal	UMETA(DisplayName = "Quest Terminal"),
	QuestGiver		UMETA(DisplayName = "Quest Giver"),
	MarketStall		UMETA(DisplayName = "Market Stall"),
	Seat			UMETA(DisplayName = "Seat")
};

UENUM(BlueprintType)
enum class EHavenQuestKind : uint8
{
	Story	UMETA(DisplayName = "Story"),
	Daily	UMETA(DisplayName = "Daily"),
	Weekly	UMETA(DisplayName = "Weekly")
};

UENUM(BlueprintType)
enum class EHavenPanelKind : uint8
{
	None,
	Dialogue,
	Slots,
	Blackjack,
	DriftDice,
	RoulettePlay,
	Cosmetics,
	QuestTerminal,
	MarketBrowse,
	Exchange,
	CasinoPlay
};

UENUM(BlueprintType)
enum class EHavenRoulettePhase : uint8
{
	Betting		UMETA(DisplayName = "Betting"),
	Spinning	UMETA(DisplayName = "Spinning"),
	Result		UMETA(DisplayName = "Result"),
	Payout		UMETA(DisplayName = "Payout")
};

USTRUCT(BlueprintType)
struct SKYBURNPROTOCOL_API FHavenStationRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	FName StationId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	EHavenStationKind Kind = EHavenStationKind::CasinoTable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	ESkyburnProtocolCasinoGame CasinoGame = ESkyburnProtocolCasinoGame::Roulette;

	/** Offset from Player Start, Unreal centimeters. Used by the L_Haven test spawner. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	FVector StartOffset = FVector::ZeroVector;

	/** Absolute island coordinates for L_Haven_Island reuse. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	FVector IslandLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	float Yaw = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	FString PromptAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	bool bEnabled = true;
};

USTRUCT(BlueprintType)
struct SKYBURNPROTOCOL_API FHavenQuestDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	FName QuestId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	FString Title;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	EHavenQuestKind Kind = EHavenQuestKind::Story;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	int32 Order = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	FString Giver;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	int32 Goal = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	int32 RewardScrip = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	FString Summary;
};

USTRUCT(BlueprintType)
struct SKYBURNPROTOCOL_API FHavenQuestRuntime
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	FName QuestId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	bool bAccepted = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	bool bTracked = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	bool bAbandoned = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	int32 Progress = 0;
};

USTRUCT(BlueprintType)
struct SKYBURNPROTOCOL_API FHavenCosmeticOffer
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	FName CosmeticId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	FString Category;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	FString PriceLabel;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	FString PreviewBlurb;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	bool bFree = false;
};

USTRUCT(BlueprintType)
struct SKYBURNPROTOCOL_API FHavenRouletteBet
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	int32 PlayerId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	FName SpotId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	int32 Amount = 0;
};

USTRUCT(BlueprintType)
struct SKYBURNPROTOCOL_API FHavenGameBetRules
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	int32 MaxBet = 50000;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	TArray<int32> Denominations;
};

USTRUCT(BlueprintType)
struct SKYBURNPROTOCOL_API FHavenSideBetDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	FName Id = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	bool bEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	TMap<FName, float> PayTable;
};

USTRUCT(BlueprintType)
struct SKYBURNPROTOCOL_API FHavenBlackjackSideBetConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	int32 MaxBet = 50000;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	TArray<int32> Denominations;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	TArray<FHavenSideBetDef> Bets;
};

USTRUCT(BlueprintType)
struct SKYBURNPROTOCOL_API FHavenCasinoConfigData
{
	GENERATED_BODY()

	/** Daily scrip wager cap. Resets at 00:00 UTC. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	int32 DailyWagerCap = 1000000;

	/** Default max scrip on one bet, spin, or hand. Per-game rules override this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	int32 MaxBetPerPlay = 50000;

	/** Optional extra slots-only cap. 0 disables this field; the slots game max still applies. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	int32 SlotsMaxBetPerSpin = 0;

	/** Default chip / bet steps. Per-game rules override this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	TArray<int32> BetDenominations;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	FHavenGameBetRules Roulette;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	FHavenGameBetRules Slots;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	FHavenGameBetRules Blackjack;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	FHavenGameBetRules Dice;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	FHavenBlackjackSideBetConfig BlackjackSideBets;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	int32 MaxSplitHands = 4;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	bool bDoubleAfterSplit = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	bool bResplitAces = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	bool bHitSplitAces = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	int32 RouletteBetSeconds = 20;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	int32 RouletteSpinSeconds = 15;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	int32 RouletteResultSeconds = 5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	int32 RoulettePayoutSeconds = 3;

	/** Seconds after a blackjack main bet before the auto-shoe deals. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	float BlackjackAutoDealSeconds = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	int32 BlackjackDecks = 6;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	float BlackjackCutCardPenetration = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	float BlackjackShuffleSeconds = 4.f;

	/** Seconds a slot spin runs before the server applies the result. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	float SlotsSpinSeconds = 2.2f;

	/** Seconds a dice roll runs before the server applies the result. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Casino")
	float DiceRollSeconds = 1.4f;
};

namespace HavenInteract
{
	constexpr float PromptFadeStartCm = 320.f;
	constexpr float PromptFullCm = 180.f;
	constexpr float InteractRangeCm = 280.f;
	constexpr int32 MaxVisiblePrompts = 2;
	constexpr int32 DailyWagerCapDefault = 1000000;
	constexpr int32 MaxBetPerPlayDefault = 50000;
	constexpr int32 BlackjackMaxBetDefault = 100000;
	constexpr int32 RouletteMaxBetPerSpotDefault = 100000;
}
