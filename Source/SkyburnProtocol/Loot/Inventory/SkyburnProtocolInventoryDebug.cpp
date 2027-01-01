// Copyright Skyburn Protocol. All Rights Reserved.

#include "Characters/SkyburnProtocolCharacter.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Loot/SkyburnProtocolLootLibrary.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	UInventoryComponent* DebugInventory(UWorld* World)
	{
		APawn* Pawn = World ? UGameplayStatics::GetPlayerPawn(World, 0) : nullptr;
		if (ASkyburnProtocolCharacter* Character = Cast<ASkyburnProtocolCharacter>(Pawn))
		{
			return Character->GetInventory();
		}
		return nullptr;
	}

	void GiveItem(UWorld* World, FName ItemId, int32 Quantity)
	{
		UInventoryComponent* Inv = DebugInventory(World);
		if (!Inv || ItemId.IsNone() || Quantity <= 0)
		{
			return;
		}
		if (!USkyburnProtocolLootLibrary::FindItemRow(Inv, ItemId))
		{
			UE_LOG(LogTemp, Warning, TEXT("SkyburnGiveItem unknown id %s"), *ItemId.ToString());
			return;
		}
		FSkyburnProtocolItemStack Stack;
		Stack.ItemId = ItemId;
		Stack.Quantity = Quantity;
		Inv->AddItem(Stack);
	}
}

static FAutoConsoleCommandWithWorldAndArgs GSkyburnGiveItemCommand(
	TEXT("SkyburnGiveItem"),
	TEXT("Give an inventory item. Usage: SkyburnGiveItem <itemId> [qty]"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() < 1)
		{
			return;
		}
		const int32 Qty = Args.Num() > 1 ? FMath::Clamp(FCString::Atoi(*Args[1]), 1, 999) : 1;
		GiveItem(World, FName(*Args[0]), Qty);
	}));

static FAutoConsoleCommandWithWorldAndArgs GSkyburnGiveBackpackCommand(
	TEXT("SkyburnGiveBackpack"),
	TEXT("Equip a backpack. Usage: SkyburnGiveBackpack <1-4>"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		if (UInventoryComponent* Inv = DebugInventory(World))
		{
			Inv->GrantBackpack(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 1);
		}
	}));

static FAutoConsoleCommandWithWorld GSkyburnGiveHelmetCommand(
	TEXT("SkyburnGiveHelmet"),
	TEXT("Equip a field helmet."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		if (UInventoryComponent* Inv = DebugInventory(World))
		{
			Inv->GrantHelmet();
		}
	}));

static FAutoConsoleCommandWithWorld GSkyburnGiveTestKitCommand(
	TEXT("SkyburnGiveTestKit"),
	TEXT("Give ammo, plates, chips, a pack, helmet, melee, gadget, and a rig for inventory UI tests."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		UInventoryComponent* Inv = DebugInventory(World);
		if (!Inv)
		{
			return;
		}
		Inv->GrantBackpack(2);
		Inv->GrantHelmet();
		Inv->GrantRig(2);
		Inv->GrantVest(2);
		GiveItem(World, TEXT("gun-1"), 1);
		GiveItem(World, TEXT("gun-2"), 1);
		GiveItem(World, TEXT("melee-1"), 1);
		GiveItem(World, TEXT("gadget-1"), 1);
		GiveItem(World, TEXT("ammo"), 10);
		GiveItem(World, TEXT("plate"), 5);
		GiveItem(World, TEXT("medkit"), 3);
		GiveItem(World, TEXT("chip-1k"), 8);
		GiveItem(World, TEXT("chip-5k"), 4);
		GiveItem(World, TEXT("chip-10k"), 3);
		GiveItem(World, TEXT("chip-25k"), 2);
		GiveItem(World, TEXT("chip-50k"), 2);
		GiveItem(World, TEXT("chip-100k"), 1);
		GiveItem(World, TEXT("scrap"), 12);
	}));
