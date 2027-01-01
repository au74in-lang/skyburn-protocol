// Copyright Skyburn Protocol. All Rights Reserved.

#include "Loot/Inventory/InventoryComponent.h"
#include "Loot/SkyburnProtocolLootLibrary.h"
#include "Loot/SkyburnProtocolEconomyCatalog.h"
#include "Core/SkyburnProtocolDataCatalog.h"
#include "Framework/SkyburnProtocolGameInstance.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Combat/SkyburnProtocolAttributeSet.h"
#include "Characters/SkyburnProtocolCharacter.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Net/UnrealNetwork.h"

UInventoryComponent::UInventoryComponent()
{
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = false;
	Capacity = SkyburnProtocolConstants::BackpackSize;
}

void UInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
	EnsureGrid();
	RefreshHotbarLinks();
	RefreshCompactView();
	RefreshVisibleGear();
}

void UInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UInventoryComponent, Backpack, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UInventoryComponent, Hotbar, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UInventoryComponent, EquippedGun, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UInventoryComponent, EquippedArmor, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UInventoryComponent, EquippedBackpack, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UInventoryComponent, ActiveHotbarIndex, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(UInventoryComponent, Capacity, COND_OwnerOnly);
	DOREPLIFETIME(UInventoryComponent, InventoryKind);
	DOREPLIFETIME(UInventoryComponent, VisibleHeldItemId);
	DOREPLIFETIME(UInventoryComponent, VisibleArmorItemId);
	DOREPLIFETIME(UInventoryComponent, VisibleBackpackItemId);
}

bool UInventoryComponent::HasOwnerAuthority() const
{
	return GetOwner() && GetOwner()->HasAuthority();
}

void UInventoryComponent::EnsureGrid()
{
	const int32 Size = FMath::Max(1, Capacity);
	if (Backpack.Num() != Size)
	{
		TArray<FSkyburnProtocolItemStack> Compact;
		for (const FSkyburnProtocolItemStack& Stack : Backpack)
		{
			if (Stack.IsValid())
			{
				Compact.Add(Stack);
			}
		}
		Backpack.SetNum(Size);
		for (int32 i = 0; i < Size; ++i)
		{
			Backpack[i] = Compact.IsValidIndex(i) ? Compact[i] : FSkyburnProtocolItemStack();
		}
	}
	if (Hotbar.Num() != SkyburnProtocolConstants::HotbarSize)
	{
		Hotbar.SetNum(SkyburnProtocolConstants::HotbarSize);
	}
}

void UInventoryComponent::SetCapacity(int32 NewCapacity)
{
	if (!HasOwnerAuthority())
	{
		return;
	}
	Capacity = FMath::Clamp(NewCapacity, 1, SkyburnProtocolLootConstants::HomesteadStashSize);
	EnsureGrid();
	NotifyChanged();
}

void UInventoryComponent::RefreshHotbarLinks()
{
	if (Hotbar.Num() != SkyburnProtocolConstants::HotbarSize)
	{
		Hotbar.SetNum(SkyburnProtocolConstants::HotbarSize);
	}
	for (int32 i = 0; i < SkyburnProtocolConstants::HotbarSize; ++i)
	{
		Hotbar[i] = Backpack.IsValidIndex(i) ? Backpack[i] : FSkyburnProtocolItemStack();
	}
}

void UInventoryComponent::RefreshCompactView()
{
	CompactBackpack.Reset();
	for (const FSkyburnProtocolItemStack& Slot : Backpack)
	{
		if (Slot.IsValid())
		{
			CompactBackpack.Add(Slot);
		}
	}
}

void UInventoryComponent::RefreshVisibleGear()
{
	VisibleHeldItemId = NAME_None;
	if (EquippedGun.IsValid())
	{
		VisibleHeldItemId = EquippedGun.ItemId;
	}
	else if (Backpack.IsValidIndex(ActiveHotbarIndex) && Backpack[ActiveHotbarIndex].IsValid())
	{
		VisibleHeldItemId = Backpack[ActiveHotbarIndex].ItemId;
	}

	VisibleArmorItemId = EquippedArmor.IsValid() ? EquippedArmor.ItemId : NAME_None;
	VisibleBackpackItemId = EquippedBackpack.IsValid() ? EquippedBackpack.ItemId : NAME_None;
}

void UInventoryComponent::ApplyArmorShields()
{
	if (!HasOwnerAuthority() || InventoryKind != ESkyburnProtocolInventoryKind::Backpack)
	{
		return;
	}

	ASkyburnProtocolPlayerState* PS = Cast<ASkyburnProtocolPlayerState>(GetOwner());
	if (!PS)
	{
		return;
	}

	USkyburnProtocolAttributeSet* Attr = PS->GetAttributeSet();
	if (!Attr)
	{
		return;
	}

	int32 Bars = 0;
	if (EquippedArmor.IsValid())
	{
		if (const FSkyburnProtocolItemRow* Row = USkyburnProtocolLootLibrary::FindItemRow(this, EquippedArmor.ItemId))
		{
			Bars = FMath::Clamp(Row->ShieldBars, 0, SkyburnProtocolConstants::MaxShieldBars);
		}
	}

	Attr->SetShieldTier(static_cast<float>(Bars));
	Attr->SetMaxShield(static_cast<float>(Bars) * SkyburnProtocolConstants::ShieldPerBar);
	Attr->SetShield(FMath::Min(Attr->GetShield(), Attr->GetMaxShield()));
	if (Bars > 0 && Attr->GetShield() <= 0.f)
	{
		Attr->SetShield(Attr->GetMaxShield());
	}
}

void UInventoryComponent::NotifyChanged()
{
	RefreshHotbarLinks();
	RefreshCompactView();
	RefreshVisibleGear();
	OnInventoryChanged.Broadcast();
}

int32 UInventoryComponent::FindEmptySlot() const
{
	for (int32 i = 0; i < Backpack.Num(); ++i)
	{
		if (!Backpack[i].IsValid())
		{
			return i;
		}
	}
	return INDEX_NONE;
}

int32 UInventoryComponent::FindStackableSlot(const FSkyburnProtocolItemStack& Stack, int32 MaxStack) const
{
	for (int32 i = 0; i < Backpack.Num(); ++i)
	{
		if (Backpack[i].ItemId == Stack.ItemId
			&& Backpack[i].RaidRarity == Stack.RaidRarity
			&& Backpack[i].Quantity < MaxStack)
		{
			return i;
		}
	}
	return INDEX_NONE;
}

int32 UInventoryComponent::FindStackIndex(FName ItemId) const
{
	for (int32 i = 0; i < Backpack.Num(); ++i)
	{
		if (Backpack[i].ItemId == ItemId && Backpack[i].IsValid())
		{
			return i;
		}
	}
	return INDEX_NONE;
}

bool UInventoryComponent::AddItem(const FSkyburnProtocolItemStack& Stack)
{
	if (!HasOwnerAuthority() || !Stack.IsValid())
	{
		return false;
	}
	if (Stack.Quantity > SkyburnProtocolLootConstants::MaxRpcQuantity)
	{
		return false;
	}

	const FSkyburnProtocolItemRow* Row = USkyburnProtocolLootLibrary::FindItemRow(this, Stack.ItemId);
	if (!Row)
	{
		return false;
	}

	EnsureGrid();
	const int32 MaxStack = FMath::Max(1, Row->MaxStack);
	int32 Remaining = Stack.Quantity;

	while (Remaining > 0)
	{
		const int32 StackIndex = FindStackableSlot(Stack, MaxStack);
		if (StackIndex != INDEX_NONE)
		{
			const int32 Space = MaxStack - Backpack[StackIndex].Quantity;
			const int32 Moved = FMath::Min(Space, Remaining);
			Backpack[StackIndex].Quantity += Moved;
			Remaining -= Moved;
			continue;
		}

		const int32 Empty = FindEmptySlot();
		if (Empty == INDEX_NONE)
		{
			NotifyChanged();
			return Remaining < Stack.Quantity;
		}

		FSkyburnProtocolItemStack Placed = Stack;
		Placed.Quantity = FMath::Min(Remaining, MaxStack);
		Placed.ProgressionTier = Row->ProgressionTier;
		Backpack[Empty] = Placed;
		Remaining -= Placed.Quantity;
	}

	if (InventoryKind == ESkyburnProtocolInventoryKind::Backpack)
	{
		if (Row->Category == ESkyburnProtocolItemCategory::Weapon && !EquippedGun.IsValid())
		{
			const int32 Index = FindStackIndex(Stack.ItemId);
			if (Index != INDEX_NONE)
			{
				EquippedGun = Backpack[Index];
				EquippedGun.Quantity = 1;
				if (Backpack[Index].Quantity <= 1)
				{
					Backpack[Index] = FSkyburnProtocolItemStack();
				}
				else
				{
					Backpack[Index].Quantity -= 1;
				}
			}
		}
		else if (Row->Category == ESkyburnProtocolItemCategory::Armor && !EquippedArmor.IsValid())
		{
			const int32 Index = FindStackIndex(Stack.ItemId);
			if (Index != INDEX_NONE)
			{
				EquippedArmor = Backpack[Index];
				EquippedArmor.Quantity = 1;
				Backpack[Index] = FSkyburnProtocolItemStack();
				ApplyArmorShields();
			}
		}
	}

	NotifyChanged();
	return Remaining == 0;
}

bool UInventoryComponent::RemoveItem(FName ItemId, int32 Quantity)
{
	if (!HasOwnerAuthority() || Quantity <= 0 || ItemId.IsNone())
	{
		return false;
	}

	if (CountItem(ItemId) < Quantity)
	{
		return false;
	}

	int32 Remaining = Quantity;
	auto Consume = [&Remaining](FSkyburnProtocolItemStack& Slot, FName Id)
	{
		if (Remaining <= 0 || Slot.ItemId != Id || !Slot.IsValid())
		{
			return;
		}
		const int32 Take = FMath::Min(Slot.Quantity, Remaining);
		Slot.Quantity -= Take;
		Remaining -= Take;
		if (Slot.Quantity <= 0)
		{
			Slot = FSkyburnProtocolItemStack();
		}
	};

	Consume(EquippedGun, ItemId);
	Consume(EquippedArmor, ItemId);
	Consume(EquippedBackpack, ItemId);
	for (FSkyburnProtocolItemStack& Slot : Backpack)
	{
		Consume(Slot, ItemId);
	}

	ApplyArmorShields();
	NotifyChanged();
	return Remaining == 0;
}

int32 UInventoryComponent::CountItem(FName ItemId) const
{
	int32 Total = 0;
	auto Add = [&Total, ItemId](const FSkyburnProtocolItemStack& Slot)
	{
		if (Slot.ItemId == ItemId)
		{
			Total += Slot.Quantity;
		}
	};
	Add(EquippedGun);
	Add(EquippedArmor);
	Add(EquippedBackpack);
	for (const FSkyburnProtocolItemStack& Slot : Backpack)
	{
		Add(Slot);
	}
	return Total;
}

void UInventoryComponent::SetActiveHotbarIndex(int32 Index)
{
	if (!HasOwnerAuthority())
	{
		return;
	}
	if (Index < 0 || Index >= SkyburnProtocolConstants::HotbarSize)
	{
		return;
	}
	ActiveHotbarIndex = Index;
	NotifyChanged();
}

bool UInventoryComponent::MoveToHotbar(int32 BackpackIndex, int32 HotbarIndex)
{
	if (!HasOwnerAuthority())
	{
		return false;
	}
	EnsureGrid();
	if (!Backpack.IsValidIndex(BackpackIndex) || HotbarIndex < 0 || HotbarIndex >= SkyburnProtocolConstants::HotbarSize)
	{
		return false;
	}
	return SwapGridSlots(BackpackIndex, HotbarIndex);
}

bool UInventoryComponent::SwapGridSlots(int32 A, int32 B)
{
	if (!HasOwnerAuthority())
	{
		return false;
	}
	EnsureGrid();
	if (!Backpack.IsValidIndex(A) || !Backpack.IsValidIndex(B) || A == B)
	{
		return false;
	}
	Backpack.Swap(A, B);
	NotifyChanged();
	return true;
}

bool UInventoryComponent::EquipFromGrid(int32 GridIndex)
{
	if (!HasOwnerAuthority())
	{
		return false;
	}
	EnsureGrid();
	if (!Backpack.IsValidIndex(GridIndex) || !Backpack[GridIndex].IsValid())
	{
		return false;
	}

	const FSkyburnProtocolItemRow* Row = USkyburnProtocolLootLibrary::FindItemRow(this, Backpack[GridIndex].ItemId);
	if (!Row)
	{
		return false;
	}

	FSkyburnProtocolItemStack* Dest = nullptr;
	if (Row->Category == ESkyburnProtocolItemCategory::Weapon)
	{
		Dest = &EquippedGun;
	}
	else if (Row->Category == ESkyburnProtocolItemCategory::Armor || Row->Category == ESkyburnProtocolItemCategory::Shield)
	{
		Dest = &EquippedArmor;
	}
	else
	{
		return false;
	}

	FSkyburnProtocolItemStack Previous = *Dest;
	*Dest = Backpack[GridIndex];
	Backpack[GridIndex] = Previous;
	ApplyArmorShields();
	NotifyChanged();
	return true;
}

bool UInventoryComponent::UnequipToGrid(ESkyburnProtocolEquipSlot Slot)
{
	if (!HasOwnerAuthority())
	{
		return false;
	}
	EnsureGrid();
	FSkyburnProtocolItemStack* Source = nullptr;
	switch (Slot)
	{
	case ESkyburnProtocolEquipSlot::Gun: Source = &EquippedGun; break;
	case ESkyburnProtocolEquipSlot::Armor: Source = &EquippedArmor; break;
	case ESkyburnProtocolEquipSlot::Backpack: Source = &EquippedBackpack; break;
	default: break;
	}
	if (!Source || !Source->IsValid())
	{
		return false;
	}
	const int32 Empty = FindEmptySlot();
	if (Empty == INDEX_NONE)
	{
		return false;
	}
	Backpack[Empty] = *Source;
	*Source = FSkyburnProtocolItemStack();
	ApplyArmorShields();
	NotifyChanged();
	return true;
}

FSkyburnProtocolItemStack UInventoryComponent::GetHotbarSlot(int32 Index) const
{
	if (Backpack.IsValidIndex(Index) && Index < SkyburnProtocolConstants::HotbarSize)
	{
		return Backpack[Index];
	}
	return Hotbar.IsValidIndex(Index) ? Hotbar[Index] : FSkyburnProtocolItemStack();
}

FSkyburnProtocolItemStack UInventoryComponent::GetGridSlot(int32 Index) const
{
	return Backpack.IsValidIndex(Index) ? Backpack[Index] : FSkyburnProtocolItemStack();
}

FSkyburnProtocolItemStack UInventoryComponent::GetEquipment(ESkyburnProtocolEquipSlot Slot) const
{
	switch (Slot)
	{
	case ESkyburnProtocolEquipSlot::Gun: return EquippedGun;
	case ESkyburnProtocolEquipSlot::Armor: return EquippedArmor;
	case ESkyburnProtocolEquipSlot::Backpack: return EquippedBackpack;
	default: return FSkyburnProtocolItemStack();
	}
}

void UInventoryComponent::ClearAll()
{
	if (!HasOwnerAuthority())
	{
		return;
	}
	EnsureGrid();
	for (FSkyburnProtocolItemStack& Slot : Backpack)
	{
		Slot = FSkyburnProtocolItemStack();
	}
	EquippedGun = FSkyburnProtocolItemStack();
	EquippedArmor = FSkyburnProtocolItemStack();
	EquippedBackpack = FSkyburnProtocolItemStack();
	ApplyArmorShields();
	NotifyChanged();
}

TArray<FSkyburnProtocolItemStack> UInventoryComponent::DumpAllItems() const
{
	TArray<FSkyburnProtocolItemStack> All;
	auto Add = [&All](const FSkyburnProtocolItemStack& Slot)
	{
		if (Slot.IsValid())
		{
			All.Add(Slot);
		}
	};
	Add(EquippedGun);
	Add(EquippedArmor);
	Add(EquippedBackpack);
	for (const FSkyburnProtocolItemStack& Slot : Backpack)
	{
		Add(Slot);
	}
	return All;
}

FName UInventoryComponent::GetVisibleHeldItemId() const
{
	if (!VisibleHeldItemId.IsNone())
	{
		return VisibleHeldItemId;
	}
	if (EquippedGun.IsValid())
	{
		return EquippedGun.ItemId;
	}
	if (Backpack.IsValidIndex(ActiveHotbarIndex) && Backpack[ActiveHotbarIndex].IsValid())
	{
		return Backpack[ActiveHotbarIndex].ItemId;
	}
	return NAME_None;
}

bool UInventoryComponent::TransferTo(UInventoryComponent* Target, int32 FromIndex, int32 Quantity)
{
	if (!HasOwnerAuthority() || !Target || Target == this || Quantity <= 0)
	{
		return false;
	}
	EnsureGrid();
	if (!Backpack.IsValidIndex(FromIndex) || !Backpack[FromIndex].IsValid())
	{
		return false;
	}

	FSkyburnProtocolItemStack Moving = Backpack[FromIndex];
	Moving.Quantity = FMath::Min(Quantity, Moving.Quantity);
	if (!Target->AddItem(Moving))
	{
		return false;
	}

	Backpack[FromIndex].Quantity -= Moving.Quantity;
	if (Backpack[FromIndex].Quantity <= 0)
	{
		Backpack[FromIndex] = FSkyburnProtocolItemStack();
	}
	NotifyChanged();
	return true;
}

bool UInventoryComponent::ValidateClientPawnDistance(const AActor* Other) const
{
	if (!Other)
	{
		return false;
	}
	const AActor* OwnerActor = GetOwner();
	const APawn* Pawn = nullptr;
	if (const APlayerState* PS = Cast<APlayerState>(OwnerActor))
	{
		Pawn = PS->GetPawn();
	}
	else
	{
		Pawn = Cast<APawn>(OwnerActor);
		if (!Pawn)
		{
			if (const AActor* OwnerOwner = OwnerActor ? OwnerActor->GetOwner() : nullptr)
			{
				Pawn = Cast<APawn>(OwnerOwner);
			}
		}
	}
	if (!Pawn)
	{
		return true;
	}
	return FVector::Dist(Pawn->GetActorLocation(), Other->GetActorLocation()) <= SkyburnProtocolLootConstants::InteractRange + 80.f;
}

bool UInventoryComponent::ServerMoveToHotbar_Validate(int32 BackpackIndex, int32 HotbarIndex)
{
	return BackpackIndex >= 0 && BackpackIndex < SkyburnProtocolLootConstants::HomesteadStashSize
		&& HotbarIndex >= 0 && HotbarIndex < SkyburnProtocolConstants::HotbarSize;
}

void UInventoryComponent::ServerMoveToHotbar_Implementation(int32 BackpackIndex, int32 HotbarIndex)
{
	MoveToHotbar(BackpackIndex, HotbarIndex);
}

bool UInventoryComponent::ServerSwapGridSlots_Validate(int32 A, int32 B)
{
	return A >= 0 && B >= 0 && A < SkyburnProtocolLootConstants::HomesteadStashSize && B < SkyburnProtocolLootConstants::HomesteadStashSize;
}

void UInventoryComponent::ServerSwapGridSlots_Implementation(int32 A, int32 B)
{
	SwapGridSlots(A, B);
}

bool UInventoryComponent::ServerEquipFromGrid_Validate(int32 GridIndex)
{
	return GridIndex >= 0 && GridIndex < SkyburnProtocolLootConstants::HomesteadStashSize;
}

void UInventoryComponent::ServerEquipFromGrid_Implementation(int32 GridIndex)
{
	EquipFromGrid(GridIndex);
}

bool UInventoryComponent::ServerUnequip_Validate(ESkyburnProtocolEquipSlot Slot)
{
	return Slot == ESkyburnProtocolEquipSlot::Gun || Slot == ESkyburnProtocolEquipSlot::Armor || Slot == ESkyburnProtocolEquipSlot::Backpack;
}

void UInventoryComponent::ServerUnequip_Implementation(ESkyburnProtocolEquipSlot Slot)
{
	UnequipToGrid(Slot);
}

bool UInventoryComponent::ServerTransferTo_Validate(UInventoryComponent* Target, int32 FromIndex, int32 Quantity)
{
	return Target != nullptr && FromIndex >= 0 && FromIndex < SkyburnProtocolLootConstants::HomesteadStashSize
		&& Quantity > 0 && Quantity <= SkyburnProtocolLootConstants::MaxRpcQuantity;
}

void UInventoryComponent::ServerTransferTo_Implementation(UInventoryComponent* Target, int32 FromIndex, int32 Quantity)
{
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (Now - LastTransferServerTime < SkyburnProtocolLootConstants::TransferCooldownSeconds)
	{
		return;
	}
	LastTransferServerTime = Now;

	if (!Target || !Target->GetOwner())
	{
		return;
	}
	if (!ValidateClientPawnDistance(Target->GetOwner()))
	{
		return;
	}
	TransferTo(Target, FromIndex, Quantity);
}

bool UInventoryComponent::ServerSetActiveHotbarIndex_Validate(int32 Index)
{
	return Index >= 0 && Index < SkyburnProtocolConstants::HotbarSize;
}

void UInventoryComponent::ServerSetActiveHotbarIndex_Implementation(int32 Index)
{
	SetActiveHotbarIndex(Index);
}

void UInventoryComponent::OnRep_Backpack()
{
	RefreshHotbarLinks();
	RefreshCompactView();
	OnInventoryChanged.Broadcast();
}

void UInventoryComponent::OnRep_Hotbar()
{
	OnInventoryChanged.Broadcast();
}

void UInventoryComponent::OnRep_Equipment()
{
	OnInventoryChanged.Broadcast();
}
