// Copyright Driftwake. All Rights Reserved.

#include "Loot/HavenCasinoActor.h"
#include "Framework/DriftwakePlayerState.h"
#include "Framework/DriftwakeGameState.h"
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
	case EDriftwakeCasinoGame::Slots: return FText::FromString(TEXT("Spin slots for 10 scrip"));
	case EDriftwakeCasinoGame::Blackjack: return FText::FromString(TEXT("Deal blackjack for 10 scrip"));
	case EDriftwakeCasinoGame::Dice: return FText::FromString(TEXT("Bet 10 scrip on high"));
	case EDriftwakeCasinoGame::Roulette:
	default: return FText::FromString(TEXT("Bet 10 scrip on red"));
	}
}

void AHavenCasinoActor::Interact(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !InstigatorPawn)
	{
		return;
	}

	ADriftwakePlayerState* PS = InstigatorPawn->GetPlayerState<ADriftwakePlayerState>();
	if (!PS || !PS->SpendCurrency(BetAmount))
	{
		return;
	}

	switch (Game)
	{
	case EDriftwakeCasinoGame::Slots: PlaySlots(PS); break;
	case EDriftwakeCasinoGame::Blackjack: PlayBlackjack(PS); break;
	case EDriftwakeCasinoGame::Dice: PlayDice(PS); break;
	case EDriftwakeCasinoGame::Roulette:
	default: PlayRoulette(PS); break;
	}
}

void AHavenCasinoActor::PlayRoulette(ADriftwakePlayerState* PS)
{
	const int32 Pocket = FMath::RandRange(0, 36);
	const bool bGreen = Pocket == 0;
	const bool bBlack = !bGreen && Pocket % 2 == 0;
	const bool bRed = !bGreen && !bBlack;
	if (bRed)
	{
		PS->AddCurrency(BetAmount * 2);
	}
	else if (bGreen)
	{
		// Greybox table bets red. Green is a loss unless a later menu offers the green bet.
	}
}

void AHavenCasinoActor::PlaySlots(ADriftwakePlayerState* PS)
{
	const int32 A = FMath::RandRange(0, 4);
	const int32 B = FMath::RandRange(0, 4);
	const int32 C = FMath::RandRange(0, 4);
	if (A == B && B == C)
	{
		PS->AddCurrency(BetAmount * (A == 3 ? 16 : 8));
	}
	else if (A == B || B == C || A == C)
	{
		PS->AddCurrency(FMath::RoundToInt(BetAmount * 1.5f));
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

void AHavenCasinoActor::PlayBlackjack(ADriftwakePlayerState* PS)
{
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
		PS->AddCurrency(bNatural ? FMath::RoundToInt(BetAmount * 2.5f) : BetAmount * 2);
	}
	else if (PlayerValue == DealerValue)
	{
		PS->AddCurrency(BetAmount);
	}
}

void AHavenCasinoActor::PlayDice(ADriftwakePlayerState* PS)
{
	const int32 Total = FMath::RandRange(1, 6) + FMath::RandRange(1, 6);
	if (Total >= 8)
	{
		PS->AddCurrency(BetAmount * 2);
	}
}
