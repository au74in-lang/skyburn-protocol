// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/SessionFlowSubsystem.h"
#include "Raids/Save/PersistenceSubsystem.h"
#include "Raids/HomeRaidSubsystem.h"
#include "Raids/RaidInstanceSubsystem.h"
#include "Raids/StarMapSubsystem.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Ships/SkyburnProtocolShipPawn.h"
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

	if (const ASkyburnProtocolGameState* GS = World->GetGameState<ASkyburnProtocolGameState>())
	{
		if (GS->GetCurrentPlanet() == ESkyburnProtocolPlanet::Homestead)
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

	if (!Controller->GetPlayerState<ASkyburnProtocolPlayerState>())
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

	const ASkyburnProtocolGameState* GS = World->GetGameState<ASkyburnProtocolGameState>();
	const bool bRaidEqualStart = GS && GS->GetCurrentPlanet() == ESkyburnProtocolPlanet::Ashwake;
	Persist->ApplyLoadedState(Controller, bRaidEqualStart);

	if (bRaidEqualStart)
	{
		TArray<AActor*> Ships;
		UGameplayStatics::GetAllActorsOfClass(World, ASkyburnProtocolShipPawn::StaticClass(), Ships);
		for (AActor* Actor : Ships)
		{
			if (ASkyburnProtocolShipPawn* Ship = Cast<ASkyburnProtocolShipPawn>(Actor))
			{
				Ship->ApplyShipId(ESkyburnProtocolShipId::LoanSkiff);
			}
		}

		if (URaidInstanceSubsystem* Raid = World->GetSubsystem<URaidInstanceSubsystem>())
		{
			if (Raid->IsPlayerLockedOut(Controller))
			{
				if (UStarMapSubsystem* StarMap = GI->GetSubsystem<UStarMapSubsystem>())
				{
					StarMap->TravelToPlanet(ESkyburnProtocolPlanet::Haven);
				}
			}
		}
	}

	AppliedPlayers.Add(Controller->GetUniqueID());
}
