// Copyright Driftwake. All Rights Reserved.

#include "Raids/RaidSessionActor.h"
#include "Core/DriftwakeTypes.h"
#include "Framework/DriftwakeGameState.h"
#include "Net/UnrealNetwork.h"

ARaidSessionActor::ARaidSessionActor()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	PrimaryActorTick.bCanEverTick = true;
	SetReplicateMovement(false);
	ClockRemaining = DriftwakeConstants::RaidClockSeconds;
}

void ARaidSessionActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ARaidSessionActor, InstanceId);
	DOREPLIFETIME(ARaidSessionActor, LootSeed);
	DOREPLIFETIME(ARaidSessionActor, ClockRemaining);
	DOREPLIFETIME(ARaidSessionActor, bClosed);
}

void ARaidSessionActor::StartInstance(int32 InInstanceId, int32 InLootSeed, float InClockSeconds)
{
	if (!HasAuthority())
	{
		return;
	}

	InstanceId = InInstanceId;
	LootSeed = InLootSeed;
	ClockRemaining = InClockSeconds;
	bClosed = false;
}

void ARaidSessionActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!HasAuthority() || bClosed)
	{
		return;
	}

	ClockRemaining = FMath::Max(0.f, ClockRemaining - DeltaSeconds);
	if (ClockRemaining <= 0.f)
	{
		bClosed = true;
		if (ADriftwakeGameState* GS = GetWorld() ? GetWorld()->GetGameState<ADriftwakeGameState>() : nullptr)
		{
			GS->BroadcastEvent(FText::FromString(TEXT("Raid clock expired")));
		}
	}
}
