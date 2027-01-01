// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Combat/Abilities/SkyburnProtocolGameplayAbility.h"
#include "SkyburnProtocolGA_Reload.generated.h"

UCLASS()
class SKYBURNPROTOCOL_API USkyburnProtocolGA_Reload : public USkyburnProtocolGameplayAbility
{
	GENERATED_BODY()

public:
	USkyburnProtocolGA_Reload();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};
