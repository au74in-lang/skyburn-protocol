// Copyright Skyburn Protocol. All Rights Reserved.

#include "Haven/HavenChipBagComponent.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"

UHavenChipBagComponent::UHavenChipBagComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UHavenChipBagComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UHavenChipBagComponent, Stacks);
}

UHavenChipBagComponent* UHavenChipBagComponent::FindOrAdd(ASkyburnProtocolPlayerState* PlayerState)
{
	if (!PlayerState)
	{
		return nullptr;
	}
	if (UHavenChipBagComponent* Existing = PlayerState->FindComponentByClass<UHavenChipBagComponent>())
	{
		return Existing;
	}
	UHavenChipBagComponent* Created = NewObject<UHavenChipBagComponent>(PlayerState, TEXT("HavenChipBag"));
	Created->RegisterComponent();
	PlayerState->AddInstanceComponent(Created);
	return Created;
}

ASkyburnProtocolPlayerState* UHavenChipBagComponent::GetPS() const
{
	return Cast<ASkyburnProtocolPlayerState>(GetOwner());
}

FHavenChipStack* UHavenChipBagComponent::FindStack(int32 Denomination)
{
	return Stacks.FindByPredicate([Denomination](const FHavenChipStack& Stack) { return Stack.Denomination == Denomination; });
}

const FHavenChipStack* UHavenChipBagComponent::FindStack(int32 Denomination) const
{
	return Stacks.FindByPredicate([Denomination](const FHavenChipStack& Stack) { return Stack.Denomination == Denomination; });
}

int32 UHavenChipBagComponent::GetChipCount(int32 Denomination) const
{
	const FHavenChipStack* Stack = FindStack(Denomination);
	return Stack ? Stack->Count : 0;
}

int32 UHavenChipBagComponent::GetChipValue() const
{
	int32 Total = 0;
	for (const FHavenChipStack& Stack : Stacks)
	{
		Total += Stack.Denomination * Stack.Count;
	}
	return Total;
}

int32 UHavenChipBagComponent::GetUsedSlots() const
{
	int32 Used = 0;
	for (const FHavenChipStack& Stack : Stacks)
	{
		if (Stack.Count > 0)
		{
			++Used;
		}
	}
	return Used;
}

TArray<int32> UHavenChipBagComponent::GetOwnedDenominations() const
{
	TArray<int32> Owned;
	for (const FHavenChipStack& Stack : Stacks)
	{
		if (Stack.Count > 0)
		{
			Owned.Add(Stack.Denomination);
		}
	}
	Owned.Sort();
	return Owned;
}

bool UHavenChipBagComponent::BuyChips(int32 Denomination, int32 Count, FText& OutError)
{
	ASkyburnProtocolPlayerState* PS = GetPS();
	if (!PS || !PS->HasAuthority() || Count <= 0 || Denomination <= 0)
	{
		OutError = FText::FromString(TEXT("Exchange refused."));
		return false;
	}
	if (!FindStack(Denomination) && GetUsedSlots() >= MaxSlots)
	{
		OutError = FText::FromString(TEXT("Bag is full."));
		return false;
	}
	const int32 Cost = Denomination * Count;
	if (!PS->SpendCurrency(Cost))
	{
		OutError = FText::FromString(TEXT("Not enough scrip."));
		return false;
	}
	AddChip(Denomination, Count);
	OutError = FText::GetEmpty();
	return true;
}

bool UHavenChipBagComponent::CashChips(int32 Denomination, int32 Count, FText& OutError)
{
	ASkyburnProtocolPlayerState* PS = GetPS();
	FHavenChipStack* Stack = FindStack(Denomination);
	if (!PS || !PS->HasAuthority() || !Stack || Count <= 0 || Stack->Count < Count)
	{
		OutError = FText::FromString(TEXT("Not enough chips."));
		return false;
	}
	Stack->Count -= Count;
	PS->AddCurrency(Denomination * Count);
	SyncToPlayerInventory();
	OutError = FText::GetEmpty();
	return true;
}

bool UHavenChipBagComponent::SpendChip(int32 Denomination, FText& OutError)
{
	FHavenChipStack* Stack = FindStack(Denomination);
	if (!GetOwner() || !GetOwner()->HasAuthority() || !Stack || Stack->Count <= 0)
	{
		OutError = FText::FromString(TEXT("No chip of that value in the bag."));
		return false;
	}
	Stack->Count -= 1;
	SyncToPlayerInventory();
	OutError = FText::GetEmpty();
	return true;
}

bool UHavenChipBagComponent::SpendValue(int32 Amount, FText& OutError)
{
	if (GetChipValue() < Amount)
	{
		OutError = FText::FromString(TEXT("Not enough chips."));
		return false;
	}
	int32 Remaining = Amount;
	TArray<int32> Denoms = { 100000, 50000, 25000, 10000, 5000, 1000 };
	for (const int32 Denom : Denoms)
	{
		while (Remaining >= Denom && GetChipCount(Denom) > 0)
		{
			FText Ignore;
			SpendChip(Denom, Ignore);
			Remaining -= Denom;
		}
	}
	if (Remaining > 0)
	{
		// Make change from a larger chip if needed.
		for (const int32 Denom : Denoms)
		{
			if (Denom > Remaining && GetChipCount(Denom) > 0)
			{
				FText Ignore;
				SpendChip(Denom, Ignore);
				AddValueAsChips(Denom - Remaining);
				Remaining = 0;
				break;
			}
		}
	}
	if (Remaining > 0)
	{
		OutError = FText::FromString(TEXT("Cannot make that chip amount."));
		return false;
	}
	SyncToPlayerInventory();
	OutError = FText::GetEmpty();
	return true;
}

void UHavenChipBagComponent::AddChip(int32 Denomination, int32 Count)
{
	if (Denomination <= 0 || Count <= 0)
	{
		return;
	}
	if (FHavenChipStack* Stack = FindStack(Denomination))
	{
		Stack->Count += Count;
		SyncToPlayerInventory();
		return;
	}
	FHavenChipStack Stack;
	Stack.Denomination = Denomination;
	Stack.Count = Count;
	Stacks.Add(Stack);
	SyncToPlayerInventory();
}

void UHavenChipBagComponent::AddValueAsChips(int32 Amount)
{
	const int32 Denoms[] = { 100000, 50000, 25000, 10000, 5000, 1000 };
	int32 Remaining = Amount;
	for (const int32 Denom : Denoms)
	{
		const int32 Count = Remaining / Denom;
		if (Count > 0)
		{
			AddChip(Denom, Count);
			Remaining -= Count * Denom;
		}
	}
}

FLinearColor UHavenChipBagComponent::ColorForDenom(int32 Denomination)
{
	switch (Denomination)
	{
	case 1000: return FLinearColor(0.15f, 0.62f, 0.28f);
	case 5000: return FLinearColor(0.18f, 0.38f, 0.82f);
	case 10000: return FLinearColor(0.75f, 0.12f, 0.12f);
	case 25000: return FLinearColor(0.86f, 0.42f, 0.68f);
	case 50000: return FLinearColor(0.86f, 0.7f, 0.18f);
	case 100000: return FLinearColor(0.05f, 0.05f, 0.06f);
	default: return FLinearColor::White;
	}
}

FString UHavenChipBagComponent::NameForDenom(int32 Denomination)
{
	if (Denomination >= 1000)
	{
		return FString::Printf(TEXT("%dK"), Denomination / 1000);
	}
	return FString::FromInt(Denomination);
}

FName UHavenChipBagComponent::ItemIdForDenom(int32 Denomination)
{
	switch (Denomination)
	{
	case 1000: return FName(TEXT("chip-1k"));
	case 5000: return FName(TEXT("chip-5k"));
	case 10000: return FName(TEXT("chip-10k"));
	case 25000: return FName(TEXT("chip-25k"));
	case 50000: return FName(TEXT("chip-50k"));
	case 100000: return FName(TEXT("chip-100k"));
	default: return NAME_None;
	}
}

void UHavenChipBagComponent::SyncToPlayerInventory()
{
	ASkyburnProtocolPlayerState* PS = GetPS();
	if (!PS) { return; }
	UInventoryComponent* Inv = PS->GetInventory();
	if (!Inv) { return; }
	const int32 Denoms[] = { 1000, 5000, 10000, 25000, 50000, 100000 };
	for (const int32 Denom : Denoms)
	{
		const FName ItemId = ItemIdForDenom(Denom);
		if (ItemId.IsNone()) { continue; }
		const int32 Desired = GetChipCount(Denom);
		int32 Current = 0;
		for (const FSkyburnProtocolItemStack& S : Inv->GetBackpack())
		{
			if (S.ItemId == ItemId) { Current += S.Quantity; }
		}
		if (Current > Desired)
		{
			Inv->RemoveItem(ItemId, Current - Desired);
		}
		else if (Desired > Current)
		{
			FSkyburnProtocolItemStack AddStack;
			AddStack.ItemId = ItemId;
			AddStack.Quantity = Desired - Current;
			Inv->AddItem(AddStack);
		}
	}
}
