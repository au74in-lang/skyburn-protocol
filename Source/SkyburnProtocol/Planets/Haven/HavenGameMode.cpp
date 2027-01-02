// Copyright Skyburn Protocol. All Rights Reserved.

#include "Planets/Haven/HavenGameMode.h"
#include "GameFramework/GameSession.h"
#include "EngineUtils.h"
#include "Ships/SkyburnProtocolShipPawn.h"
#include "GameFramework/PlayerController.h"

AHavenGameMode::AHavenGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	Planet = ESkyburnProtocolPlanet::Haven;
	bCombatEnabled = false;
	bSafeZone = true;
}

void AHavenGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	if (GameSession)
	{
		GameSession->MaxPlayers = HavenMaxPlayers;
	}
}

void AHavenGameMode::BeginPlay()
{
	Super::BeginPlay();
	if (GameSession)
	{
		GameSession->MaxPlayers = HavenMaxPlayers;
	}
	CacheCircularHangarGate();
}

void AHavenGameMode::ConfigurePlanetRules()
{
	Planet = ESkyburnProtocolPlanet::Haven;
	bCombatEnabled = false;
	bSafeZone = true;
}

void AHavenGameMode::CacheCircularHangarGate()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (!Actor) continue;
		const FString Label = Actor->GetActorNameOrLabel();
		if (Label == TEXT("HI_RoundDome_DoorLeaf_L"))
		{
			GateLeafLeft = Actor;
		}
		else if (Label == TEXT("HI_RoundDome_DoorLeaf_R"))
		{
			GateLeafRight = Actor;
		}
	}
}

void AHavenGameMode::UpdateCircularHangarGate(float DeltaSeconds)
{
	if (!GateLeafLeft.IsValid() || !GateLeafRight.IsValid())
	{
		return;
	}
	const FVector DomeCenter(2400.f, -2200.f, 445.f);
	const FVector EastGateCenter(8400.f, -2200.f, 1000.f);
	bool bShouldOpen = false;

	if (UWorld* World = GetWorld())
	{
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			if (const APlayerController* PC = It->Get())
			{
				if (const APawn* Pawn = PC->GetPawn())
				{
					const FVector Loc = Pawn->GetActorLocation();
					if (FVector::Dist2D(Loc, DomeCenter) < 6800.f || FVector::Dist2D(Loc, EastGateCenter) < 7500.f)
					{
						bShouldOpen = true;
						break;
					}
				}
			}
		}
		if (!bShouldOpen)
		{
			for (TActorIterator<ASkyburnProtocolShipPawn> It(World); It; ++It)
			{
				if (const ASkyburnProtocolShipPawn* Ship = *It)
				{
					const FVector Loc = Ship->GetActorLocation();
					if (FVector::Dist2D(Loc, EastGateCenter) < 7500.f && !Ship->IsLanded())
					{
						bShouldOpen = true;
						break;
					}
				}
			}
		}
	}

	const float TargetAlpha = bShouldOpen ? 1.f : 0.f;
	GateOpenAlpha = FMath::FInterpTo(GateOpenAlpha, TargetAlpha, DeltaSeconds, 2.2f);
	// Curved sliding leaves rotate +-45 deg around the circular dome center (replaces vertical lift).
	GateLeafLeft->SetActorRotation(FRotator(0.f, 45.f * GateOpenAlpha, 0.f));
	GateLeafRight->SetActorRotation(FRotator(0.f, -45.f * GateOpenAlpha, 0.f));
}

void AHavenGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateCircularHangarGate(DeltaSeconds);
}
