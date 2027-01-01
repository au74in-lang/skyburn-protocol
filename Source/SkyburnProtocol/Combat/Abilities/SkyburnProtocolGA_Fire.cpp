// Copyright Skyburn Protocol. All Rights Reserved.

#include "Combat/Abilities/SkyburnProtocolGA_Fire.h"
#include "Combat/SkyburnProtocolWeaponComponent.h"
#include "Characters/SkyburnProtocolCharacter.h"

USkyburnProtocolGA_Fire::USkyburnProtocolGA_Fire()
{
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
}

void USkyburnProtocolGA_Fire::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (ASkyburnProtocolCharacter* Character = ActorInfo ? Cast<ASkyburnProtocolCharacter>(ActorInfo->AvatarActor.Get()) : nullptr)
	{
		if (USkyburnProtocolWeaponComponent* Weapon = Character->GetWeapon())
		{
			Weapon->TryFire();
		}
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
