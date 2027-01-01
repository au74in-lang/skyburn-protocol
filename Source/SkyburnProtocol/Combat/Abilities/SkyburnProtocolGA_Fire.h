// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Combat/Abilities/SkyburnProtocolGameplayAbility.h"
#include "SkyburnProtocolGA_Fire.generated.h"

UCLASS()
class SKYBURNPROTOCOL_API USkyburnProtocolGA_Fire : public USkyburnProtocolGameplayAbility
{
	GENERATED_BODY()

public:
	USkyburnProtocolGA_Fire();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};
