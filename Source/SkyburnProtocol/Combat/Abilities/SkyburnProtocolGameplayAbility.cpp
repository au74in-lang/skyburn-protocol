// Copyright Skyburn Protocol. All Rights Reserved.

#include "Combat/Abilities/SkyburnProtocolGameplayAbility.h"

USkyburnProtocolGameplayAbility::USkyburnProtocolGameplayAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;
}
