// Copyright Driftwake. All Rights Reserved.

#include "Framework/DriftwakeGameMode.h"
#include "Framework/DriftwakeGameState.h"
#include "Framework/DriftwakePlayerState.h"
#include "Framework/DriftwakePlayerController.h"
#include "Framework/DriftwakeHUD.h"
#include "Characters/DriftwakeCharacter.h"
#include "Ships/DriftwakeShipPawn.h"
#include "World/GreyboxBootstrap.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

ADriftwakeGameMode::ADriftwakeGameMode()
{
	GameStateClass = ADriftwakeGameState::StaticClass();
	PlayerStateClass = ADriftwakePlayerState::StaticClass();
	PlayerControllerClass = ADriftwakePlayerController::StaticClass();
	DefaultPawnClass = ADriftwakeCharacter::StaticClass();
	HUDClass = ADriftwakeHUD::StaticClass();
}

void ADriftwakeGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	ConfigurePlanetRules();
}

void ADriftwakeGameMode::ConfigurePlanetRules()
{
}

void ADriftwakeGameMode::StartPlay()
{
	Super::StartPlay();
	EnsureGreybox();

	if (ADriftwakeGameState* GS = GetGameState<ADriftwakeGameState>())
	{
		GS->SetCurrentPlanet(Planet);
		GS->bCombatEnabled = bCombatEnabled;
		GS->bSafeZone = bSafeZone;
	}
}

void ADriftwakeGameMode::EnsureGreybox()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<AActor*> Existing;
	UGameplayStatics::GetAllActorsOfClass(World, AGreyboxBootstrap::StaticClass(), Existing);
	if (Existing.Num() > 0)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AGreyboxBootstrap* Boot = World->SpawnActor<AGreyboxBootstrap>(AGreyboxBootstrap::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params))
	{
		Boot->BuildForPlanet(Planet);
	}
}

void ADriftwakeGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	SpawnStarterShipFor(NewPlayer);
}

AActor* ADriftwakeGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	return Super::ChoosePlayerStart_Implementation(Player);
}

void ADriftwakeGameMode::SpawnStarterShipFor(APlayerController* Player)
{
	if (!Player || !HasAuthority())
	{
		return;
	}

	APawn* Pawn = Player->GetPawn();
	const FVector Base = Pawn ? Pawn->GetActorLocation() : FVector(0.f, 0.f, 120.f);
	const FVector ShipLoc = Base + FVector(400.f, 0.f, 80.f);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	if (ADriftwakeShipPawn* Ship = GetWorld()->SpawnActor<ADriftwakeShipPawn>(ADriftwakeShipPawn::StaticClass(), ShipLoc, FRotator::ZeroRotator, Params))
	{
		EDriftwakeShipId ShipId = EDriftwakeShipId::LoanSkiff;
		if (ADriftwakePlayerState* PS = Player->GetPlayerState<ADriftwakePlayerState>())
		{
			ShipId = PS->GetOwnedShip();
		}
		Ship->ApplyShipId(ShipId);
		Ship->SetOwnerController(Player);
	}
}
