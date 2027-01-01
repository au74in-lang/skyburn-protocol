// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "RaiderCharacter.generated.h"

class UDriftwakeAbilitySystemComponent;
class UDriftwakeAttributeSet;

/** Ashwake raider. Goes downed before elimination. Shield bars are hidden from players. */
UCLASS()
class DRIFTWAKE_API ARaiderCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ARaiderCharacter();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UFUNCTION(BlueprintCallable, Category = "Raider")
	bool IsDowned() const { return bDowned; }

	UFUNCTION(BlueprintCallable, Category = "Raider")
	bool IsEliminated() const { return bEliminated; }

protected:
	void UpdateCombat(float DeltaSeconds);
	void EnterDowned();
	void Eliminate();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Abilities")
	TObjectPtr<UDriftwakeAbilitySystemComponent> AbilitySystem;

	UPROPERTY()
	TObjectPtr<UDriftwakeAttributeSet> AttributeSet;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Raider")
	bool bDowned = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Raider")
	bool bEliminated = false;

	float FireCooldown = 0.f;
	float DownedTime = 0.f;
};
