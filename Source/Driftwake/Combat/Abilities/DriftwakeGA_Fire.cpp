// Copyright Driftwake. All Rights Reserved.

#include "Combat/Abilities/DriftwakeGA_Fire.h"
#include "Combat/DriftwakeWeaponComponent.h"
#include "Characters/DriftwakeCharacter.h"

UDriftwakeGA_Fire::UDriftwakeGA_Fire()
{
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
}

void UDriftwakeGA_Fire::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (ADriftwakeCharacter* Character = ActorInfo ? Cast<ADriftwakeCharacter>(ActorInfo->AvatarActor.Get()) : nullptr)
	{
		if (UDriftwakeWeaponComponent* Weapon = Character->GetWeapon())
		{
			Weapon->TryFire();
		}
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
