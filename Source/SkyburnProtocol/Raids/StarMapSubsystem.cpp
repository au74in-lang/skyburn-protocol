// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/StarMapSubsystem.h"
#include "Raids/RaidInstanceSubsystem.h"
#include "Raids/RaidPresentationSubsystem.h"
#include "Raids/Save/PersistenceSubsystem.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Characters/SkyburnProtocolCharacter.h"
#include "Ships/SkyburnProtocolShipPawn.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "TimerManager.h"

void UStarMapSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	CurrentPlanet = ESkyburnProtocolPlanet::Haven;
}

FName UStarMapSubsystem::GetMapName(ESkyburnProtocolPlanet Planet) const
{
	switch (Planet)
	{
	case ESkyburnProtocolPlanet::Homestead: return FName(TEXT("/Game/Maps/L_Homestead"));
	case ESkyburnProtocolPlanet::Ashwake: return FName(TEXT("/Game/Maps/L_Ashwake"));
	case ESkyburnProtocolPlanet::Haven:
	default: return FName(TEXT("/Game/Maps/L_Haven_Island"));
	}
}

FString UStarMapSubsystem::GetGameModeOption(ESkyburnProtocolPlanet Planet) const
{
	switch (Planet)
	{
	case ESkyburnProtocolPlanet::Homestead: return TEXT("/Script/SkyburnProtocol.HomesteadGameMode");
	case ESkyburnProtocolPlanet::Ashwake: return TEXT("/Script/SkyburnProtocol.AshwakeGameMode");
	case ESkyburnProtocolPlanet::Haven:
	default: return TEXT("/Script/SkyburnProtocol.HavenGameMode");
	}
}

FString UStarMapSubsystem::GetTravelURL(ESkyburnProtocolPlanet Planet) const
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
		const ASkyburnProtocolGameState* GS = World->GetGameState<ASkyburnProtocolGameState>();
		const bool bAshwake = GS && GS->GetCurrentPlanet() == ESkyburnProtocolPlanet::Ashwake;
		const bool bAliveShip = Cast<ASkyburnProtocolShipPawn>(Controller->GetPawn()) != nullptr;
		bool bAlive = true;
		if (const ASkyburnProtocolCharacter* Character = Cast<ASkyburnProtocolCharacter>(Controller->GetPawn()))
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

	const bool bShipStarMap = Controller && Cast<ASkyburnProtocolShipPawn>(Controller->GetPawn()) != nullptr;
	if (bShipStarMap)
	{
		if (ASkyburnProtocolPlayerController* DPC = Cast<ASkyburnProtocolPlayerController>(Controller))
		{
			DPC->HideStarMap();
		}
		return;
	}

	if (ASkyburnProtocolPlayerController* DPC = Cast<ASkyburnProtocolPlayerController>(Controller))
	{
		DPC->ShowStarMap();
	}

	FTimerHandle Handle;
	World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda([this, Controller]()
	{
		if (ASkyburnProtocolPlayerController* DPC = Cast<ASkyburnProtocolPlayerController>(Controller))
		{
			DPC->ShowStarMap();
		}
	}), 1.25f, false);
}

void UStarMapSubsystem::TravelToPlanet(ESkyburnProtocolPlanet Planet)
{
	bStarMapOpen = false;
	CurrentPlanet = Planet;

	FText Destination = FText::FromString(TEXT("Traveling"));
	switch (Planet)
	{
	case ESkyburnProtocolPlanet::Homestead: Destination = FText::FromString(TEXT("Traveling to Homestead")); break;
	case ESkyburnProtocolPlanet::Ashwake: Destination = FText::FromString(TEXT("Traveling to Ashwake")); break;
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

void UStarMapSubsystem::ExecuteTravel(ESkyburnProtocolPlanet Planet)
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
