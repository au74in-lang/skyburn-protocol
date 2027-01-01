// Copyright Skyburn Protocol. All Rights Reserved.

#include "Framework/SkyburnProtocolPlayerController.h"
#include "UI/InventoryWidget.h"
#include "UI/PlanetMapWidget.h"
#include "UI/PauseMenuWidget.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Loot/Inventory/LootContainer.h"
#include "Loot/Inventory/SkyburnProtocolInventoryConfig.h"
#include "Loot/SkyburnProtocolLootLibrary.h"
#include "Loot/SkyburnProtocolPlayerEconomyComponent.h"
#include "Characters/SkyburnProtocolCharacter.h"
#include "Ships/SkyburnProtocolShipPawn.h"

void ASkyburnProtocolPlayerController::CloseOtherMenusForInventory()
{
	if (bPlanetMapOpen)
	{
		TogglePlanetMap(TEXT("Inventory"));
	}
	if (bPauseOpen)
	{
		bPauseOpen = false;
		if (PauseMenuWidget)
		{
			PauseMenuWidget->RemoveFromParent();
		}
	}
	if (bCasinoOpen) { OnCasinoClosed(); }
	if (bCosmeticsOpen) { OnCosmeticsClosed(); }
	if (bQuestOpen) { OnQuestClosed(); }
	if (bHomeOpen) { OnHomeClosed(); }
	if (bConfirmOpen) { HideConfirmMenu(); }
}

UInventoryComponent* ASkyburnProtocolPlayerController::GetPlayerInventory() const
{
	if (ASkyburnProtocolPlayerState* PS = GetPlayerState<ASkyburnProtocolPlayerState>())
	{
		return PS->GetInventory();
	}
	return nullptr;
}

UInventoryComponent* ASkyburnProtocolPlayerController::GetOpenContainerInventory() const
{
	if (!bStashColumnOpen)
	{
		return nullptr;
	}
	if (ASkyburnProtocolPlayerState* PS = GetPlayerState<ASkyburnProtocolPlayerState>())
	{
		if (USkyburnProtocolPlayerEconomyComponent* Economy = PS->FindComponentByClass<USkyburnProtocolPlayerEconomyComponent>())
		{
			return Economy->GetHomesteadStash();
		}
		if (USkyburnProtocolPlayerEconomyComponent* Economy = USkyburnProtocolPlayerEconomyComponent::FindOrAdd(PS))
		{
			return Economy->GetHomesteadStash();
		}
	}
	return nullptr;
}

bool ASkyburnProtocolPlayerController::ShouldShowInventoryLeftColumn() const
{
	return ActiveLootContainer.IsValid() || bStashColumnOpen;
}

FText ASkyburnProtocolPlayerController::GetInventoryLeftTitle() const
{
	if (ActiveLootContainer.IsValid())
	{
		return FText::FromString(TEXT("LOOT"));
	}
	if (bStashColumnOpen)
	{
		return FText::FromString(TEXT("STASH"));
	}
	return FText::GetEmpty();
}

bool ASkyburnProtocolPlayerController::CanReachActor(const AActor* Actor) const
{
	const APawn* Controlled = GetPawn();
	if (!Actor || !Controlled)
	{
		return false;
	}
	return FVector::Dist(Controlled->GetActorLocation(), Actor->GetActorLocation()) <= SkyburnProtocolLootConstants::InteractRange + 80.f;
}

void ASkyburnProtocolPlayerController::RefreshLootFromContainer()
{
	RevealedLoot.Reset();
	if (ALootContainer* Container = ActiveLootContainer.Get())
	{
		RevealedLoot = Container->GetLootGrid();
	}
}

void ASkyburnProtocolPlayerController::OpenInventory()
{
	if (Cast<ASkyburnProtocolShipPawn>(GetPawn()))
	{
		return;
	}
	EnsureWidgets();
	CloseOtherMenusForInventory();
	bInventoryOpen = true;
	if (!ActiveLootContainer.IsValid() && !bStashColumnOpen)
	{
		if (const ASkyburnProtocolGameState* GS = GetWorld() ? GetWorld()->GetGameState<ASkyburnProtocolGameState>() : nullptr)
		{
			if (GS->GetCurrentPlanet() == ESkyburnProtocolPlanet::Homestead)
			{
				if (ASkyburnProtocolPlayerState* PS = GetPlayerState<ASkyburnProtocolPlayerState>())
				{
					bStashColumnOpen = PS->IsHomeowner();
				}
			}
		}
	}
	if (InventoryWidget)
	{
		InventoryWidget->AddToViewport(10);
		InventoryWidget->RefreshFromController(this);
		InventoryWidget->OnCloseRequested.BindUObject(this, &ASkyburnProtocolPlayerController::CloseInventory);
	}
	RefreshCursorMode();
}

void ASkyburnProtocolPlayerController::CloseInventory()
{
	bInventoryOpen = false;
	bStashColumnOpen = false;
	ActiveLootContainer.Reset();
	RevealedLoot.Reset();
	if (InventoryWidget)
	{
		InventoryWidget->RemoveFromParent();
	}
	RefreshCursorMode();
}

void ASkyburnProtocolPlayerController::OpenLootInventory(ALootContainer* Container)
{
	if (!HasAuthority() || !Container)
	{
		return;
	}
	ClientOpenLootInventory(Container, Container->GetLootGrid());
}

void ASkyburnProtocolPlayerController::OpenStashInventory()
{
	if (!HasAuthority())
	{
		return;
	}
	if (ASkyburnProtocolPlayerState* PS = GetPlayerState<ASkyburnProtocolPlayerState>())
	{
		USkyburnProtocolPlayerEconomyComponent::FindOrAdd(PS);
	}
	ClientOpenStashInventory();
}

void ASkyburnProtocolPlayerController::ClientOpenLootInventory_Implementation(ALootContainer* Container, const TArray<FSkyburnProtocolItemStack>& Contents)
{
	ActiveLootContainer = Container;
	RevealedLoot = Contents;
	bStashColumnOpen = false;
	OpenInventory();
}

void ASkyburnProtocolPlayerController::ClientRefreshLootInventory_Implementation(const TArray<FSkyburnProtocolItemStack>& Contents)
{
	RevealedLoot = Contents;
	if (InventoryWidget && bInventoryOpen)
	{
		InventoryWidget->RefreshFromController(this);
	}
}

void ASkyburnProtocolPlayerController::ClientOpenStashInventory_Implementation()
{
	ActiveLootContainer.Reset();
	RevealedLoot.Reset();
	bStashColumnOpen = true;
	OpenInventory();
}

void ASkyburnProtocolPlayerController::RequestInventoryDrop(ESkyburnProtocolInvColumn FromColumn, int32 FromIndex, ESkyburnProtocolEquipSlot FromEquip, ESkyburnProtocolInvColumn ToColumn, int32 ToIndex, ESkyburnProtocolEquipSlot ToEquip)
{
	ServerInventoryDrop(FromColumn, FromIndex, FromEquip, ToColumn, ToIndex, ToEquip);
}

void ASkyburnProtocolPlayerController::RequestInventoryQuickTransfer(ESkyburnProtocolInvColumn Column, int32 Index, ESkyburnProtocolEquipSlot EquipSlot)
{
	ServerInventoryQuickTransfer(Column, Index, EquipSlot);
}

void ASkyburnProtocolPlayerController::RequestInventoryTakeAll()
{
	ServerInventoryTakeAll();
}

void ASkyburnProtocolPlayerController::RequestInventoryQuickTransferAll()
{
	ServerInventoryQuickTransferAll();
}

void ASkyburnProtocolPlayerController::ServerInventoryDrop_Implementation(ESkyburnProtocolInvColumn FromColumn, int32 FromIndex, ESkyburnProtocolEquipSlot FromEquip, ESkyburnProtocolInvColumn ToColumn, int32 ToIndex, ESkyburnProtocolEquipSlot ToEquip)
{
	UInventoryComponent* Pack = GetPlayerInventory();
	if (!Pack)
	{
		return;
	}

	ALootContainer* Loot = ActiveLootContainer.Get();
	UInventoryComponent* Stash = bStashColumnOpen ? GetOpenContainerInventory() : nullptr;

	auto TakeFromLeft = [&](int32 Index, FSkyburnProtocolItemStack& Out) -> bool
	{
		if (Loot)
		{
			if (!CanReachActor(Loot))
			{
				return false;
			}
			return Loot->TakeLootSlot(Index, 999, Out);
		}
		if (Stash)
		{
			Out = Stash->GetGridSlot(Index);
			if (!Out.IsValid())
			{
				return false;
			}
			return Stash->SetGridSlot(Index, FSkyburnProtocolItemStack());
		}
		return false;
	};

	auto PutOnLeft = [&](int32 Index, const FSkyburnProtocolItemStack& Stack) -> bool
	{
		if (Loot)
		{
			return CanReachActor(Loot) && Loot->PutLootSlot(Index, Stack);
		}
		if (Stash)
		{
			const FSkyburnProtocolItemStack Existing = Stash->GetGridSlot(Index);
			if (Existing.IsValid())
			{
				return false;
			}
			return Stash->SetGridSlot(Index, Stack);
		}
		return false;
	};

	if (FromColumn == ESkyburnProtocolInvColumn::Bag && ToColumn == ESkyburnProtocolInvColumn::Bag)
	{
		Pack->SwapGridSlots(FromIndex, ToIndex);
	}
	else if (FromColumn == ESkyburnProtocolInvColumn::Bag && ToColumn == ESkyburnProtocolInvColumn::Equip)
	{
		Pack->EquipFromGridToSlot(FromIndex, ToEquip);
	}
	else if (FromColumn == ESkyburnProtocolInvColumn::Equip && ToColumn == ESkyburnProtocolInvColumn::Bag)
	{
		Pack->UnequipToGrid(FromEquip);
	}
	else if (FromColumn == ESkyburnProtocolInvColumn::Bag && ToColumn == ESkyburnProtocolInvColumn::Plate)
	{
		Pack->InsertPlateFromGrid(FromIndex, ToIndex);
	}
	else if (FromColumn == ESkyburnProtocolInvColumn::Plate && ToColumn == ESkyburnProtocolInvColumn::Bag)
	{
		Pack->RemovePlateToGrid(FromIndex);
	}
	else if (FromColumn == ESkyburnProtocolInvColumn::Bag && ToColumn == ESkyburnProtocolInvColumn::Hotbar)
	{
		Pack->AssignHotbarFromGrid(FromIndex, ToIndex);
	}
	else if (FromColumn == ESkyburnProtocolInvColumn::Left && ToColumn == ESkyburnProtocolInvColumn::Bag)
	{
		FSkyburnProtocolItemStack Taken;
		if (TakeFromLeft(FromIndex, Taken))
		{
			const FSkyburnProtocolItemStack Dest = Pack->GetGridSlot(ToIndex);
			if (!Dest.IsValid())
			{
				Pack->SetGridSlot(ToIndex, Taken);
			}
			else if (!Pack->AddItem(Taken))
			{
				PutOnLeft(FromIndex, Taken);
			}
		}
	}
	else if (FromColumn == ESkyburnProtocolInvColumn::Bag && ToColumn == ESkyburnProtocolInvColumn::Left)
	{
		const FSkyburnProtocolItemStack Moving = Pack->GetGridSlot(FromIndex);
		if (Moving.IsValid() && PutOnLeft(ToIndex, Moving))
		{
			Pack->SetGridSlot(FromIndex, FSkyburnProtocolItemStack());
		}
	}
	else if (FromColumn == ESkyburnProtocolInvColumn::Left && ToColumn == ESkyburnProtocolInvColumn::Left && Stash)
	{
		Stash->SwapGridSlots(FromIndex, ToIndex);
	}

	if (Loot)
	{
		ClientRefreshLootInventory(Loot->GetLootGrid());
	}
}

void ASkyburnProtocolPlayerController::ServerInventoryQuickTransfer_Implementation(ESkyburnProtocolInvColumn Column, int32 Index, ESkyburnProtocolEquipSlot EquipSlot)
{
	UInventoryComponent* Pack = GetPlayerInventory();
	if (!Pack)
	{
		return;
	}

	if (Column == ESkyburnProtocolInvColumn::Equip)
	{
		Pack->UnequipToGrid(EquipSlot);
		return;
	}
	if (Column == ESkyburnProtocolInvColumn::Plate)
	{
		Pack->RemovePlateToGrid(Index);
		return;
	}
	if (Column == ESkyburnProtocolInvColumn::Bag)
	{
		if (ShouldShowInventoryLeftColumn())
		{
			if (ALootContainer* Loot = ActiveLootContainer.Get())
			{
				if (!CanReachActor(Loot))
				{
					return;
				}
				const FSkyburnProtocolItemStack Moving = Pack->GetGridSlot(Index);
				if (!Moving.IsValid())
				{
					return;
				}
				Loot->PrepareLootGrid();
				for (int32 i = 0; i < Loot->GetLootSlotCount(); ++i)
				{
					if (!Loot->GetLootSlot(i).IsValid() && Loot->PutLootSlot(i, Moving))
					{
						Pack->SetGridSlot(Index, FSkyburnProtocolItemStack());
						break;
					}
				}
				ClientRefreshLootInventory(Loot->GetLootGrid());
			}
			else if (UInventoryComponent* Stash = GetOpenContainerInventory())
			{
				Pack->QuickTransferSlot(Stash, Index);
			}
		}
		else
		{
			Pack->EquipFromGrid(Index);
		}
		return;
	}
	if (Column == ESkyburnProtocolInvColumn::Left)
	{
		if (ALootContainer* Loot = ActiveLootContainer.Get())
		{
			if (!CanReachActor(Loot))
			{
				return;
			}
			FSkyburnProtocolItemStack Taken;
			if (Loot->TakeLootSlot(Index, 999, Taken))
			{
				if (!Pack->AddItem(Taken))
				{
					Loot->PutLootSlot(Index, Taken);
				}
			}
			ClientRefreshLootInventory(Loot->GetLootGrid());
		}
		else if (UInventoryComponent* Stash = GetOpenContainerInventory())
		{
			Stash->QuickTransferSlot(Pack, Index);
		}
	}
}

void ASkyburnProtocolPlayerController::ServerInventoryTakeAll_Implementation()
{
	UInventoryComponent* Pack = GetPlayerInventory();
	if (!Pack)
	{
		return;
	}
	if (ALootContainer* Loot = ActiveLootContainer.Get())
	{
		if (!CanReachActor(Loot))
		{
			return;
		}
		Loot->PrepareLootGrid();
		for (int32 i = 0; i < Loot->GetLootSlotCount(); ++i)
		{
			FSkyburnProtocolItemStack Taken;
			if (Loot->TakeLootSlot(i, 999, Taken) && !Pack->AddItem(Taken))
			{
				Loot->PutLootSlot(i, Taken);
			}
		}
		ClientRefreshLootInventory(Loot->GetLootGrid());
		return;
	}
	if (UInventoryComponent* Stash = GetOpenContainerInventory())
	{
		Pack->TakeAllFrom(Stash);
	}
}

void ASkyburnProtocolPlayerController::ServerInventoryQuickTransferAll_Implementation()
{
	UInventoryComponent* Pack = GetPlayerInventory();
	if (!Pack || !ShouldShowInventoryLeftColumn())
	{
		return;
	}
	if (ALootContainer* Loot = ActiveLootContainer.Get())
	{
		ServerInventoryTakeAll();
		return;
	}
	if (UInventoryComponent* Stash = GetOpenContainerInventory())
	{
		for (int32 i = 0; i < Pack->GetCapacity(); ++i)
		{
			if (Pack->GetGridSlot(i).IsValid())
			{
				Pack->QuickTransferSlot(Stash, i);
			}
		}
	}
}
