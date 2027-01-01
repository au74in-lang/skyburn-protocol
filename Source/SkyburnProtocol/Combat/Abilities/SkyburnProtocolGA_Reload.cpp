// Copyright Skyburn Protocol. All Rights Reserved.

#include "Combat/Abilities/SkyburnProtocolGA_Reload.h"
#include "Combat/SkyburnProtocolWeaponComponent.h"
#include "Characters/SkyburnProtocolCharacter.h"

USkyburnProtocolGA_Reload::USkyburnProtocolGA_Reload()
{
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
}

void USkyburnProtocolGA_Reload::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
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
			Weapon->TryReload();
		}
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
