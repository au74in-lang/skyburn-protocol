// Copyright Driftwake. All Rights Reserved.

#include "Core/DriftwakeGameplayTags.h"
#include "GameplayTagsManager.h"

FGameplayTag FDriftwakeGameplayTags::Damage_Head;
FGameplayTag FDriftwakeGameplayTags::Damage_Chest;
FGameplayTag FDriftwakeGameplayTags::Damage_Limb;
FGameplayTag FDriftwakeGameplayTags::State_Dead;
FGameplayTag FDriftwakeGameplayTags::State_Downed;
FGameplayTag FDriftwakeGameplayTags::State_InShip;
FGameplayTag FDriftwakeGameplayTags::State_SafeZone;
FGameplayTag FDriftwakeGameplayTags::Planet_Haven;
FGameplayTag FDriftwakeGameplayTags::Planet_Homestead;
FGameplayTag FDriftwakeGameplayTags::Planet_Ashwake;

static FGameplayTag DriftwakeRequestTag(const TCHAR* TagName)
{
	return UGameplayTagsManager::Get().AddNativeGameplayTag(FName(TagName));
}

void FDriftwakeGameplayTags::InitializeNativeTags()
{
	Damage_Head = DriftwakeRequestTag(TEXT("Damage.Head"));
	Damage_Chest = DriftwakeRequestTag(TEXT("Damage.Chest"));
	Damage_Limb = DriftwakeRequestTag(TEXT("Damage.Limb"));
	State_Dead = DriftwakeRequestTag(TEXT("State.Dead"));
	State_Downed = DriftwakeRequestTag(TEXT("State.Downed"));
	State_InShip = DriftwakeRequestTag(TEXT("State.InShip"));
	State_SafeZone = DriftwakeRequestTag(TEXT("State.SafeZone"));
	Planet_Haven = DriftwakeRequestTag(TEXT("Planet.Haven"));
	Planet_Homestead = DriftwakeRequestTag(TEXT("Planet.Homestead"));
	Planet_Ashwake = DriftwakeRequestTag(TEXT("Planet.Ashwake"));
}
