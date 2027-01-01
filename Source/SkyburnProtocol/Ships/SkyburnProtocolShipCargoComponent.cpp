// Copyright Skyburn Protocol. All Rights Reserved.

#include "Ships/SkyburnProtocolShipCargoComponent.h"
#include "Ships/SkyburnProtocolShipStats.h"
#include "Net/UnrealNetwork.h"

USkyburnProtocolShipCargoComponent::USkyburnProtocolShipCargoComponent()
{
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = false;
}

void USkyburnProtocolShipCargoComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(USkyburnProtocolShipCargoComponent, CargoStacks);
	DOREPLIFETIME(USkyburnProtocolShipCargoComponent, StashStacks);
	DOREPLIFETIME(USkyburnProtocolShipCargoComponent, CargoCapacity);
}

int32 USkyburnProtocolShipCargoComponent::SkyburnProtocolShipHoldCapacity()
{
	return SkyburnProtocolShipTuning::LandedStashSlots;
}

void USkyburnProtocolShipCargoComponent::SetCargoCapacity(int32 NewCapacity)
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		CargoCapacity = FMath::Max(1, NewCapacity);
	}
}

bool USkyburnProtocolShipCargoComponent::AddToArray(TArray<FSkyburnProtocolItemStack>& Target, int32 Capacity, const FSkyburnProtocolItemStack& Stack)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !Stack.IsValid())
	{
		return false;
	}

	for (FSkyburnProtocolItemStack& Existing : Target)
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

bool USkyburnProtocolShipCargoComponent::RemoveFromArray(TArray<FSkyburnProtocolItemStack>& Target, FName ItemId, int32 Quantity)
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

bool USkyburnProtocolShipCargoComponent::AddToCargo(const FSkyburnProtocolItemStack& Stack)
{
	return AddToArray(CargoStacks, CargoCapacity, Stack);
}

bool USkyburnProtocolShipCargoComponent::AddToStash(const FSkyburnProtocolItemStack& Stack, bool bShipLanded)
{
	if (!bShipLanded)
	{
		return false;
	}
	return AddToArray(StashStacks, GetStashCapacity(), Stack);
}

bool USkyburnProtocolShipCargoComponent::RemoveFromCargo(FName ItemId, int32 Quantity)
{
	return RemoveFromArray(CargoStacks, ItemId, Quantity);
}

bool USkyburnProtocolShipCargoComponent::RemoveFromStash(FName ItemId, int32 Quantity, bool bShipLanded)
{
	if (!bShipLanded)
	{
		return false;
	}
	return RemoveFromArray(StashStacks, ItemId, Quantity);
}

TArray<FSkyburnProtocolItemStack> USkyburnProtocolShipCargoComponent::DumpAll() const
{
	TArray<FSkyburnProtocolItemStack> All = CargoStacks;
	All.Append(StashStacks);
	return All;
}

void USkyburnProtocolShipCargoComponent::OnRep_Cargo()
{
	OnCargoChanged.Broadcast();
}
