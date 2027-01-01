// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Combat/Abilities/DriftwakeGameplayAbility.h"
#include "DriftwakeGA_Fire.generated.h"

UCLASS()
class DRIFTWAKE_API UDriftwakeGA_Fire : public UDriftwakeGameplayAbility
{
	GENERATED_BODY()

public:
	UDriftwakeGA_Fire();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};
