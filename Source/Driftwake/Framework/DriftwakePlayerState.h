// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "AbilitySystemInterface.h"
#include "Core/DriftwakeTypes.h"
#include "DriftwakePlayerState.generated.h"

class UDriftwakeAbilitySystemComponent;
class UDriftwakeAttributeSet;
class UInventoryComponent;

UCLASS()
class DRIFTWAKE_API ADriftwakePlayerState : public APlayerState, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ADriftwakePlayerState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UDriftwakeAbilitySystemComponent* GetDriftwakeASC() const { return AbilitySystem; }
	UDriftwakeAttributeSet* GetAttributeSet() const { return AttributeSet; }
	UInventoryComponent* GetInventory() const { return Inventory; }

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	int32 GetCurrency() const { return Currency; }

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void AddCurrency(int32 Delta);

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	bool SpendCurrency(int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	EDriftwakeShipId GetOwnedShip() const { return OwnedShip; }

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void SetOwnedShip(EDriftwakeShipId ShipId);

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	EDriftwakeHomeTier GetHomeTier() const { return HomeTier; }

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void SetHomeTier(EDriftwakeHomeTier Tier);

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	FName GetHomePlotId() const { return HomePlotId; }

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void SetHomePlotId(FName PlotId);

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	bool IsHomeowner() const { return HomeTier != EDriftwakeHomeTier::None; }

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	int32 ConsecutiveDeaths = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	float LastDeathWorldTime = -10000.f;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Abilities")
	TObjectPtr<UDriftwakeAbilitySystemComponent> AbilitySystem;

	UPROPERTY()
	TObjectPtr<UDriftwakeAttributeSet> AttributeSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<UInventoryComponent> Inventory;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	int32 Currency = 250;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	EDriftwakeShipId OwnedShip = EDriftwakeShipId::LoanSkiff;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	EDriftwakeHomeTier HomeTier = EDriftwakeHomeTier::None;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	FName HomePlotId = NAME_None;
};
