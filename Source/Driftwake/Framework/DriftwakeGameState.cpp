// Copyright Driftwake. All Rights Reserved.

#include "Framework/DriftwakeGameState.h"
#include "Net/UnrealNetwork.h"

ADriftwakeGameState::ADriftwakeGameState()
{
	bReplicates = true;
}

void ADriftwakeGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADriftwakeGameState, CurrentPlanet);
	DOREPLIFETIME(ADriftwakeGameState, bCombatEnabled);
	DOREPLIFETIME(ADriftwakeGameState, bSafeZone);
	DOREPLIFETIME(ADriftwakeGameState, LastEvent);
}

void ADriftwakeGameState::SetCurrentPlanet(EDriftwakePlanet Planet)
{
	if (HasAuthority())
	{
		CurrentPlanet = Planet;
	}
}

void ADriftwakeGameState::BroadcastEvent(const FText& Message)
{
	if (HasAuthority())
	{
		LastEvent = Message;
		OnEventBanner.Broadcast(Message);
	}
}

void ADriftwakeGameState::OnRep_CurrentPlanet()
{
}

void ADriftwakeGameState::OnRep_LastEvent()
{
	OnEventBanner.Broadcast(LastEvent);
}
