// Copyright Skyburn Protocol. All Rights Reserved.

#include "Loot/Inventory/InventoryComponent.h"
#include "Loot/Inventory/SkyburnProtocolInventoryConfig.h"
#include "Loot/SkyburnProtocolLootLibrary.h"
#include "Core/SkyburnProtocolTypes.h"

int32 UInventoryComponent::OccupiedSlotCount() const
{
	int32 Highest = 0;
	for (int32 i = 0; i < Backpack.Num(); ++i)
	{
		if (Backpack[i].IsValid())
		{
			Highest = i + 1;
		}
	}
	return Highest;
}

void UInventoryComponent::MigrateLegacyRigSlot()
{
	if (!EquippedRig.IsValid() && EquippedBackpack.IsValid() && EquippedBackpack.ItemId.ToString().StartsWith(TEXT("rig-")))
	{
		EquippedRig = EquippedBackpack;
		EquippedBackpack = FSkyburnProtocolItemStack();
	}
}

ESkyburnProtocolProgressionTier UInventoryComponent::BackpackTier() const
{
	if (!EquippedBackpack.IsValid())
	{
		return ESkyburnProtocolProgressionTier::Common;
	}
	if (const FSkyburnProtocolItemRow* Row = USkyburnProtocolLootLibrary::FindItemRow(this, EquippedBackpack.ItemId))
	{
		return Row->ProgressionTier;
	}
	const FString Id = EquippedBackpack.ItemId.ToString();
	if (Id.EndsWith(TEXT("4"))) return ESkyburnProtocolProgressionTier::Legendary;
	if (Id.EndsWith(TEXT("3"))) return ESkyburnProtocolProgressionTier::Epic;
	if (Id.EndsWith(TEXT("2"))) return ESkyburnProtocolProgressionTier::Uncommon;
	return ESkyburnProtocolProgressionTier::Common;
}

int32 UInventoryComponent::GetVestPlateSlots() const
{
	if (!EquippedArmor.IsValid())
	{
		return 0;
	}
	int32 Bars = 0;
	if (const FSkyburnProtocolItemRow* Row = USkyburnProtocolLootLibrary::FindItemRow(this, EquippedArmor.ItemId))
	{
		Bars = Row->ShieldBars > 0 ? Row->ShieldBars : Row->ArmorTier;
	}
	return FMath::Clamp(Bars, 0, USkyburnProtocolInventoryConfig::GetSizes().MaxPlateSlots);
}

void UInventoryComponent::FillVestPlates()
{
	EnsureLoadout();
	const int32 Slots = GetVestPlateSlots();
	for (int32 i = 0; i < VestPlates.Num(); ++i)
	{
		if (i < Slots)
		{
			if (!VestPlates[i].IsValid())
			{
				VestPlates[i].ItemId = TEXT("plate");
				VestPlates[i].Quantity = 1;
			}
		}
		else
		{
			VestPlates[i] = FSkyburnProtocolItemStack();
		}
	}
}

FSkyburnProtocolItemStack* UInventoryComponent::MutableEquipment(ESkyburnProtocolEquipSlot Slot)
{
	switch (Slot)
	{
	case ESkyburnProtocolEquipSlot::Gun: return &EquippedGun;
	case ESkyburnProtocolEquipSlot::Secondary: return &EquippedSecondary;
	case ESkyburnProtocolEquipSlot::Armor: return &EquippedArmor;
	case ESkyburnProtocolEquipSlot::Backpack: return &EquippedBackpack;
	case ESkyburnProtocolEquipSlot::Helmet: return &EquippedHelmet;
	case ESkyburnProtocolEquipSlot::Rig: return &EquippedRig;
	case ESkyburnProtocolEquipSlot::Melee: return &EquippedMelee;
	case ESkyburnProtocolEquipSlot::Gadget: return &EquippedGadget;
	default: return nullptr;
	}
}

const FSkyburnProtocolItemStack* UInventoryComponent::ConstEquipment(ESkyburnProtocolEquipSlot Slot) const
{
	return const_cast<UInventoryComponent*>(this)->MutableEquipment(Slot);
}

bool UInventoryComponent::CanPlaceInEquipSlot(const FSkyburnProtocolItemRow* Row, ESkyburnProtocolEquipSlot Slot) const
{
	if (!Row)
	{
		return false;
	}
	switch (Slot)
	{
	case ESkyburnProtocolEquipSlot::Gun:
	case ESkyburnProtocolEquipSlot::Secondary:
		return Row->Category == ESkyburnProtocolItemCategory::Weapon;
	case ESkyburnProtocolEquipSlot::Armor:
		return Row->Category == ESkyburnProtocolItemCategory::Armor || Row->Category == ESkyburnProtocolItemCategory::Shield;
	case ESkyburnProtocolEquipSlot::Backpack:
		return Row->Category == ESkyburnProtocolItemCategory::Backpack;
	case ESkyburnProtocolEquipSlot::Helmet:
		return Row->Category == ESkyburnProtocolItemCategory::Helmet;
	case ESkyburnProtocolEquipSlot::Rig:
		return Row->Category == ESkyburnProtocolItemCategory::Rig;
	case ESkyburnProtocolEquipSlot::Melee:
		return Row->Category == ESkyburnProtocolItemCategory::Melee;
	case ESkyburnProtocolEquipSlot::Gadget:
		return Row->Category == ESkyburnProtocolItemCategory::Gadget;
	default:
		return false;
	}
}

bool UInventoryComponent::EquipFromGridToSlot(int32 GridIndex, ESkyburnProtocolEquipSlot Slot)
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
	if (!CanPlaceInEquipSlot(Row, Slot))
	{
		return false;
	}
	FSkyburnProtocolItemStack* Dest = MutableEquipment(Slot);
	if (!Dest)
	{
		return false;
	}
	FSkyburnProtocolItemStack Previous = *Dest;
	*Dest = Backpack[GridIndex];
	Backpack[GridIndex] = Previous;
	if (Slot == ESkyburnProtocolEquipSlot::Armor)
	{
		FillVestPlates();
	}
	StowLockedGear();
	RefreshCarryCapacity();
	ApplyArmorShields();
	NotifyChanged();
	return true;
}

bool UInventoryComponent::SetGridSlot(int32 Index, const FSkyburnProtocolItemStack& Stack)
{
	if (!HasOwnerAuthority())
	{
		return false;
	}
	EnsureGrid();
	if (!Backpack.IsValidIndex(Index))
	{
		return false;
	}
	Backpack[Index] = Stack;
	NotifyChanged();
	return true;
}

bool UInventoryComponent::MoveGridSlotTo(UInventoryComponent* Target, int32 FromIndex, int32 ToIndex)
{
	if (!HasOwnerAuthority() || !Target)
	{
		return false;
	}
	EnsureGrid();
	Target->EnsureGrid();
	if (!Backpack.IsValidIndex(FromIndex) || !Backpack[FromIndex].IsValid() || !Target->Backpack.IsValidIndex(ToIndex))
	{
		return false;
	}

	if (Target == this)
	{
		return SwapGridSlots(FromIndex, ToIndex);
	}

	FSkyburnProtocolItemStack Source = Backpack[FromIndex];
	FSkyburnProtocolItemStack Dest = Target->Backpack[ToIndex];
	const FSkyburnProtocolItemRow* Row = USkyburnProtocolLootLibrary::FindItemRow(this, Source.ItemId);
	const int32 MaxStack = Row ? FMath::Max(1, Row->MaxStack) : 1;

	if (Dest.IsValid() && Dest.ItemId == Source.ItemId && Dest.RaidRarity == Source.RaidRarity && Dest.Quantity < MaxStack)
	{
		const int32 Space = MaxStack - Dest.Quantity;
		const int32 Moved = FMath::Min(Space, Source.Quantity);
		Target->Backpack[ToIndex].Quantity += Moved;
		Backpack[FromIndex].Quantity -= Moved;
		if (Backpack[FromIndex].Quantity <= 0)
		{
			Backpack[FromIndex] = FSkyburnProtocolItemStack();
		}
	}
	else
	{
		Target->Backpack[ToIndex] = Source;
		Backpack[FromIndex] = Dest;
	}

	NotifyChanged();
	Target->NotifyChanged();
	return true;
}

bool UInventoryComponent::QuickTransferSlot(UInventoryComponent* Target, int32 FromIndex)
{
	if (!Target)
	{
		return false;
	}
	EnsureGrid();
	if (!Backpack.IsValidIndex(FromIndex) || !Backpack[FromIndex].IsValid())
	{
		return false;
	}
	return TransferTo(Target, FromIndex, Backpack[FromIndex].Quantity);
}

int32 UInventoryComponent::TakeAllFrom(UInventoryComponent* Source)
{
	if (!HasOwnerAuthority() || !Source || Source == this)
	{
		return 0;
	}
	int32 Taken = 0;
	Source->EnsureGrid();
	for (int32 i = 0; i < Source->Backpack.Num(); ++i)
	{
		if (!Source->Backpack[i].IsValid())
		{
			continue;
		}
		const int32 Qty = Source->Backpack[i].Quantity;
		if (Source->TransferTo(this, i, Qty))
		{
			++Taken;
		}
	}
	return Taken;
}

bool UInventoryComponent::InsertPlateFromGrid(int32 GridIndex, int32 PlateIndex)
{
	if (!HasOwnerAuthority() || !EquippedArmor.IsValid())
	{
		return false;
	}
	EnsureGrid();
	EnsureLoadout();
	if (!Backpack.IsValidIndex(GridIndex) || !Backpack[GridIndex].IsValid())
	{
		return false;
	}
	if (Backpack[GridIndex].ItemId != TEXT("plate") && Backpack[GridIndex].ItemId != TEXT("cell"))
	{
		return false;
	}
	if (PlateIndex < 0 || PlateIndex >= GetVestPlateSlots() || VestPlates[PlateIndex].IsValid())
	{
		return false;
	}
	VestPlates[PlateIndex].ItemId = Backpack[GridIndex].ItemId;
	VestPlates[PlateIndex].Quantity = 1;
	Backpack[GridIndex].Quantity -= 1;
	if (Backpack[GridIndex].Quantity <= 0)
	{
		Backpack[GridIndex] = FSkyburnProtocolItemStack();
	}
	NotifyChanged();
	return true;
}

bool UInventoryComponent::RemovePlateToGrid(int32 PlateIndex)
{
	if (!HasOwnerAuthority())
	{
		return false;
	}
	EnsureLoadout();
	if (!VestPlates.IsValidIndex(PlateIndex) || !VestPlates[PlateIndex].IsValid())
	{
		return false;
	}
	const int32 Empty = FindEmptySlot();
	if (Empty == INDEX_NONE)
	{
		return false;
	}
	Backpack[Empty] = VestPlates[PlateIndex];
	VestPlates[PlateIndex] = FSkyburnProtocolItemStack();
	NotifyChanged();
	return true;
}

bool UInventoryComponent::AssignHotbarFromGrid(int32 GridIndex, int32 HotbarIndex)
{
	if (!HasOwnerAuthority())
	{
		return false;
	}
	EnsureGrid();
	EnsureLoadout();
	if (!Backpack.IsValidIndex(GridIndex) || HotbarIndex < 0 || HotbarIndex >= GetUnlockedHotbarSlots())
	{
		return false;
	}
	if (HotbarIndex <= 1)
	{
		return EquipFromGridToSlot(GridIndex, HotbarIndex == 0 ? ESkyburnProtocolEquipSlot::Gun : ESkyburnProtocolEquipSlot::Secondary);
	}
	const int32 GearIndex = HotbarIndex - SkyburnProtocolConstants::WeaponHotbarSlots;
	if (!GearSlots.IsValidIndex(GearIndex))
	{
		return false;
	}
	FSkyburnProtocolItemStack Previous = GearSlots[GearIndex];
	GearSlots[GearIndex] = Backpack[GridIndex];
	Backpack[GridIndex] = Previous;
	NotifyChanged();
	return true;
}

bool UInventoryComponent::GrantBackpack(int32 Tier)
{
	if (!HasOwnerAuthority())
	{
		return false;
	}
	const int32 Clamped = FMath::Clamp(Tier, 1, 4);
	FSkyburnProtocolItemStack Pack;
	Pack.ItemId = FName(*FString::Printf(TEXT("pack-%d"), Clamped));
	Pack.Quantity = 1;
	if (EquippedBackpack.IsValid())
	{
		const int32 Empty = FindEmptySlot();
		if (Empty == INDEX_NONE)
		{
			return false;
		}
		Backpack[Empty] = EquippedBackpack;
	}
	EquippedBackpack = Pack;
	RefreshCarryCapacity();
	NotifyChanged();
	return true;
}

bool UInventoryComponent::GrantHelmet()
{
	if (!HasOwnerAuthority())
	{
		return false;
	}
	FSkyburnProtocolItemStack Helm;
	Helm.ItemId = TEXT("helm-1");
	Helm.Quantity = 1;
	if (EquippedHelmet.IsValid())
	{
		const int32 Empty = FindEmptySlot();
		if (Empty == INDEX_NONE)
		{
			return false;
		}
		Backpack[Empty] = EquippedHelmet;
	}
	EquippedHelmet = Helm;
	NotifyChanged();
	return true;
}

bool UInventoryComponent::ServerMoveGridSlotTo_Validate(UInventoryComponent* Target, int32 FromIndex, int32 ToIndex)
{
	return Target != nullptr
		&& FromIndex >= 0 && FromIndex < SkyburnProtocolLootConstants::MaxInventorySlots
		&& ToIndex >= 0 && ToIndex < SkyburnProtocolLootConstants::MaxInventorySlots;
}

void UInventoryComponent::ServerMoveGridSlotTo_Implementation(UInventoryComponent* Target, int32 FromIndex, int32 ToIndex)
{
	if (Target && Target->GetOwner() && Target != this && !ValidateClientPawnDistance(Target->GetOwner()) && !ValidateClientPawnDistance(GetOwner()))
	{
		return;
	}
	MoveGridSlotTo(Target, FromIndex, ToIndex);
}

bool UInventoryComponent::ServerQuickTransferSlot_Validate(UInventoryComponent* Target, int32 FromIndex)
{
	return Target != nullptr && FromIndex >= 0 && FromIndex < SkyburnProtocolLootConstants::MaxInventorySlots;
}

void UInventoryComponent::ServerQuickTransferSlot_Implementation(UInventoryComponent* Target, int32 FromIndex)
{
	QuickTransferSlot(Target, FromIndex);
}

bool UInventoryComponent::ServerTakeAllFrom_Validate(UInventoryComponent* Source)
{
	return Source != nullptr;
}

void UInventoryComponent::ServerTakeAllFrom_Implementation(UInventoryComponent* Source)
{
	TakeAllFrom(Source);
}

bool UInventoryComponent::ServerEquipFromGridToSlot_Validate(int32 GridIndex, ESkyburnProtocolEquipSlot Slot)
{
	return GridIndex >= 0 && GridIndex < SkyburnProtocolLootConstants::MaxInventorySlots
		&& ServerUnequip_Validate(Slot);
}

void UInventoryComponent::ServerEquipFromGridToSlot_Implementation(int32 GridIndex, ESkyburnProtocolEquipSlot Slot)
{
	EquipFromGridToSlot(GridIndex, Slot);
}

bool UInventoryComponent::ServerInsertPlateFromGrid_Validate(int32 GridIndex, int32 PlateIndex)
{
	return GridIndex >= 0 && GridIndex < SkyburnProtocolLootConstants::MaxInventorySlots && PlateIndex >= 0 && PlateIndex < 8;
}

void UInventoryComponent::ServerInsertPlateFromGrid_Implementation(int32 GridIndex, int32 PlateIndex)
{
	InsertPlateFromGrid(GridIndex, PlateIndex);
}

bool UInventoryComponent::ServerRemovePlateToGrid_Validate(int32 PlateIndex)
{
	return PlateIndex >= 0 && PlateIndex < 8;
}

void UInventoryComponent::ServerRemovePlateToGrid_Implementation(int32 PlateIndex)
{
	RemovePlateToGrid(PlateIndex);
}
