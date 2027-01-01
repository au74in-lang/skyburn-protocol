// Copyright Driftwake. All Rights Reserved.

#include "Raids/HavenSafeZoneSubsystem.h"
#include "Framework/DriftwakeGameState.h"
#include "Framework/DriftwakePlayerState.h"
#include "Combat/DriftwakeAttributeSet.h"
#include "Characters/DriftwakeCharacter.h"
#include "Core/DriftwakeTypes.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

void UHavenSafeZoneSubsystem::Tick(float DeltaTime)
{
	(void)DeltaTime;
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client)
	{
		return;
	}

	const ADriftwakeGameState* GS = World->GetGameState<ADriftwakeGameState>();
	if (!GS || (!GS->bSafeZone && GS->GetCurrentPlanet() != EDriftwakePlanet::Haven))
	{
		return;
	}

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		if (!PC)
		{
			continue;
		}

		if (ADriftwakePlayerState* PS = PC->GetPlayerState<ADriftwakePlayerState>())
		{
			if (UDriftwakeAttributeSet* Attr = PS->GetAttributeSet())
			{
				if (Attr->GetHealth() < DriftwakeConstants::MaxHealth)
				{
					Attr->SetHealth(DriftwakeConstants::MaxHealth);
				}
				if (Attr->GetShield() < Attr->GetMaxShield())
				{
					Attr->SetShield(Attr->GetMaxShield());
				}
			}
		}

		if (ADriftwakeCharacter* Character = Cast<ADriftwakeCharacter>(PC->GetPawn()))
		{
			if (Character->IsDead())
			{
				Character->ResetForRespawn();
			}
		}
	}
}

TStatId UHavenSafeZoneSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHavenSafeZoneSubsystem, STATGROUP_Tickables);
}
