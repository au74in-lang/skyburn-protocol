// Copyright Driftwake. All Rights Reserved.

#include "Raids/StarMapSubsystem.h"
#include "Raids/RaidInstanceSubsystem.h"
#include "Raids/RaidPresentationSubsystem.h"
#include "Raids/Save/PersistenceSubsystem.h"
#include "Framework/DriftwakePlayerController.h"
#include "Framework/DriftwakeGameState.h"
#include "Characters/DriftwakeCharacter.h"
#include "Ships/DriftwakeShipPawn.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "TimerManager.h"

void UStarMapSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	CurrentPlanet = EDriftwakePlanet::Haven;
}

FName UStarMapSubsystem::GetMapName(EDriftwakePlanet Planet) const
{
	switch (Planet)
	{
	case EDriftwakePlanet::Homestead: return FName(TEXT("/Game/Maps/L_Homestead"));
	case EDriftwakePlanet::Ashwake: return FName(TEXT("/Game/Maps/L_Ashwake"));
	case EDriftwakePlanet::Haven:
	default: return FName(TEXT("/Game/Maps/L_Haven"));
	}
}

FString UStarMapSubsystem::GetGameModeOption(EDriftwakePlanet Planet) const
{
	switch (Planet)
	{
	case EDriftwakePlanet::Homestead: return TEXT("/Script/Driftwake.HomesteadGameMode");
	case EDriftwakePlanet::Ashwake: return TEXT("/Script/Driftwake.AshwakeGameMode");
	case EDriftwakePlanet::Haven:
	default: return TEXT("/Script/Driftwake.HavenGameMode");
	}
}

FString UStarMapSubsystem::GetTravelURL(EDriftwakePlanet Planet) const
{
	return FString::Printf(TEXT("%s?game=%s"), *GetMapName(Planet).ToString(), *GetGameModeOption(Planet));
}

void UStarMapSubsystem::ShowTransition(const FText& Destination)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (URaidPresentationSubsystem* Presentation = World->GetSubsystem<URaidPresentationSubsystem>())
	{
		Presentation->ShowTravelTransition(Destination);
	}
}

void UStarMapSubsystem::BeginAtmosphereExit(APlayerController* Controller)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (Controller && World->GetNetMode() != NM_Client)
	{
		const ADriftwakeGameState* GS = World->GetGameState<ADriftwakeGameState>();
		const bool bAshwake = GS && GS->GetCurrentPlanet() == EDriftwakePlanet::Ashwake;
		const bool bAliveShip = Cast<ADriftwakeShipPawn>(Controller->GetPawn()) != nullptr;
		bool bAlive = true;
		if (const ADriftwakeCharacter* Character = Cast<ADriftwakeCharacter>(Controller->GetPawn()))
		{
			bAlive = !Character->IsDead();
		}

		if (bAshwake && bAlive && bAliveShip)
		{
			if (URaidInstanceSubsystem* Raid = World->GetSubsystem<URaidInstanceSubsystem>())
			{
				if (!Raid->HasExtracted(Controller) && !Raid->IsPlayerLockedOut(Controller))
				{
					Raid->CompleteExtraction(Controller);
				}
			}
		}
	}

	bStarMapOpen = true;

	const bool bShipStarMap = Controller && Cast<ADriftwakeShipPawn>(Controller->GetPawn()) != nullptr;
	if (bShipStarMap)
	{
		if (ADriftwakePlayerController* DPC = Cast<ADriftwakePlayerController>(Controller))
		{
			DPC->HideStarMap();
		}
		return;
	}

	if (ADriftwakePlayerController* DPC = Cast<ADriftwakePlayerController>(Controller))
	{
		DPC->ShowStarMap();
	}

	FTimerHandle Handle;
	World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda([this, Controller]()
	{
		if (ADriftwakePlayerController* DPC = Cast<ADriftwakePlayerController>(Controller))
		{
			DPC->ShowStarMap();
		}
	}), 1.25f, false);
}

void UStarMapSubsystem::TravelToPlanet(EDriftwakePlanet Planet)
{
	bStarMapOpen = false;
	CurrentPlanet = Planet;

	FText Destination = FText::FromString(TEXT("Traveling"));
	switch (Planet)
	{
	case EDriftwakePlanet::Homestead: Destination = FText::FromString(TEXT("Traveling to Homestead")); break;
	case EDriftwakePlanet::Ashwake: Destination = FText::FromString(TEXT("Traveling to Ashwake")); break;
	default: Destination = FText::FromString(TEXT("Traveling to Haven")); break;
	}
	ShowTransition(Destination);

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (UPersistenceSubsystem* Persist = GetGameInstance() ? GetGameInstance()->GetSubsystem<UPersistenceSubsystem>() : nullptr)
	{
		Persist->SaveAllFromWorld(World);
	}

	World->GetTimerManager().SetTimer(TravelTimer, FTimerDelegate::CreateLambda([this, Planet]()
	{
		ExecuteTravel(Planet);
	}), 1.15f, false);
}

void UStarMapSubsystem::ExecuteTravel(EDriftwakePlanet Planet)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FString URL = GetTravelURL(Planet);
	if (World->GetNetMode() == NM_ListenServer || World->GetNetMode() == NM_DedicatedServer)
	{
		World->ServerTravel(URL);
	}
	else
	{
		const FString Options = FString::Printf(TEXT("game=%s"), *GetGameModeOption(Planet));
		UGameplayStatics::OpenLevel(this, GetMapName(Planet), true, Options);
	}
}
