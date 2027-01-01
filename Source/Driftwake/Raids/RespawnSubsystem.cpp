// Copyright Driftwake. All Rights Reserved.

#include "Raids/RespawnSubsystem.h"
#include "Framework/DriftwakePlayerController.h"
#include "Framework/DriftwakePlayerState.h"
#include "Framework/DriftwakeGameInstance.h"
#include "Characters/DriftwakeCharacter.h"
#include "Core/DriftwakeTypes.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

void URespawnSubsystem::Tick(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client)
	{
		return;
	}

	const float Now = World->GetTimeSeconds();
	for (FDriftwakeRespawnState& State : States)
	{
		APlayerController* PC = State.Controller.Get();
		if (!PC)
		{
			continue;
		}

		if (State.DeathCount > 0 && (Now - State.LastDeathTime) >= DriftwakeConstants::RespawnResetIdleSeconds)
		{
			State.DeathCount = 0;
		}

		if (State.bWaiting)
		{
			const float Remaining = FMath::Max(0.f, State.RespawnReadyTime - Now);
			if (ADriftwakePlayerController* DPC = Cast<ADriftwakePlayerController>(PC))
			{
				ADriftwakePlayerState* PS = PC->GetPlayerState<ADriftwakePlayerState>();
				DPC->ShowRespawnMenu(Remaining, PS && PS->IsHomeowner());
			}

			if (Remaining <= 0.f)
			{
				ADriftwakePlayerState* PS = PC->GetPlayerState<ADriftwakePlayerState>();
				if (!PS || !PS->IsHomeowner())
				{
					FinishRespawn(PC, EDriftwakeRespawnChoice::Haven);
				}
			}
		}
	}
}

TStatId URespawnSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(URespawnSubsystem, STATGROUP_Tickables);
}

FDriftwakeRespawnState* URespawnSubsystem::FindState(APlayerController* Controller)
{
	return States.FindByPredicate([Controller](const FDriftwakeRespawnState& S)
	{
		return S.Controller.Get() == Controller;
	});
}

const FDriftwakeRespawnState* URespawnSubsystem::FindState(APlayerController* Controller) const
{
	return States.FindByPredicate([Controller](const FDriftwakeRespawnState& S)
	{
		return S.Controller.Get() == Controller;
	});
}

void URespawnSubsystem::NotifyDied(APlayerController* Controller)
{
	if (!Controller || !GetWorld())
	{
		return;
	}

	FDriftwakeRespawnState* State = FindState(Controller);
	if (!State)
	{
		FDriftwakeRespawnState NewState;
		NewState.Controller = Controller;
		States.Add(NewState);
		State = &States.Last();
	}

	const float Now = GetWorld()->GetTimeSeconds();
	if ((Now - State->LastDeathTime) >= DriftwakeConstants::RespawnResetIdleSeconds)
	{
		State->DeathCount = 0;
	}

	State->DeathCount += 1;
	State->LastDeathTime = Now;
	const float Delay = DriftwakeConstants::RespawnBaseSeconds + DriftwakeConstants::RespawnSecondsPerDeath * static_cast<float>(State->DeathCount - 1);
	State->RespawnReadyTime = Now + Delay;
	State->bWaiting = true;

	if (ADriftwakePlayerState* PS = Controller->GetPlayerState<ADriftwakePlayerState>())
	{
		PS->ConsecutiveDeaths = State->DeathCount;
		PS->LastDeathWorldTime = Now;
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
	if (FDriftwakeRespawnState* State = FindState(Controller))
	{
		State->DeathCount = 0;
	}
	if (Controller)
	{
		if (ADriftwakePlayerState* PS = Controller->GetPlayerState<ADriftwakePlayerState>())
		{
			PS->ConsecutiveDeaths = 0;
		}
	}
}

float URespawnSubsystem::GetRemainingSeconds(APlayerController* Controller) const
{
	if (const FDriftwakeRespawnState* State = FindState(Controller))
	{
		if (State->bWaiting && GetWorld())
		{
			return FMath::Max(0.f, State->RespawnReadyTime - GetWorld()->GetTimeSeconds());
		}
	}
	return 0.f;
}

void URespawnSubsystem::ConfirmRespawn(APlayerController* Controller, EDriftwakeRespawnChoice Choice)
{
	if (!Controller || !GetWorld())
	{
		return;
	}

	FDriftwakeRespawnState* State = FindState(Controller);
	if (!State || !State->bWaiting)
	{
		return;
	}

	if (GetWorld()->GetTimeSeconds() < State->RespawnReadyTime)
	{
		return;
	}

	ADriftwakePlayerState* PS = Controller->GetPlayerState<ADriftwakePlayerState>();
	if (Choice == EDriftwakeRespawnChoice::Home && (!PS || !PS->IsHomeowner()))
	{
		Choice = EDriftwakeRespawnChoice::Haven;
	}

	FinishRespawn(Controller, Choice);
}

void URespawnSubsystem::FinishRespawn(APlayerController* Controller, EDriftwakeRespawnChoice Choice)
{
	if (!Controller)
	{
		return;
	}

	if (FDriftwakeRespawnState* State = FindState(Controller))
	{
		State->bWaiting = false;
	}

	if (ADriftwakePlayerController* DPC = Cast<ADriftwakePlayerController>(Controller))
	{
		DPC->HideRespawnMenu();
	}

	if (Choice == EDriftwakeRespawnChoice::Haven)
	{
		UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/Maps/L_Haven")));
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	const FVector Loc = Controller->GetPawn() ? Controller->GetPawn()->GetActorLocation() + FVector(0.f, 0.f, 80.f) : FVector(0.f, 0.f, 120.f);
	if (ADriftwakeCharacter* NewChar = GetWorld()->SpawnActor<ADriftwakeCharacter>(ADriftwakeCharacter::StaticClass(), Loc, FRotator::ZeroRotator, Params))
	{
		if (APawn* Old = Controller->GetPawn())
		{
			Controller->UnPossess();
			Old->Destroy();
		}
		Controller->Possess(NewChar);
		NewChar->ResetForRespawn();
	}
}
