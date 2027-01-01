// Copyright Skyburn Protocol. All Rights Reserved.

#include "Framework/SkyburnProtocolGameState.h"
#include "Net/UnrealNetwork.h"

ASkyburnProtocolGameState::ASkyburnProtocolGameState()
{
	bReplicates = true;
}

void ASkyburnProtocolGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASkyburnProtocolGameState, CurrentPlanet);
	DOREPLIFETIME(ASkyburnProtocolGameState, bCombatEnabled);
	DOREPLIFETIME(ASkyburnProtocolGameState, bSafeZone);
	DOREPLIFETIME(ASkyburnProtocolGameState, LastEvent);
	DOREPLIFETIME(ASkyburnProtocolGameState, RaidTimeRemaining);
}

void ASkyburnProtocolGameState::StartRaidClock()
{
	if (HasAuthority())
	{
		RaidTimeRemaining = SkyburnProtocolConstants::RaidClockSeconds;
	}
}

void ASkyburnProtocolGameState::TickRaidClock(float DeltaSeconds)
{
	if (HasAuthority() && RaidTimeRemaining > 0.f)
	{
		RaidTimeRemaining = FMath::Max(0.f, RaidTimeRemaining - DeltaSeconds);
	}
}

void ASkyburnProtocolGameState::SetCurrentPlanet(ESkyburnProtocolPlanet Planet)
{
	if (HasAuthority())
	{
		CurrentPlanet = Planet;
	}
}

void ASkyburnProtocolGameState::BroadcastEvent(const FText& Message)
{
	if (HasAuthority())
	{
		LastEvent = Message;
		OnEventBanner.Broadcast(Message);
	}
}

void ASkyburnProtocolGameState::OnRep_CurrentPlanet()
{
}

void ASkyburnProtocolGameState::OnRep_LastEvent()
{
	OnEventBanner.Broadcast(LastEvent);
}
