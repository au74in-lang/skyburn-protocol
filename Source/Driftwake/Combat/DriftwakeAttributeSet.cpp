// Copyright Driftwake. All Rights Reserved.

#include "Combat/DriftwakeAttributeSet.h"
#include "Core/DriftwakeTypes.h"
#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"

UDriftwakeAttributeSet::UDriftwakeAttributeSet()
{
	InitHealth(DriftwakeConstants::MaxHealth);
	InitMaxHealth(DriftwakeConstants::MaxHealth);
	InitShield(0.f);
	InitMaxShield(0.f);
	InitShieldTier(0.f);
	InitShieldWear(0.f);
}

void UDriftwakeAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(UDriftwakeAttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UDriftwakeAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UDriftwakeAttributeSet, Shield, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UDriftwakeAttributeSet, MaxShield, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UDriftwakeAttributeSet, ShieldTier, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UDriftwakeAttributeSet, ShieldWear, COND_None, REPNOTIFY_Always);
}

void UDriftwakeAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetMaxHealthAttribute())
	{
		NewValue = DriftwakeConstants::MaxHealth;
	}
	else if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, DriftwakeConstants::MaxHealth);
	}
	else if (Attribute == GetShieldTierAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, static_cast<float>(DriftwakeConstants::MaxShieldBars));
	}
	else if (Attribute == GetMaxShieldAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, static_cast<float>(DriftwakeConstants::MaxShieldBars) * DriftwakeConstants::ShieldPerBar);
	}
	else if (Attribute == GetShieldAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxShield());
	}
	else if (Attribute == GetShieldWearAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxShield() * 0.55f);
	}
}

void UDriftwakeAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.f, DriftwakeConstants::MaxHealth));
	}
	else if (Data.EvaluatedData.Attribute == GetShieldAttribute())
	{
		SetShield(FMath::Clamp(GetShield(), 0.f, GetMaxShield()));
	}
	else if (Data.EvaluatedData.Attribute == GetShieldTierAttribute())
	{
		const float Tier = FMath::Clamp(GetShieldTier(), 0.f, static_cast<float>(DriftwakeConstants::MaxShieldBars));
		const float MaxPoints = Tier * DriftwakeConstants::ShieldPerBar;
		SetShieldTier(Tier);
		SetMaxShield(MaxPoints);
		SetShield(FMath::Min(GetShield(), MaxPoints));
	}
	else if (Data.EvaluatedData.Attribute == GetShieldWearAttribute())
	{
		SetShieldWear(FMath::Clamp(GetShieldWear(), 0.f, GetMaxShield() * 0.55f));
	}
}

void UDriftwakeAttributeSet::OnRep_Health(const FGameplayAttributeData& OldHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UDriftwakeAttributeSet, Health, OldHealth);
}

void UDriftwakeAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UDriftwakeAttributeSet, MaxHealth, OldMaxHealth);
}

void UDriftwakeAttributeSet::OnRep_Shield(const FGameplayAttributeData& OldShield)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UDriftwakeAttributeSet, Shield, OldShield);
}

void UDriftwakeAttributeSet::OnRep_MaxShield(const FGameplayAttributeData& OldMaxShield)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UDriftwakeAttributeSet, MaxShield, OldMaxShield);
}

void UDriftwakeAttributeSet::OnRep_ShieldTier(const FGameplayAttributeData& OldShieldTier)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UDriftwakeAttributeSet, ShieldTier, OldShieldTier);
}

void UDriftwakeAttributeSet::OnRep_ShieldWear(const FGameplayAttributeData& OldShieldWear)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UDriftwakeAttributeSet, ShieldWear, OldShieldWear);
}

void UDriftwakeAttributeSet::ResetToSpawnDefaults()
{
	SetMaxHealth(DriftwakeConstants::MaxHealth);
	SetHealth(DriftwakeConstants::MaxHealth);
	SetShieldTier(0.f);
	SetMaxShield(0.f);
	SetShield(0.f);
	SetShieldWear(0.f);
	LastDamageWorldTime = -10000.f;
}

void UDriftwakeAttributeSet::NotifyDamaged(float WorldTime)
{
	LastDamageWorldTime = WorldTime;
}

float UDriftwakeAttributeSet::GetRegenCap() const
{
	const float MaxPoints = GetMaxShield();
	if (MaxPoints <= 0.f)
	{
		return 0.f;
	}

	const float Wear = GetShieldWear();
	float Cap = FMath::Max(0.f, MaxPoints - Wear);
	if (Wear >= MaxPoints * 0.35f)
	{
		Cap = FMath::Min(Cap, MaxPoints * 0.45f);
	}
	return Cap;
}

void UDriftwakeAttributeSet::TickRegen(float DeltaSeconds, float WorldTime)
{
	if (GetMaxShield() <= 0.f || GetHealth() <= 0.f)
	{
		return;
	}
	if (WorldTime - LastDamageWorldTime < DriftwakeConstants::ShieldRegenDelay)
	{
		return;
	}

	const float Cap = GetRegenCap();
	if (GetShield() >= Cap)
	{
		return;
	}

	SetShield(FMath::Min(Cap, GetShield() + DriftwakeConstants::ShieldRegenPerSecond * DeltaSeconds));
}
