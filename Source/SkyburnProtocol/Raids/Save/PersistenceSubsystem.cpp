// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/Save/PersistenceSubsystem.h"
#include "Raids/Save/SkyburnProtocolPersistenceBackend.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Combat/SkyburnProtocolAttributeSet.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Framework/SkyburnProtocolGameState.h"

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
		Backend = NewObject<USkyburnProtocolSaveGameBackend>(this, TEXT("SaveGameBackend"));
	}
}

void UPersistenceSubsystem::SetBackend(USkyburnProtocolPersistenceBackend* NewBackend)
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

FSkyburnProtocolPlayerSave* UPersistenceSubsystem::FindOrAdd(const FString& PlayerKey)
{
	if (FSkyburnProtocolPlayerSave* Existing = CachedPlayers.FindByPredicate([&PlayerKey](const FSkyburnProtocolPlayerSave& Save)
	{
		return Save.PlayerKey == PlayerKey;
	}))
	{
		return Existing;
	}

	FSkyburnProtocolPlayerSave Fresh;
	Fresh.PlayerKey = PlayerKey;
	Fresh.OwnedShip = ESkyburnProtocolShipId::LoanSkiff;
	CachedPlayers.Add(Fresh);
	return &CachedPlayers.Last();
}

TArray<FSkyburnProtocolSavedItem> UPersistenceSubsystem::DumpInventory(const UInventoryComponent* Inventory) const
{
	TArray<FSkyburnProtocolSavedItem> Out;
	if (!Inventory)
	{
		return Out;
	}

	for (const FSkyburnProtocolItemStack& Stack : Inventory->GetBackpack())
	{
		if (Stack.IsValid())
		{
			Out.Add(FSkyburnProtocolSavedItem::FromStack(Stack));
		}
	}
	return Out;
}

void UPersistenceSubsystem::RestoreInventory(UInventoryComponent* Inventory, const TArray<FSkyburnProtocolSavedItem>& Items)
{
	if (!Inventory)
	{
		return;
	}

	Inventory->ClearAll();
	for (const FSkyburnProtocolSavedItem& Item : Items)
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

	ASkyburnProtocolPlayerState* PS = Controller->GetPlayerState<ASkyburnProtocolPlayerState>();
	if (!PS)
	{
		return;
	}

	FSkyburnProtocolPlayerSave* Save = FindOrAdd(MakePlayerKey(Controller));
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
		PS->SetOwnedShip(ESkyburnProtocolShipId::LoanSkiff);
		if (UInventoryComponent* Inv = PS->GetInventory())
		{
			Inv->ClearAll();
		}
		if (USkyburnProtocolAttributeSet* Attr = PS->GetAttributeSet())
		{
			Attr->ResetToSpawnDefaults();
		}
		return;
	}

	PS->SetOwnedShip(Save->OwnedShip);
	RestoreInventory(PS->GetInventory(), Save->BankedItems);
	if (USkyburnProtocolAttributeSet* Attr = PS->GetAttributeSet())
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

	ASkyburnProtocolPlayerState* PS = Controller->GetPlayerState<ASkyburnProtocolPlayerState>();
	if (!PS)
	{
		return;
	}

	FSkyburnProtocolPlayerSave* Save = FindOrAdd(MakePlayerKey(Controller));
	Save->Currency = PS->GetCurrency();
	Save->HomeTier = PS->GetHomeTier();
	Save->HomePlotId = PS->GetHomePlotId();
	Save->ConsecutiveDeaths = PS->ConsecutiveDeaths;

	const ASkyburnProtocolGameState* GS = Controller->GetWorld() ? Controller->GetWorld()->GetGameState<ASkyburnProtocolGameState>() : nullptr;
	const bool bOnRaid = GS && GS->GetCurrentPlanet() == ESkyburnProtocolPlanet::Ashwake;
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
			const ASkyburnProtocolGameState* GS = World->GetGameState<ASkyburnProtocolGameState>();
			const bool bOnRaid = GS && GS->GetCurrentPlanet() == ESkyburnProtocolPlanet::Ashwake;
			CapturePlayer(PC, !bOnRaid);
		}
	}

	EnsureBackend();
	if (Backend)
	{
		Backend->SavePlayers(CachedPlayers);
	}
}
