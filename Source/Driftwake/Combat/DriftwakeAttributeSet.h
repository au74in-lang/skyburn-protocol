// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "DriftwakeAttributeSet.generated.h"

#define DRIFTWAKE_ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

UCLASS()
class DRIFTWAKE_API UDriftwakeAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UDriftwakeAttributeSet();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	/** Current health. Starts at 100 and can never go above 100. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Health, Category = "Vitals")
	FGameplayAttributeData Health;
	DRIFTWAKE_ATTRIBUTE_ACCESSORS(UDriftwakeAttributeSet, Health)

	/** Always 100. Gear cannot raise this. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxHealth, Category = "Vitals")
	FGameplayAttributeData MaxHealth;
	DRIFTWAKE_ATTRIBUTE_ACCESSORS(UDriftwakeAttributeSet, MaxHealth)

	/** Current shield fill. Each bar is 25 points. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Shield, Category = "Vitals")
	FGameplayAttributeData Shield;
	DRIFTWAKE_ATTRIBUTE_ACCESSORS(UDriftwakeAttributeSet, Shield)

	/** Shield points: ShieldTier * 25. No armor means 0. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxShield, Category = "Vitals")
	FGameplayAttributeData MaxShield;
	DRIFTWAKE_ATTRIBUTE_ACCESSORS(UDriftwakeAttributeSet, MaxShield)

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_ShieldTier, Category = "Vitals")
	FGameplayAttributeData ShieldTier;
	DRIFTWAKE_ATTRIBUTE_ACCESSORS(UDriftwakeAttributeSet, ShieldTier)

	/** Wear reduces the regen cap. Each absorbed hit adds 22% of absorbed, cap 55% of max. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_ShieldWear, Category = "Vitals")
	FGameplayAttributeData ShieldWear;
	DRIFTWAKE_ATTRIBUTE_ACCESSORS(UDriftwakeAttributeSet, ShieldWear)

	UFUNCTION()
	void OnRep_Health(const FGameplayAttributeData& OldHealth);

	UFUNCTION()
	void OnRep_MaxHealth(const FGameplayAttributeData& OldMaxHealth);

	UFUNCTION()
	void OnRep_Shield(const FGameplayAttributeData& OldShield);

	UFUNCTION()
	void OnRep_MaxShield(const FGameplayAttributeData& OldMaxShield);

	UFUNCTION()
	void OnRep_ShieldTier(const FGameplayAttributeData& OldShieldTier);

	UFUNCTION()
	void OnRep_ShieldWear(const FGameplayAttributeData& OldShieldWear);

	void ResetToSpawnDefaults();
	void NotifyDamaged(float WorldTime);
	void TickRegen(float DeltaSeconds, float WorldTime);
	float GetRegenCap() const;

	float LastDamageWorldTime = -10000.f;
};
