// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/HomeRaidStateActor.h"
#include "Net/UnrealNetwork.h"

AHomeRaidStateActor::AHomeRaidStateActor()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicateMovement(false);
	PrimaryActorTick.bCanEverTick = false;
}

void AHomeRaidStateActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHomeRaidStateActor, bUnderAttack);
	DOREPLIFETIME(AHomeRaidStateActor, DefenseLevel);
}

void AHomeRaidStateActor::SetUnderAttack(bool bInUnderAttack)
{
	if (HasAuthority())
	{
		bUnderAttack = bInUnderAttack;
	}
}

void AHomeRaidStateActor::SetDefenseLevel(int32 InDefenseLevel)
{
	if (HasAuthority())
	{
		DefenseLevel = FMath::Clamp(InDefenseLevel, 0, 3);
	}
}
