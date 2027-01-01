// Copyright Driftwake. All Rights Reserved.

#include "Loot/Inventory/InventoryComponent.h"
#include "Core/DriftwakeDataCatalog.h"
#include "Framework/DriftwakeGameInstance.h"
#include "Net/UnrealNetwork.h"

UInventoryComponent::UInventoryComponent()
{
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = false;
}

void UInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
	if (Hotbar.Num() != DriftwakeConstants::HotbarSize)
	{
		Hotbar.SetNum(DriftwakeConstants::HotbarSize);
	}
}

void UInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UInventoryComponent, Backpack);
	DOREPLIFETIME(UInventoryComponent, Hotbar);
	DOREPLIFETIME(UInventoryComponent, ActiveHotbarIndex);
}

bool UInventoryComponent::AddItem(const FDriftwakeItemStack& Stack)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !Stack.IsValid())
	{
		return false;
	}

	for (FDriftwakeItemStack& Existing : Backpack)
	{
		if (Existing.ItemId == Stack.ItemId && Existing.RaidRarity == Stack.RaidRarity)
		{
			Existing.Quantity += Stack.Quantity;
			OnInventoryChanged.Broadcast();
			return true;
		}
	}

	if (Backpack.Num() >= DriftwakeConstants::BackpackSize)
	{
		return false;
	}

	Backpack.Add(Stack);

	if (UWorld* World = GetWorld())
	{
		if (UDriftwakeGameInstance* GI = World->GetGameInstance<UDriftwakeGameInstance>())
		{
			if (UDriftwakeDataCatalog* Catalog = GI->GetCatalog())
			{
				if (const FDriftwakeItemRow* Row = Catalog->FindItem(Stack.ItemId))
				{
					if (Row->Category == EDriftwakeItemCategory::Weapon)
					{
						if (Hotbar.Num() != DriftwakeConstants::HotbarSize)
						{
							Hotbar.SetNum(DriftwakeConstants::HotbarSize);
						}
						for (int32 i = 0; i < Hotbar.Num(); ++i)
						{
							if (!Hotbar[i].IsValid())
							{
								Hotbar[i] = Stack;
								ActiveHotbarIndex = i;
								break;
							}
						}
					}
				}
			}
		}
	}

	OnInventoryChanged.Broadcast();
	return true;
}

void UInventoryComponent::SetActiveHotbarIndex(int32 Index)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	if (Index < 0 || Index >= DriftwakeConstants::HotbarSize)
	{
		return;
	}
	ActiveHotbarIndex = Index;
	OnInventoryChanged.Broadcast();
}

bool UInventoryComponent::RemoveItem(FName ItemId, int32 Quantity)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || Quantity <= 0)
	{
		return false;
	}

	for (int32 i = 0; i < Backpack.Num(); ++i)
	{
		if (Backpack[i].ItemId == ItemId)
		{
			if (Backpack[i].Quantity < Quantity)
			{
				return false;
			}
			Backpack[i].Quantity -= Quantity;
			if (Backpack[i].Quantity <= 0)
			{
				Backpack.RemoveAt(i);
			}
			OnInventoryChanged.Broadcast();
			return true;
		}
	}
	return false;
}

bool UInventoryComponent::MoveToHotbar(int32 BackpackIndex, int32 HotbarIndex)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return false;
	}
	if (!Backpack.IsValidIndex(BackpackIndex) || HotbarIndex < 0 || HotbarIndex >= DriftwakeConstants::HotbarSize)
	{
		return false;
	}
	if (Hotbar.Num() != DriftwakeConstants::HotbarSize)
	{
		Hotbar.SetNum(DriftwakeConstants::HotbarSize);
	}

	Hotbar[HotbarIndex] = Backpack[BackpackIndex];
	OnInventoryChanged.Broadcast();
	return true;
}

FDriftwakeItemStack UInventoryComponent::GetHotbarSlot(int32 Index) const
{
	return Hotbar.IsValidIndex(Index) ? Hotbar[Index] : FDriftwakeItemStack();
}

void UInventoryComponent::ClearAll()
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	Backpack.Reset();
	Hotbar.SetNum(DriftwakeConstants::HotbarSize);
	OnInventoryChanged.Broadcast();
}

TArray<FDriftwakeItemStack> UInventoryComponent::DumpAllItems() const
{
	TArray<FDriftwakeItemStack> All = Backpack;
	for (const FDriftwakeItemStack& Slot : Hotbar)
	{
		if (Slot.IsValid())
		{
			All.Add(Slot);
		}
	}
	return All;
}

FName UInventoryComponent::GetVisibleHeldItemId() const
{
	if (Hotbar.IsValidIndex(ActiveHotbarIndex) && Hotbar[ActiveHotbarIndex].IsValid())
	{
		return Hotbar[ActiveHotbarIndex].ItemId;
	}
	return NAME_None;
}

void UInventoryComponent::OnRep_Backpack()
{
	OnInventoryChanged.Broadcast();
}

void UInventoryComponent::OnRep_Hotbar()
{
	OnInventoryChanged.Broadcast();
}
