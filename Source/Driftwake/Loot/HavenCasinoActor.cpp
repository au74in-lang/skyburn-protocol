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
	case EDriftwakeCasinoGame::Slots: return FText::FromString(TEXT("Play slots"));
	case EDriftwakeCasinoGame::Blackjack: return FText::FromString(TEXT("Play blackjack"));
	case EDriftwakeCasinoGame::Dice: return FText::FromString(TEXT("Play dice"));
	case EDriftwakeCasinoGame::Roulette:
	default: return FText::FromString(TEXT("Play roulette"));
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
	if (Pocket != 0 && Pocket % 2 == 0)
	{
		PS->AddCurrency(BetAmount * 2);
	}
}

void AHavenCasinoActor::PlaySlots(ADriftwakePlayerState* PS)
{
	const int32 A = FMath::RandRange(0, 4);
	const int32 B = FMath::RandRange(0, 4);
	const int32 C = FMath::RandRange(0, 4);
	if (A == B && B == C)
	{
		PS->AddCurrency(BetAmount * 8);
	}
	else if (A == B || B == C || A == C)
	{
		PS->AddCurrency(BetAmount * 2);
	}
}

void AHavenCasinoActor::PlayBlackjack(ADriftwakePlayerState* PS)
{
	const int32 Player = FMath::RandRange(16, 21);
	const int32 Dealer = FMath::RandRange(16, 23);
	if (Player <= 21 && (Dealer > 21 || Player > Dealer))
	{
		PS->AddCurrency(BetAmount * 2);
	}
	else if (Player == Dealer)
	{
		PS->AddCurrency(BetAmount);
	}
}

void AHavenCasinoActor::PlayDice(ADriftwakePlayerState* PS)
{
	const int32 Player = FMath::RandRange(1, 6) + FMath::RandRange(1, 6);
	const int32 House = FMath::RandRange(1, 6) + FMath::RandRange(1, 6);
	if (Player > House)
	{
		PS->AddCurrency(BetAmount * 2);
	}
	else if (Player == House)
	{
		PS->AddCurrency(BetAmount);
	}
}
