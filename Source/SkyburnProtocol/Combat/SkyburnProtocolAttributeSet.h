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

	/** Current plate fill. Each plate is 25 points. No passive regen. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Shield, Category = "Vitals")
	FGameplayAttributeData Shield;
	SKYBURNPROTOCOL_ATTRIBUTE_ACCESSORS(USkyburnProtocolAttributeSet, Shield)

	/** Plate points: ShieldTier * 25. No vest means 0. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxShield, Category = "Vitals")
	FGameplayAttributeData MaxShield;
	SKYBURNPROTOCOL_ATTRIBUTE_ACCESSORS(USkyburnProtocolAttributeSet, MaxShield)

	/** Equipped vest tier. Common 1, Uncommon 2, Epic 3, Legendary 4. */
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_ShieldTier, Category = "Vitals")
	FGameplayAttributeData ShieldTier;
	SKYBURNPROTOCOL_ATTRIBUTE_ACCESSORS(USkyburnProtocolAttributeSet, ShieldTier)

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

	void ResetToSpawnDefaults();

	/** Fill the rightmost plate that is not full. Returns false if every plate is already full or no vest is worn. */
	bool RepairOnePlate();

	float LastDamageWorldTime = -10000.f;
};
