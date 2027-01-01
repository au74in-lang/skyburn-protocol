// Copyright Driftwake. All Rights Reserved.

#include "Framework/DriftwakeGameMode.h"
#include "Framework/DriftwakeGameState.h"
#include "Framework/DriftwakePlayerState.h"
#include "Framework/DriftwakePlayerController.h"
#include "Framework/DriftwakeHUD.h"
#include "Characters/DriftwakeCharacter.h"
#include "Ships/DriftwakeShipPawn.h"
#include "World/GreyboxBootstrap.h"
#include "Characters/NPC/DriftwakeQuestNPC.h"
#include "Characters/NPC/DriftwakeCosmeticsVendor.h"
#include "Characters/AI/DriftwakeRaiderBrainComponent.h"
#include "Raids/AI/RaiderCharacter.h"
#include "World/WorldSiteMarker.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

ADriftwakeGameMode::ADriftwakeGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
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
	SpawnHavenServices();

	if (ADriftwakeGameState* GS = GetGameState<ADriftwakeGameState>())
	{
		GS->SetCurrentPlanet(Planet);
		GS->bCombatEnabled = bCombatEnabled;
		GS->bSafeZone = bSafeZone;
		if (Planet == EDriftwakePlanet::Ashwake)
		{
			GS->StartRaidClock();
		}
	}
}

void ADriftwakeGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AttachRaiderBrains();
	if (ADriftwakeGameState* GS = GetGameState<ADriftwakeGameState>())
	{
		GS->TickRaidClock(DeltaSeconds);
	}
}

void ADriftwakeGameMode::SpawnHavenServices()
{
	if (Planet != EDriftwakePlanet::Haven || !HasAuthority() || !GetWorld())
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	const FVector MiraLoc = AWorldSiteMarker::LocationOr(this, TEXT("Haven_Quest_MiraQuill"), FVector(-1800.f, 200.f, 90.f), 6.f);
	const FVector OrrinLoc = AWorldSiteMarker::LocationOr(this, TEXT("Haven_Quest_OrrinBell"), FVector(1800.f, -400.f, 90.f), 6.f);
	const FVector ShopLoc = AWorldSiteMarker::LocationOr(this, TEXT("Haven_CosmeticsShop"), FVector(2200.f, 400.f, 180.f), -84.f);

	if (ADriftwakeQuestNPC* Mira = GetWorld()->SpawnActor<ADriftwakeQuestNPC>(ADriftwakeQuestNPC::StaticClass(), MiraLoc, FRotator(0.f, 180.f, 0.f), Params))
	{
		Mira->NPCId = TEXT("mira");
		Mira->DisplayName = FText::FromString(TEXT("Mira Quill"));
	}
	if (ADriftwakeQuestNPC* Orrin = GetWorld()->SpawnActor<ADriftwakeQuestNPC>(ADriftwakeQuestNPC::StaticClass(), OrrinLoc, FRotator(0.f, 180.f, 0.f), Params))
	{
		Orrin->NPCId = TEXT("orrin");
		Orrin->DisplayName = FText::FromString(TEXT("Orrin Bell"));
	}
	GetWorld()->SpawnActor<ADriftwakeCosmeticsVendor>(ADriftwakeCosmeticsVendor::StaticClass(), ShopLoc, FRotator(0.f, 180.f, 0.f), Params);
}

void ADriftwakeGameMode::AttachRaiderBrains()
{
	if ((Planet != EDriftwakePlanet::Ashwake && Planet != EDriftwakePlanet::Homestead) || !HasAuthority() || !GetWorld())
	{
		return;
	}

	TArray<AActor*> Raiders;
	UGameplayStatics::GetAllActorsOfClass(this, ARaiderCharacter::StaticClass(), Raiders);
	for (AActor* Actor : Raiders)
	{
		if (Actor && !Actor->FindComponentByClass<UDriftwakeRaiderBrainComponent>())
		{
			UDriftwakeRaiderBrainComponent* Brain = NewObject<UDriftwakeRaiderBrainComponent>(Actor, TEXT("RaiderBrain"));
			Actor->AddInstanceComponent(Brain);
			Brain->RegisterComponent();
		}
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
