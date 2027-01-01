// Copyright Driftwake. All Rights Reserved.

#include "Ships/DriftwakeShipCargoComponent.h"
#include "Ships/DriftwakeShipStats.h"
#include "Net/UnrealNetwork.h"

UDriftwakeShipCargoComponent::UDriftwakeShipCargoComponent()
{
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = false;
}

void UDriftwakeShipCargoComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UDriftwakeShipCargoComponent, CargoStacks);
	DOREPLIFETIME(UDriftwakeShipCargoComponent, StashStacks);
	DOREPLIFETIME(UDriftwakeShipCargoComponent, CargoCapacity);
}

int32 UDriftwakeShipCargoComponent::DriftwakeShipHoldCapacity()
{
	return DriftwakeShipTuning::LandedStashSlots;
}

void UDriftwakeShipCargoComponent::SetCargoCapacity(int32 NewCapacity)
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		CargoCapacity = FMath::Max(1, NewCapacity);
	}
}

bool UDriftwakeShipCargoComponent::AddToArray(TArray<FDriftwakeItemStack>& Target, int32 Capacity, const FDriftwakeItemStack& Stack)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !Stack.IsValid())
	{
		return false;
	}

	for (FDriftwakeItemStack& Existing : Target)
	{
		if (Existing.ItemId == Stack.ItemId && Existing.RaidRarity == Stack.RaidRarity)
		{
			Existing.Quantity += Stack.Quantity;
			OnCargoChanged.Broadcast();
			return true;
		}
	}

	if (Target.Num() >= Capacity)
	{
		return false;
	}

	Target.Add(Stack);
	OnCargoChanged.Broadcast();
	return true;
}

bool UDriftwakeShipCargoComponent::RemoveFromArray(TArray<FDriftwakeItemStack>& Target, FName ItemId, int32 Quantity)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || Quantity <= 0)
	{
		return false;
	}

	for (int32 i = 0; i < Target.Num(); ++i)
	{
		if (Target[i].ItemId == ItemId)
		{
			if (Target[i].Quantity < Quantity)
			{
				return false;
			}
			Target[i].Quantity -= Quantity;
			if (Target[i].Quantity <= 0)
			{
				Target.RemoveAt(i);
			}
			OnCargoChanged.Broadcast();
			return true;
		}
	}
	return false;
}

bool UDriftwakeShipCargoComponent::AddToCargo(const FDriftwakeItemStack& Stack)
{
	return AddToArray(CargoStacks, CargoCapacity, Stack);
}

bool UDriftwakeShipCargoComponent::AddToStash(const FDriftwakeItemStack& Stack, bool bShipLanded)
{
	if (!bShipLanded)
	{
		return false;
	}
	return AddToArray(StashStacks, GetStashCapacity(), Stack);
}

bool UDriftwakeShipCargoComponent::RemoveFromCargo(FName ItemId, int32 Quantity)
{
	return RemoveFromArray(CargoStacks, ItemId, Quantity);
}

bool UDriftwakeShipCargoComponent::RemoveFromStash(FName ItemId, int32 Quantity, bool bShipLanded)
{
	if (!bShipLanded)
	{
		return false;
	}
	return RemoveFromArray(StashStacks, ItemId, Quantity);
}

TArray<FDriftwakeItemStack> UDriftwakeShipCargoComponent::DumpAll() const
{
	TArray<FDriftwakeItemStack> All = CargoStacks;
	All.Append(StashStacks);
	return All;
}

void UDriftwakeShipCargoComponent::OnRep_Cargo()
{
	OnCargoChanged.Broadcast();
}
