// Copyright Driftwake. All Rights Reserved.

#include "Raids/SessionFlowSubsystem.h"
#include "Raids/Save/PersistenceSubsystem.h"
#include "Raids/HomeRaidSubsystem.h"
#include "Raids/RaidInstanceSubsystem.h"
#include "Raids/StarMapSubsystem.h"
#include "Framework/DriftwakeGameState.h"
#include "Framework/DriftwakePlayerState.h"
#include "Ships/DriftwakeShipPawn.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

TStatId USessionFlowSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(USessionFlowSubsystem, STATGROUP_Tickables);
}

void USessionFlowSubsystem::Tick(float DeltaTime)
{
	(void)DeltaTime;
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client)
	{
		return;
	}

	if (const ADriftwakeGameState* GS = World->GetGameState<ADriftwakeGameState>())
	{
		if (GS->GetCurrentPlanet() == EDriftwakePlanet::Homestead)
		{
			if (UHomeRaidSubsystem* Homes = World->GetSubsystem<UHomeRaidSubsystem>())
			{
				Homes->EnsureStateActor();
			}
		}
	}

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		if (APlayerController* PC = It->Get())
		{
			ApplyForController(PC);
		}
	}
}

void USessionFlowSubsystem::ApplyForController(APlayerController* Controller)
{
	if (!Controller || AppliedPlayers.Contains(Controller->GetUniqueID()))
	{
		return;
	}

	if (!Controller->GetPlayerState<ADriftwakePlayerState>())
	{
		return;
	}

	UWorld* World = GetWorld();
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	UPersistenceSubsystem* Persist = GI ? GI->GetSubsystem<UPersistenceSubsystem>() : nullptr;
	if (!Persist)
	{
		return;
	}

	const ADriftwakeGameState* GS = World->GetGameState<ADriftwakeGameState>();
	const bool bRaidEqualStart = GS && GS->GetCurrentPlanet() == EDriftwakePlanet::Ashwake;
	Persist->ApplyLoadedState(Controller, bRaidEqualStart);

	if (bRaidEqualStart)
	{
		TArray<AActor*> Ships;
		UGameplayStatics::GetAllActorsOfClass(World, ADriftwakeShipPawn::StaticClass(), Ships);
		for (AActor* Actor : Ships)
		{
			if (ADriftwakeShipPawn* Ship = Cast<ADriftwakeShipPawn>(Actor))
			{
				Ship->ApplyShipId(EDriftwakeShipId::LoanSkiff);
			}
		}

		if (URaidInstanceSubsystem* Raid = World->GetSubsystem<URaidInstanceSubsystem>())
		{
			if (Raid->IsPlayerLockedOut(Controller))
			{
				if (UStarMapSubsystem* StarMap = GI->GetSubsystem<UStarMapSubsystem>())
				{
					StarMap->TravelToPlanet(EDriftwakePlanet::Haven);
				}
			}
		}
	}

	AppliedPlayers.Add(Controller->GetUniqueID());
}
