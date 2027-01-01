// Copyright Driftwake. All Rights Reserved.

#include "Combat/Abilities/DriftwakeGameplayAbility.h"

UDriftwakeGameplayAbility::UDriftwakeGameplayAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}
