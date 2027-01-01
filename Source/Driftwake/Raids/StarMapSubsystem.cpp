// Copyright Driftwake. All Rights Reserved.

#include "Raids/StarMapSubsystem.h"
#include "Framework/DriftwakePlayerController.h"
#include "Framework/DriftwakeGameInstance.h"
#include "Core/DriftwakeDataCatalog.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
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

void UStarMapSubsystem::BeginAtmosphereExit(APlayerController* Controller)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	bStarMapOpen = true;

	if (ADriftwakePlayerController* DPC = Cast<ADriftwakePlayerController>(Controller))
	{
		DPC->ShowStarMap();
	}

	// Transition beat before destination picking.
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

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FName MapName = GetMapName(Planet);
	if (World->GetNetMode() == NM_ListenServer || World->GetNetMode() == NM_DedicatedServer)
	{
		World->ServerTravel(MapName.ToString());
	}
	else
	{
		UGameplayStatics::OpenLevel(this, MapName);
	}
}
