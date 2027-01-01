// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/HavenSafeZoneSubsystem.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Combat/SkyburnProtocolAttributeSet.h"
#include "Characters/SkyburnProtocolCharacter.h"
#include "Core/SkyburnProtocolTypes.h"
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

	const ASkyburnProtocolGameState* GS = World->GetGameState<ASkyburnProtocolGameState>();
	if (!GS || (!GS->bSafeZone && GS->GetCurrentPlanet() != ESkyburnProtocolPlanet::Haven))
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

		if (ASkyburnProtocolPlayerState* PS = PC->GetPlayerState<ASkyburnProtocolPlayerState>())
		{
			if (USkyburnProtocolAttributeSet* Attr = PS->GetAttributeSet())
			{
				if (Attr->GetHealth() < SkyburnProtocolConstants::MaxHealth)
				{
					Attr->SetHealth(SkyburnProtocolConstants::MaxHealth);
				}
				if (Attr->GetShield() < Attr->GetMaxShield())
				{
					Attr->SetShield(Attr->GetMaxShield());
				}
			}
		}

		if (ASkyburnProtocolCharacter* Character = Cast<ASkyburnProtocolCharacter>(PC->GetPawn()))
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
