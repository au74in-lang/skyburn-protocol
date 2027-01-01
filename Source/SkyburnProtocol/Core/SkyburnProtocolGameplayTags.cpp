// Copyright Skyburn Protocol. All Rights Reserved.

#include "Core/SkyburnProtocolGameplayTags.h"
#include "GameplayTagsManager.h"

FGameplayTag FSkyburnProtocolGameplayTags::Damage_Head;
FGameplayTag FSkyburnProtocolGameplayTags::Damage_Chest;
FGameplayTag FSkyburnProtocolGameplayTags::Damage_Limb;
FGameplayTag FSkyburnProtocolGameplayTags::State_Dead;
FGameplayTag FSkyburnProtocolGameplayTags::State_Downed;
FGameplayTag FSkyburnProtocolGameplayTags::State_InShip;
FGameplayTag FSkyburnProtocolGameplayTags::State_SafeZone;
FGameplayTag FSkyburnProtocolGameplayTags::Planet_Haven;
FGameplayTag FSkyburnProtocolGameplayTags::Planet_Homestead;
FGameplayTag FSkyburnProtocolGameplayTags::Planet_Ashwake;

static FGameplayTag SkyburnProtocolRequestTag(const TCHAR* TagName)
{
	return UGameplayTagsManager::Get().AddNativeGameplayTag(FName(TagName));
}

void FSkyburnProtocolGameplayTags::InitializeNativeTags()
{
	Damage_Head = SkyburnProtocolRequestTag(TEXT("Damage.Head"));
	Damage_Chest = SkyburnProtocolRequestTag(TEXT("Damage.Chest"));
	Damage_Limb = SkyburnProtocolRequestTag(TEXT("Damage.Limb"));
	State_Dead = SkyburnProtocolRequestTag(TEXT("State.Dead"));
	State_Downed = SkyburnProtocolRequestTag(TEXT("State.Downed"));
	State_InShip = SkyburnProtocolRequestTag(TEXT("State.InShip"));
	State_SafeZone = SkyburnProtocolRequestTag(TEXT("State.SafeZone"));
	Planet_Haven = SkyburnProtocolRequestTag(TEXT("Planet.Haven"));
	Planet_Homestead = SkyburnProtocolRequestTag(TEXT("Planet.Homestead"));
	Planet_Ashwake = SkyburnProtocolRequestTag(TEXT("Planet.Ashwake"));
}
