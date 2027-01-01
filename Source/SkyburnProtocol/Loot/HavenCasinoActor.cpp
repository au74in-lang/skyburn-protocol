// Copyright Skyburn Protocol. All Rights Reserved.

#include "Loot/HavenCasinoActor.h"
#include "Loot/SkyburnProtocolEconomyCatalog.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "GameFramework/Pawn.h"

AHavenCasinoActor::AHavenCasinoActor()
{
	bReplicates = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
		Mesh->SetWorldScale3D(FVector(1.6f, 1.6f, 0.4f));
	}
}

FText AHavenCasinoActor::GetInteractPrompt() const
{
	switch (Game)
	{
	case ESkyburnProtocolCasinoGame::Slots: return FText::FromString(TEXT("Spin slots for 10 scrip"));
	case ESkyburnProtocolCasinoGame::Blackjack: return FText::FromString(TEXT("Deal blackjack for 10 scrip"));
	case ESkyburnProtocolCasinoGame::Dice: return FText::FromString(TEXT("Bet 10 scrip on high"));
	case ESkyburnProtocolCasinoGame::Roulette:
	default: return FText::FromString(TEXT("Bet 10 scrip on red"));
	}
}

void AHavenCasinoActor::Interact(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !InstigatorPawn)
	{
		return;
	}

	const ASkyburnProtocolGameState* GS = GetWorld() ? GetWorld()->GetGameState<ASkyburnProtocolGameState>() : nullptr;
	if (GS && GS->GetCurrentPlanet() != ESkyburnProtocolPlanet::Haven)
	{
		return;
	}

	USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(this);
	const FSkyburnProtocolCasinoPayoutRow* Payout = Catalog ? Catalog->FindCasino(Game) : nullptr;
	const int32 LowBet = Payout ? Payout->BetLow : 10;
	const int32 HighBet = Payout ? Payout->BetHigh : 25;
	if (BetAmount != LowBet && BetAmount != HighBet)
	{
		BetAmount = LowBet;
	}

	ASkyburnProtocolPlayerState* PS = InstigatorPawn->GetPlayerState<ASkyburnProtocolPlayerState>();
	if (!PS || BetAmount <= 0 || !PS->SpendCurrency(BetAmount))
	{
		return;
	}

	switch (Game)
	{
	case ESkyburnProtocolCasinoGame::Slots: PlaySlots(PS); break;
	case ESkyburnProtocolCasinoGame::Blackjack: PlayBlackjack(PS); break;
	case ESkyburnProtocolCasinoGame::Dice: PlayDice(PS); break;
	case ESkyburnProtocolCasinoGame::Roulette:
	default: PlayRoulette(PS); break;
	}
}

void AHavenCasinoActor::PlayRoulette(ASkyburnProtocolPlayerState* PS)
{
	USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(this);
	const FSkyburnProtocolCasinoPayoutRow* Payout = Catalog ? Catalog->FindCasino(ESkyburnProtocolCasinoGame::Roulette) : nullptr;
	const float RedBlack = Payout ? Payout->PrimaryPayout : 2.f;
	const float Green = Payout ? Payout->SecondaryPayout : 14.f;

	const int32 Pocket = FMath::RandRange(0, 36);
	const bool bGreen = Pocket == 0;
	const bool bBlack = !bGreen && Pocket % 2 == 0;
	const bool bRed = !bGreen && !bBlack;
	if (bRed)
	{
		PS->AddCurrency(FMath::RoundToInt(BetAmount * RedBlack));
	}
	else if (bGreen)
	{
		// Greybox table bets red. Green pays 14x only when a later menu offers the green bet.
		(void)Green;
	}
}

void AHavenCasinoActor::PlaySlots(ASkyburnProtocolPlayerState* PS)
{
	USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(this);
	const FSkyburnProtocolCasinoPayoutRow* Payout = Catalog ? Catalog->FindCasino(ESkyburnProtocolCasinoGame::Slots) : nullptr;
	const float ThreeKind = Payout ? Payout->PrimaryPayout : 8.f;
	const float RelicThree = Payout ? Payout->SecondaryPayout : 16.f;
	const float TwoKind = Payout ? Payout->TertiaryPayout : 1.5f;

	const int32 A = FMath::RandRange(0, 4);
	const int32 B = FMath::RandRange(0, 4);
	const int32 C = FMath::RandRange(0, 4);
	if (A == B && B == C)
	{
		PS->AddCurrency(FMath::RoundToInt(BetAmount * (A == 3 ? RelicThree : ThreeKind)));
	}
	else if (A == B || B == C || A == C)
	{
		PS->AddCurrency(FMath::RoundToInt(BetAmount * TwoKind));
	}
}

namespace
{
	int32 DrawCard()
	{
		return FMath::RandRange(1, 13);
	}

	int32 HandValue(const TArray<int32>& Cards)
	{
		int32 Total = 0;
		int32 Aces = 0;
		for (const int32 Card : Cards)
		{
			if (Card == 1)
			{
				++Aces;
				Total += 11;
			}
			else
			{
				Total += FMath::Min(Card, 10);
			}
		}
		while (Total > 21 && Aces > 0)
		{
			Total -= 10;
			--Aces;
		}
		return Total;
	}
}

void AHavenCasinoActor::PlayBlackjack(ASkyburnProtocolPlayerState* PS)
{
	USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(this);
	const FSkyburnProtocolCasinoPayoutRow* Payout = Catalog ? Catalog->FindCasino(ESkyburnProtocolCasinoGame::Blackjack) : nullptr;
	const float WinPay = Payout ? Payout->PrimaryPayout : 2.f;
	const float NaturalPay = Payout ? Payout->SecondaryPayout : 2.5f;
	const float PushPay = Payout ? Payout->TertiaryPayout : 1.f;

	TArray<int32> Player;
	TArray<int32> Dealer;
	Player.Add(DrawCard());
	Player.Add(DrawCard());
	Dealer.Add(DrawCard());
	Dealer.Add(DrawCard());

	while (HandValue(Player) < 17)
	{
		Player.Add(DrawCard());
	}
	while (HandValue(Dealer) < 17)
	{
		Dealer.Add(DrawCard());
	}

	const int32 PlayerValue = HandValue(Player);
	const int32 DealerValue = HandValue(Dealer);
	if (PlayerValue > 21)
	{
		return;
	}
	if (DealerValue > 21 || PlayerValue > DealerValue)
	{
		const bool bNatural = PlayerValue == 21 && Player.Num() == 2;
		PS->AddCurrency(FMath::RoundToInt(BetAmount * (bNatural ? NaturalPay : WinPay)));
	}
	else if (PlayerValue == DealerValue)
	{
		PS->AddCurrency(FMath::RoundToInt(BetAmount * PushPay));
	}
}

void AHavenCasinoActor::PlayDice(ASkyburnProtocolPlayerState* PS)
{
	USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(this);
	const FSkyburnProtocolCasinoPayoutRow* Payout = Catalog ? Catalog->FindCasino(ESkyburnProtocolCasinoGame::Dice) : nullptr;
	const float HighLow = Payout ? Payout->PrimaryPayout : 2.f;
	const float Seven = Payout ? Payout->SecondaryPayout : 4.f;

	const int32 Total = FMath::RandRange(1, 6) + FMath::RandRange(1, 6);
	if (Total >= 8)
	{
		PS->AddCurrency(FMath::RoundToInt(BetAmount * HighLow));
	}
	else if (Total == 7)
	{
		// Greybox bets high. Seven pays 4x only on a seven bet from a later menu.
		(void)Seven;
	}
}
