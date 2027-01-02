// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/RespawnSubsystem.h"
#include "Raids/RaidInstanceSubsystem.h"
#include "Raids/StarMapSubsystem.h"
#include "Raids/Save/PersistenceSubsystem.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Characters/SkyburnProtocolCharacter.h"
#include "Core/SkyburnProtocolTypes.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"

void URespawnSubsystem::Tick(float DeltaTime)
{
	(void)DeltaTime;
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client)
	{
		return;
	}

	const float Now = World->GetTimeSeconds();
	for (FSkyburnProtocolRespawnState& State : States)
	{
		APlayerController* PC = State.Controller.Get();
		if (!PC)
		{
			continue;
		}

		if (State.DeathCount > 0 && (Now - State.LastDeathTime) >= SkyburnProtocolConstants::RespawnResetIdleSeconds)
		{
			State.DeathCount = 0;
			if (ASkyburnProtocolPlayerState* PS = PC->GetPlayerState<ASkyburnProtocolPlayerState>())
			{
				PS->ConsecutiveDeaths = 0;
			}
		}

		if (State.bWaiting)
		{
			const float Remaining = FMath::Max(0.f, State.RespawnReadyTime - Now);
			if (ASkyburnProtocolPlayerController* DPC = Cast<ASkyburnProtocolPlayerController>(PC))
			{
				ASkyburnProtocolPlayerState* PS = PC->GetPlayerState<ASkyburnProtocolPlayerState>();
				DPC->ShowRespawnMenu(Remaining, PS && PS->IsHomeowner());
			}

			if (Remaining <= 0.f)
			{
				ASkyburnProtocolPlayerState* PS = PC->GetPlayerState<ASkyburnProtocolPlayerState>();
				if (!PS || !PS->IsHomeowner())
				{
					FinishRespawn(PC, ESkyburnProtocolRespawnChoice::Haven);
				}
			}
		}
	}
}

TStatId URespawnSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(URespawnSubsystem, STATGROUP_Tickables);
}

FSkyburnProtocolRespawnState* URespawnSubsystem::FindState(APlayerController* Controller)
{
	return States.FindByPredicate([Controller](const FSkyburnProtocolRespawnState& S)
	{
		return S.Controller.Get() == Controller;
	});
}

const FSkyburnProtocolRespawnState* URespawnSubsystem::FindState(APlayerController* Controller) const
{
	return States.FindByPredicate([Controller](const FSkyburnProtocolRespawnState& S)
	{
		return S.Controller.Get() == Controller;
	});
}

ESkyburnProtocolPlanet URespawnSubsystem::GetCurrentPlanet() const
{
	if (const ASkyburnProtocolGameState* GS = GetWorld() ? GetWorld()->GetGameState<ASkyburnProtocolGameState>() : nullptr)
	{
		return GS->GetCurrentPlanet();
	}
	return ESkyburnProtocolPlanet::Haven;
}

void URespawnSubsystem::NotifyDied(APlayerController* Controller)
{
	if (!Controller || !GetWorld() || GetWorld()->GetNetMode() == NM_Client)
	{
		return;
	}

	FSkyburnProtocolRespawnState* State = FindState(Controller);
	if (!State)
	{
		FSkyburnProtocolRespawnState NewState;
		NewState.Controller = Controller;
		States.Add(NewState);
		State = &States.Last();
	}

	const float Now = GetWorld()->GetTimeSeconds();
	if ((Now - State->LastDeathTime) >= SkyburnProtocolConstants::RespawnResetIdleSeconds)
	{
		State->DeathCount = 0;
	}

	State->DeathCount += 1;
	State->LastDeathTime = Now;
	const float Delay = SkyburnProtocolConstants::RespawnBaseSeconds + SkyburnProtocolConstants::RespawnSecondsPerDeath * static_cast<float>(State->DeathCount - 1);
	State->RespawnReadyTime = Now + Delay;
	State->bWaiting = true;
	if (ASkyburnProtocolPlayerController* InitialPC = Cast<ASkyburnProtocolPlayerController>(Controller))
	{
		const ASkyburnProtocolPlayerState* InitialPS = Controller->GetPlayerState<ASkyburnProtocolPlayerState>();
		InitialPC->ShowRespawnMenu(Delay, InitialPS && InitialPS->IsHomeowner());
	}

	if (ASkyburnProtocolPlayerState* PS = Controller->GetPlayerState<ASkyburnProtocolPlayerState>())
	{
		PS->ConsecutiveDeaths = State->DeathCount;
		PS->LastDeathWorldTime = Now;
	}

	if (GetCurrentPlanet() == ESkyburnProtocolPlanet::Ashwake)
	{
		if (URaidInstanceSubsystem* Raid = GetWorld()->GetSubsystem<URaidInstanceSubsystem>())
		{
			Raid->LockOutPlayer(Controller);
		}
	}

	if (UGameInstance* GI = GetWorld()->GetGameInstance())
	{
		if (UPersistenceSubsystem* Persist = GI->GetSubsystem<UPersistenceSubsystem>())
		{
			Persist->CapturePlayer(Controller, false);
			Persist->SaveAllFromWorld(GetWorld());
		}
	}
}

void URespawnSubsystem::NotifyKill(APlayerController* Controller)
{
	ResetDeathCount(Controller);
}

void URespawnSubsystem::NotifyExtracted(APlayerController* Controller)
{
	ResetDeathCount(Controller);
}

void URespawnSubsystem::ResetDeathCount(APlayerController* Controller)
{
	if (FSkyburnProtocolRespawnState* State = FindState(Controller))
	{
		State->DeathCount = 0;
	}
	if (Controller)
	{
		if (ASkyburnProtocolPlayerState* PS = Controller->GetPlayerState<ASkyburnProtocolPlayerState>())
		{
			PS->ConsecutiveDeaths = 0;
		}
	}
}

float URespawnSubsystem::GetRemainingSeconds(APlayerController* Controller) const
{
	if (const FSkyburnProtocolRespawnState* State = FindState(Controller))
	{
		if (State->bWaiting && GetWorld())
		{
			return FMath::Max(0.f, State->RespawnReadyTime - GetWorld()->GetTimeSeconds());
		}
	}
	return 0.f;
}

bool URespawnSubsystem::IsWaiting(APlayerController* Controller) const
{
	if (const FSkyburnProtocolRespawnState* State = FindState(Controller))
	{
		return State->bWaiting;
	}
	return false;
}

void URespawnSubsystem::ConfirmRespawn(APlayerController* Controller, ESkyburnProtocolRespawnChoice Choice)
{
	if (!Controller || !GetWorld() || GetWorld()->GetNetMode() == NM_Client)
	{
		return;
	}

	FSkyburnProtocolRespawnState* State = FindState(Controller);
	if (!State || !State->bWaiting)
	{
		return;
	}

	if (GetWorld()->GetTimeSeconds() < State->RespawnReadyTime)
	{
		return;
	}

	ASkyburnProtocolPlayerState* PS = Controller->GetPlayerState<ASkyburnProtocolPlayerState>();
	if (Choice == ESkyburnProtocolRespawnChoice::Home && (!PS || !PS->IsHomeowner()))
	{
		Choice = ESkyburnProtocolRespawnChoice::Haven;
	}

	FinishRespawn(Controller, Choice);
}

void URespawnSubsystem::FinishRespawn(APlayerController* Controller, ESkyburnProtocolRespawnChoice Choice)
{
	if (!Controller)
	{
		return;
	}

	if (FSkyburnProtocolRespawnState* State = FindState(Controller))
	{
		State->bWaiting = false;
	}

	const ESkyburnProtocolPlanet Planet = GetCurrentPlanet();
	UStarMapSubsystem* StarMap = GetWorld()->GetGameInstance() ? GetWorld()->GetGameInstance()->GetSubsystem<UStarMapSubsystem>() : nullptr;

	if (ASkyburnProtocolPlayerController* DPC = Cast<ASkyburnProtocolPlayerController>(Controller))
	{
		const bool bSameMap = Choice != ESkyburnProtocolRespawnChoice::Haven && Planet == ESkyburnProtocolPlanet::Homestead;
		if (!bSameMap && StarMap)
		{
			DPC->DeathRespawnTravel();
		}
		DPC->HideRespawnMenu();
	}

	if (Choice == ESkyburnProtocolRespawnChoice::Haven)
	{
		if (StarMap)
		{
			StarMap->TravelToPlanet(ESkyburnProtocolPlanet::Haven);
		}
		return;
	}

	// Homeowners may return to Homestead. After an Ashwake death they never re-enter that instance.
	if (Planet == ESkyburnProtocolPlanet::Homestead)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		const FVector Loc = Controller->GetPawn() ? Controller->GetPawn()->GetActorLocation() + FVector(0.f, 0.f, 80.f) : FVector(0.f, 0.f, 120.f);
		if (ASkyburnProtocolCharacter* NewChar = GetWorld()->SpawnActor<ASkyburnProtocolCharacter>(ASkyburnProtocolCharacter::StaticClass(), Loc, FRotator::ZeroRotator, Params))
		{
			if (APawn* Old = Controller->GetPawn())
			{
				Controller->UnPossess();
				Old->Destroy();
			}
			Controller->Possess(NewChar);
			NewChar->ResetForRespawn();
		}
		return;
	}

	if (StarMap)
	{
		StarMap->TravelToPlanet(ESkyburnProtocolPlanet::Homestead);
	}
}
