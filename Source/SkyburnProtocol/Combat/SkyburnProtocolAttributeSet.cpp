// Copyright Skyburn Protocol. All Rights Reserved.

#include "Combat/SkyburnProtocolAttributeSet.h"
#include "Core/SkyburnProtocolTypes.h"
#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"

USkyburnProtocolAttributeSet::USkyburnProtocolAttributeSet()
{
	InitHealth(SkyburnProtocolConstants::MaxHealth);
	InitMaxHealth(SkyburnProtocolConstants::MaxHealth);
	InitShield(0.f);
	InitMaxShield(0.f);
	InitShieldTier(0.f);
}

void USkyburnProtocolAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(USkyburnProtocolAttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(USkyburnProtocolAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(USkyburnProtocolAttributeSet, Shield, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(USkyburnProtocolAttributeSet, MaxShield, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(USkyburnProtocolAttributeSet, ShieldTier, COND_None, REPNOTIFY_Always);
}

void USkyburnProtocolAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetMaxHealthAttribute())
	{
		NewValue = SkyburnProtocolConstants::MaxHealth;
	}
	else if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, SkyburnProtocolConstants::MaxHealth);
	}
	else if (Attribute == GetShieldTierAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, static_cast<float>(SkyburnProtocolConstants::MaxShieldBars));
	}
	else if (Attribute == GetMaxShieldAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, static_cast<float>(SkyburnProtocolConstants::MaxShieldBars) * SkyburnProtocolConstants::ShieldPerBar);
	}
	else if (Attribute == GetShieldAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxShield());
	}
}

void USkyburnProtocolAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.f, SkyburnProtocolConstants::MaxHealth));
	}
	else if (Data.EvaluatedData.Attribute == GetShieldAttribute())
	{
		SetShield(FMath::Clamp(GetShield(), 0.f, GetMaxShield()));
	}
	else if (Data.EvaluatedData.Attribute == GetShieldTierAttribute())
	{
		const float Tier = FMath::Clamp(GetShieldTier(), 0.f, static_cast<float>(SkyburnProtocolConstants::MaxShieldBars));
		const float MaxPoints = Tier * SkyburnProtocolConstants::ShieldPerBar;
		SetShieldTier(Tier);
		SetMaxShield(MaxPoints);
		SetShield(FMath::Min(GetShield(), MaxPoints));
	}
}

void USkyburnProtocolAttributeSet::OnRep_Health(const FGameplayAttributeData& OldHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(USkyburnProtocolAttributeSet, Health, OldHealth);
}

void USkyburnProtocolAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(USkyburnProtocolAttributeSet, MaxHealth, OldMaxHealth);
}

void USkyburnProtocolAttributeSet::OnRep_Shield(const FGameplayAttributeData& OldShield)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(USkyburnProtocolAttributeSet, Shield, OldShield);
}

void USkyburnProtocolAttributeSet::OnRep_MaxShield(const FGameplayAttributeData& OldMaxShield)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(USkyburnProtocolAttributeSet, MaxShield, OldMaxShield);
}

void USkyburnProtocolAttributeSet::OnRep_ShieldTier(const FGameplayAttributeData& OldShieldTier)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(USkyburnProtocolAttributeSet, ShieldTier, OldShieldTier);
}

void USkyburnProtocolAttributeSet::ResetToSpawnDefaults()
{
	SetMaxHealth(SkyburnProtocolConstants::MaxHealth);
	SetHealth(SkyburnProtocolConstants::MaxHealth);
	SetShieldTier(0.f);
	SetMaxShield(0.f);
	SetShield(0.f);
	LastDamageWorldTime = -10000.f;
}

bool USkyburnProtocolAttributeSet::RepairOnePlate()
{
	const int32 Bars = FMath::Clamp(FMath::RoundToInt(GetShieldTier()), 0, SkyburnProtocolConstants::MaxShieldBars);
	if (Bars <= 0 || GetMaxShield() <= 0.f)
	{
		return false;
	}

	const float Per = SkyburnProtocolConstants::ShieldPerBar;
	for (int32 PlateIndex = Bars - 1; PlateIndex >= 0; --PlateIndex)
	{
		const float Start = static_cast<float>(PlateIndex) * Per;
		const float Fill = FMath::Clamp(GetShield() - Start, 0.f, Per);
		if (Fill < Per - KINDA_SMALL_NUMBER)
		{
			SetShield(FMath::Min(GetMaxShield(), GetShield() + (Per - Fill)));
			return true;
		}
	}
	return false;
}
