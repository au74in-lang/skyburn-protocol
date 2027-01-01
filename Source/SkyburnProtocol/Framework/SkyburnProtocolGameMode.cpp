// Copyright Skyburn Protocol. All Rights Reserved.

#include "Framework/SkyburnProtocolGameMode.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Framework/SkyburnProtocolHUD.h"
#include "Characters/SkyburnProtocolCharacter.h"
#include "Ships/SkyburnProtocolShipPawn.h"
#include "World/GreyboxBootstrap.h"
#include "Characters/NPC/SkyburnProtocolQuestNPC.h"
#include "Characters/NPC/SkyburnProtocolCosmeticsVendor.h"
#include "Characters/AI/SkyburnProtocolRaiderBrainComponent.h"
#include "Raids/AI/RaiderCharacter.h"
#include "World/WorldSiteMarker.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

ASkyburnProtocolGameMode::ASkyburnProtocolGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	GameStateClass = ASkyburnProtocolGameState::StaticClass();
	PlayerStateClass = ASkyburnProtocolPlayerState::StaticClass();
	PlayerControllerClass = ASkyburnProtocolPlayerController::StaticClass();
	DefaultPawnClass = ASkyburnProtocolCharacter::StaticClass();
	HUDClass = ASkyburnProtocolHUD::StaticClass();
}

void ASkyburnProtocolGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	ConfigurePlanetRules();
}

void ASkyburnProtocolGameMode::ConfigurePlanetRules()
{
}

void ASkyburnProtocolGameMode::StartPlay()
{
	// PlayerStart must exist before GameMode restarts players.
	EnsureGreybox();
	Super::StartPlay();
	SpawnHavenServices();

	if (ASkyburnProtocolGameState* GS = GetGameState<ASkyburnProtocolGameState>())
	{
		GS->SetCurrentPlanet(Planet);
		GS->bCombatEnabled = bCombatEnabled;
		GS->bSafeZone = bSafeZone;
		if (Planet == ESkyburnProtocolPlanet::Ashwake)
		{
			GS->StartRaidClock();
		}
	}
}

void ASkyburnProtocolGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AttachRaiderBrains();
	if (ASkyburnProtocolGameState* GS = GetGameState<ASkyburnProtocolGameState>())
	{
		GS->TickRaidClock(DeltaSeconds);
	}
}

void ASkyburnProtocolGameMode::SpawnHavenServices()
{
	if (Planet != ESkyburnProtocolPlanet::Haven || !HasAuthority() || !GetWorld())
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	const FVector MiraLoc = AWorldSiteMarker::LocationOr(this, TEXT("Haven_Quest_MiraQuill"), FVector(-1400.f, -2000.f, 90.f), 6.f);
	const FVector OrrinLoc = AWorldSiteMarker::LocationOr(this, TEXT("Haven_Quest_OrrinBell"), FVector(1200.f, -2500.f, 90.f), 6.f);
	const FVector ShopLoc = AWorldSiteMarker::LocationOr(this, TEXT("Haven_CosmeticsShop"), FVector(1400.f, -1800.f, 120.f), -84.f);

	if (ASkyburnProtocolQuestNPC* Mira = GetWorld()->SpawnActor<ASkyburnProtocolQuestNPC>(ASkyburnProtocolQuestNPC::StaticClass(), MiraLoc, FRotator(0.f, 180.f, 0.f), Params))
	{
		Mira->NPCId = TEXT("mira");
		Mira->DisplayName = FText::FromString(TEXT("Mira Quill"));
		Mira->ApplyAppearance();
	}
	if (ASkyburnProtocolQuestNPC* Orrin = GetWorld()->SpawnActor<ASkyburnProtocolQuestNPC>(ASkyburnProtocolQuestNPC::StaticClass(), OrrinLoc, FRotator(0.f, 180.f, 0.f), Params))
	{
		Orrin->NPCId = TEXT("orrin");
		Orrin->DisplayName = FText::FromString(TEXT("Orrin Bell"));
		Orrin->ApplyAppearance();
	}
	GetWorld()->SpawnActor<ASkyburnProtocolCosmeticsVendor>(ASkyburnProtocolCosmeticsVendor::StaticClass(), ShopLoc, FRotator(0.f, 180.f, 0.f), Params);
}

void ASkyburnProtocolGameMode::AttachRaiderBrains()
{
	if ((Planet != ESkyburnProtocolPlanet::Ashwake && Planet != ESkyburnProtocolPlanet::Homestead) || !HasAuthority() || !GetWorld())
	{
		return;
	}

	TArray<AActor*> Raiders;
	UGameplayStatics::GetAllActorsOfClass(this, ARaiderCharacter::StaticClass(), Raiders);
	for (AActor* Actor : Raiders)
	{
		if (Actor && !Actor->FindComponentByClass<USkyburnProtocolRaiderBrainComponent>())
		{
			USkyburnProtocolRaiderBrainComponent* Brain = NewObject<USkyburnProtocolRaiderBrainComponent>(Actor, TEXT("RaiderBrain"));
			Actor->AddInstanceComponent(Brain);
			Brain->RegisterComponent();
		}
	}
}

void ASkyburnProtocolGameMode::EnsureGreybox()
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

void ASkyburnProtocolGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	SpawnStarterShipFor(NewPlayer);
}

AActor* ASkyburnProtocolGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	EnsureGreybox();
	if (AActor* Start = Super::ChoosePlayerStart_Implementation(Player))
	{
		return Start;
	}

	TArray<AActor*> Starts;
	UGameplayStatics::GetAllActorsOfClass(this, APlayerStart::StaticClass(), Starts);
	return Starts.Num() > 0 ? Starts[0] : nullptr;
}

void ASkyburnProtocolGameMode::SpawnStarterShipFor(APlayerController* Player)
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
	if (ASkyburnProtocolShipPawn* Ship = GetWorld()->SpawnActor<ASkyburnProtocolShipPawn>(ASkyburnProtocolShipPawn::StaticClass(), ShipLoc, FRotator::ZeroRotator, Params))
	{
		ESkyburnProtocolShipId ShipId = ESkyburnProtocolShipId::LoanSkiff;
		if (ASkyburnProtocolPlayerState* PS = Player->GetPlayerState<ASkyburnProtocolPlayerState>())
		{
			ShipId = PS->GetOwnedShip();
		}
		Ship->ApplyShipId(ShipId);
		Ship->SetOwnerController(Player);
	}
}
