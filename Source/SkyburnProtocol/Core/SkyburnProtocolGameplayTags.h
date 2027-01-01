// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

struct SKYBURNPROTOCOL_API FSkyburnProtocolGameplayTags
{
	static void InitializeNativeTags();

	static FGameplayTag Damage_Head;
	static FGameplayTag Damage_Chest;
	static FGameplayTag Damage_Limb;
	static FGameplayTag State_Dead;
	static FGameplayTag State_Downed;
	static FGameplayTag State_InShip;
	static FGameplayTag State_SafeZone;
	static FGameplayTag Planet_Haven;
	static FGameplayTag Planet_Homestead;
	static FGameplayTag Planet_Ashwake;
};
