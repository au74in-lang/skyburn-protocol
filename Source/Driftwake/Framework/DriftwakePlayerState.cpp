// Copyright Driftwake. All Rights Reserved.

#include "Framework/DriftwakePlayerState.h"
#include "Combat/DriftwakeAbilitySystemComponent.h"
#include "Combat/DriftwakeAttributeSet.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Net/UnrealNetwork.h"

ADriftwakePlayerState::ADriftwakePlayerState()
{
	SetNetUpdateFrequency(100.f);

	AbilitySystem = CreateDefaultSubobject<UDriftwakeAbilitySystemComponent>(TEXT("AbilitySystem"));
	AbilitySystem->SetIsReplicated(true);
	AbilitySystem->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	AttributeSet = CreateDefaultSubobject<UDriftwakeAttributeSet>(TEXT("AttributeSet"));
	Inventory = CreateDefaultSubobject<UInventoryComponent>(TEXT("Inventory"));
}

void ADriftwakePlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADriftwakePlayerState, Currency);
	DOREPLIFETIME(ADriftwakePlayerState, OwnedShip);
	DOREPLIFETIME(ADriftwakePlayerState, HomeTier);
	DOREPLIFETIME(ADriftwakePlayerState, HomePlotId);
	DOREPLIFETIME(ADriftwakePlayerState, ConsecutiveDeaths);
	DOREPLIFETIME(ADriftwakePlayerState, LastDeathWorldTime);
}

UAbilitySystemComponent* ADriftwakePlayerState::GetAbilitySystemComponent() const
{
	return AbilitySystem;
}

void ADriftwakePlayerState::AddCurrency(int32 Delta)
{
	if (HasAuthority())
	{
		Currency = FMath::Max(0, Currency + Delta);
	}
}

bool ADriftwakePlayerState::SpendCurrency(int32 Amount)
{
	if (!HasAuthority() || Amount < 0 || Currency < Amount)
	{
		return false;
	}
	Currency -= Amount;
	return true;
}

void ADriftwakePlayerState::SetOwnedShip(EDriftwakeShipId ShipId)
{
	if (HasAuthority())
	{
		OwnedShip = ShipId;
	}
}

void ADriftwakePlayerState::SetHomeTier(EDriftwakeHomeTier Tier)
{
	if (HasAuthority())
	{
		HomeTier = Tier;
	}
}

void ADriftwakePlayerState::SetHomePlotId(FName PlotId)
{
	if (HasAuthority())
	{
		HomePlotId = PlotId;
	}
}
