// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "SkyburnProtocolAttributeSet.generated.h"

#define SKYBURNPROTOCOL_ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

UCLASS()
class SKYBURNPROTOCOL_API USkyburnProtocolAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	USkyburnProtocolAttributeSet();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	/** Current health. Starts at 100 and can never go above 100. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Health, Category = "Vitals")
	FGameplayAttributeData Health;
	SKYBURNPROTOCOL_ATTRIBUTE_ACCESSORS(USkyburnProtocolAttributeSet, Health)

	/** Always 100. Gear cannot raise this. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxHealth, Category = "Vitals")
	FGameplayAttributeData MaxHealth;
	SKYBURNPROTOCOL_ATTRIBUTE_ACCESSORS(USkyburnProtocolAttributeSet, MaxHealth)

	/** Current shield fill. Each bar is 25 points. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Shield, Category = "Vitals")
	FGameplayAttributeData Shield;
	SKYBURNPROTOCOL_ATTRIBUTE_ACCESSORS(USkyburnProtocolAttributeSet, Shield)

	/** Shield points: ShieldTier * 25. No armor means 0. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxShield, Category = "Vitals")
	FGameplayAttributeData MaxShield;
	SKYBURNPROTOCOL_ATTRIBUTE_ACCESSORS(USkyburnProtocolAttributeSet, MaxShield)

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_ShieldTier, Category = "Vitals")
	FGameplayAttributeData ShieldTier;
	SKYBURNPROTOCOL_ATTRIBUTE_ACCESSORS(USkyburnProtocolAttributeSet, ShieldTier)

	/** Wear reduces the regen cap. Each absorbed hit adds 22% of absorbed, cap 55% of max. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_ShieldWear, Category = "Vitals")
	FGameplayAttributeData ShieldWear;
	SKYBURNPROTOCOL_ATTRIBUTE_ACCESSORS(USkyburnProtocolAttributeSet, ShieldWear)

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
