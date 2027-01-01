// Copyright Driftwake. All Rights Reserved.

#include "Raids/Save/PersistenceSubsystem.h"
#include "Raids/Save/DriftwakePersistenceBackend.h"
#include "Framework/DriftwakePlayerState.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Combat/DriftwakeAttributeSet.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Framework/DriftwakeGameState.h"

void UPersistenceSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	EnsureBackend();
	LoadAll();
}

void UPersistenceSubsystem::EnsureBackend()
{
	if (!Backend)
	{
		Backend = NewObject<UDriftwakeSaveGameBackend>(this, TEXT("SaveGameBackend"));
	}
}

void UPersistenceSubsystem::SetBackend(UDriftwakePersistenceBackend* NewBackend)
{
	if (NewBackend)
	{
		Backend = NewBackend;
		bLoaded = false;
		LoadAll();
	}
}

void UPersistenceSubsystem::LoadAll()
{
	EnsureBackend();
	CachedPlayers.Reset();
	if (Backend)
	{
		Backend->LoadPlayers(CachedPlayers);
	}
	bLoaded = true;
}

FString UPersistenceSubsystem::MakePlayerKey(const APlayerController* Controller) const
{
	if (!Controller)
	{
		return TEXT("local");
	}

	if (const APlayerState* PS = Controller->PlayerState)
	{
		const FUniqueNetIdRepl& NetId = PS->GetUniqueId();
		if (NetId.IsValid())
		{
			return NetId.ToString();
		}
		if (!PS->GetPlayerName().IsEmpty())
		{
			return PS->GetPlayerName();
		}
	}

	return FString::Printf(TEXT("local-%d"), Controller->GetLocalPlayer() ? 0 : Controller->GetUniqueID());
}

FDriftwakePlayerSave* UPersistenceSubsystem::FindOrAdd(const FString& PlayerKey)
{
	if (FDriftwakePlayerSave* Existing = CachedPlayers.FindByPredicate([&PlayerKey](const FDriftwakePlayerSave& Save)
	{
		return Save.PlayerKey == PlayerKey;
	}))
	{
		return Existing;
	}

	FDriftwakePlayerSave Fresh;
	Fresh.PlayerKey = PlayerKey;
	Fresh.OwnedShip = EDriftwakeShipId::LoanSkiff;
	CachedPlayers.Add(Fresh);
	return &CachedPlayers.Last();
}

TArray<FDriftwakeSavedItem> UPersistenceSubsystem::DumpInventory(const UInventoryComponent* Inventory) const
{
	TArray<FDriftwakeSavedItem> Out;
	if (!Inventory)
	{
		return Out;
	}

	for (const FDriftwakeItemStack& Stack : Inventory->GetBackpack())
	{
		if (Stack.IsValid())
		{
			Out.Add(FDriftwakeSavedItem::FromStack(Stack));
		}
	}
	return Out;
}

void UPersistenceSubsystem::RestoreInventory(UInventoryComponent* Inventory, const TArray<FDriftwakeSavedItem>& Items)
{
	if (!Inventory)
	{
		return;
	}

	Inventory->ClearAll();
	for (const FDriftwakeSavedItem& Item : Items)
	{
		Inventory->AddItem(Item.ToStack());
	}
}

void UPersistenceSubsystem::ApplyLoadedState(APlayerController* Controller, bool bRaidEqualStart)
{
	if (!Controller || !Controller->HasAuthority())
	{
		return;
	}

	if (!bLoaded)
	{
		LoadAll();
	}

	ADriftwakePlayerState* PS = Controller->GetPlayerState<ADriftwakePlayerState>();
	if (!PS)
	{
		return;
	}

	FDriftwakePlayerSave* Save = FindOrAdd(MakePlayerKey(Controller));
	const int32 CurrencyDelta = Save->Currency - PS->GetCurrency();
	if (CurrencyDelta != 0)
	{
		PS->AddCurrency(CurrencyDelta);
	}
	PS->SetHomeTier(Save->HomeTier);
	PS->SetHomePlotId(Save->HomePlotId);
	PS->ConsecutiveDeaths = Save->ConsecutiveDeaths;

	if (bRaidEqualStart)
	{
		PS->SetOwnedShip(EDriftwakeShipId::LoanSkiff);
		if (UInventoryComponent* Inv = PS->GetInventory())
		{
			Inv->ClearAll();
		}
		if (UDriftwakeAttributeSet* Attr = PS->GetAttributeSet())
		{
			Attr->ResetToSpawnDefaults();
		}
		return;
	}

	PS->SetOwnedShip(Save->OwnedShip);
	RestoreInventory(PS->GetInventory(), Save->BankedItems);
	if (UDriftwakeAttributeSet* Attr = PS->GetAttributeSet())
	{
		Attr->ResetToSpawnDefaults();
	}
}

void UPersistenceSubsystem::CapturePlayer(APlayerController* Controller, bool bBankCarriedItems)
{
	if (!Controller || !Controller->HasAuthority())
	{
		return;
	}

	ADriftwakePlayerState* PS = Controller->GetPlayerState<ADriftwakePlayerState>();
	if (!PS)
	{
		return;
	}

	FDriftwakePlayerSave* Save = FindOrAdd(MakePlayerKey(Controller));
	Save->Currency = PS->GetCurrency();
	Save->HomeTier = PS->GetHomeTier();
	Save->HomePlotId = PS->GetHomePlotId();
	Save->ConsecutiveDeaths = PS->ConsecutiveDeaths;

	const ADriftwakeGameState* GS = Controller->GetWorld() ? Controller->GetWorld()->GetGameState<ADriftwakeGameState>() : nullptr;
	const bool bOnRaid = GS && GS->GetCurrentPlanet() == EDriftwakePlanet::Ashwake;
	if (!bOnRaid)
	{
		Save->OwnedShip = PS->GetOwnedShip();
	}

	if (bBankCarriedItems)
	{
		Save->BankedItems = DumpInventory(PS->GetInventory());
	}
}

void UPersistenceSubsystem::BankCarriedItems(APlayerController* Controller)
{
	CapturePlayer(Controller, true);
	if (UWorld* World = Controller ? Controller->GetWorld() : nullptr)
	{
		SaveAllFromWorld(World);
	}
}

void UPersistenceSubsystem::SaveAllFromWorld(UWorld* World)
{
	if (!World || World->GetNetMode() == NM_Client)
	{
		return;
	}

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		if (APlayerController* PC = It->Get())
		{
			const ADriftwakeGameState* GS = World->GetGameState<ADriftwakeGameState>();
			const bool bOnRaid = GS && GS->GetCurrentPlanet() == EDriftwakePlanet::Ashwake;
			CapturePlayer(PC, !bOnRaid);
		}
	}

	EnsureBackend();
	if (Backend)
	{
		Backend->SavePlayers(CachedPlayers);
	}
}
