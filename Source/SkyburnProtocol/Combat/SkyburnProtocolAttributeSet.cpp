// Copyright Skyburn Protocol. All Rights Reserved.

#include "Combat/SkyburnProtocolAttributeSet.h"
#include "Core/SkyburnProtocolTypes.h"
#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"

USkyburnProtocolAttributeSet::USkyburnProtocolAttributeSet()
{
	InitHealth(SkyburnProtocolConstants::MaxHealth);
	InitMaxHealth(SkyburnProtocolConstants::MaxHealth);
	InitShield(0.f);
	InitMaxShield(0.f);
	InitShieldTier(0.f);
	InitShieldWear(0.f);
}

void USkyburnProtocolAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(USkyburnProtocolAttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(USkyburnProtocolAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(USkyburnProtocolAttributeSet, Shield, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(USkyburnProtocolAttributeSet, MaxShield, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(USkyburnProtocolAttributeSet, ShieldTier, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(USkyburnProtocolAttributeSet, ShieldWear, COND_None, REPNOTIFY_Always);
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
	else if (Attribute == GetShieldWearAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxShield() * 0.55f);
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
	else if (Data.EvaluatedData.Attribute == GetShieldWearAttribute())
	{
		SetShieldWear(FMath::Clamp(GetShieldWear(), 0.f, GetMaxShield() * 0.55f));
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

void USkyburnProtocolAttributeSet::OnRep_ShieldWear(const FGameplayAttributeData& OldShieldWear)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(USkyburnProtocolAttributeSet, ShieldWear, OldShieldWear);
}

void USkyburnProtocolAttributeSet::ResetToSpawnDefaults()
{
	SetMaxHealth(SkyburnProtocolConstants::MaxHealth);
	SetHealth(SkyburnProtocolConstants::MaxHealth);
	SetShieldTier(0.f);
	SetMaxShield(0.f);
	SetShield(0.f);
	SetShieldWear(0.f);
	LastDamageWorldTime = -10000.f;
}

void USkyburnProtocolAttributeSet::NotifyDamaged(float WorldTime)
{
	LastDamageWorldTime = WorldTime;
}

float USkyburnProtocolAttributeSet::GetRegenCap() const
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

void USkyburnProtocolAttributeSet::TickRegen(float DeltaSeconds, float WorldTime)
{
	if (GetMaxShield() <= 0.f || GetHealth() <= 0.f)
	{
		return;
	}
	if (WorldTime - LastDamageWorldTime < SkyburnProtocolConstants::ShieldRegenDelay)
	{
		return;
	}

	const float Cap = GetRegenCap();
	if (GetShield() >= Cap)
	{
		return;
	}

	SetShield(FMath::Min(Cap, GetShield() + SkyburnProtocolConstants::ShieldRegenPerSecond * DeltaSeconds));
}
