// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Combat/Abilities/DriftwakeGameplayAbility.h"
#include "DriftwakeGA_Reload.generated.h"

UCLASS()
class DRIFTWAKE_API UDriftwakeGA_Reload : public UDriftwakeGameplayAbility
{
	GENERATED_BODY()

public:
	UDriftwakeGA_Reload();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};
