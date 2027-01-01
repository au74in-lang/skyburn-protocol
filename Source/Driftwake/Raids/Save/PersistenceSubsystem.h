// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Raids/Save/DriftwakeSaveGame.h"
#include "PersistenceSubsystem.generated.h"

class APlayerController;
class ADriftwakePlayerState;
class UDriftwakePersistenceBackend;
class UInventoryComponent;

/**
 * Server-side persistence for currency, homes, ships, and extracted items.
 * Uses a backend interface so SaveGame can be replaced later.
 */
UCLASS()
class DRIFTWAKE_API UPersistenceSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintCallable, Category = "Driftwake|Save")
	void SetBackend(UDriftwakePersistenceBackend* NewBackend);

	UFUNCTION(BlueprintCallable, Category = "Driftwake|Save")
	void LoadAll();

	UFUNCTION(BlueprintCallable, Category = "Driftwake|Save")
	void SaveAllFromWorld(UWorld* World);

	void ApplyLoadedState(APlayerController* Controller, bool bRaidEqualStart);
	void CapturePlayer(APlayerController* Controller, bool bBankCarriedItems);
	void BankCarriedItems(APlayerController* Controller);

	FString MakePlayerKey(const APlayerController* Controller) const;
	FDriftwakePlayerSave* FindOrAdd(const FString& PlayerKey);

protected:
	void EnsureBackend();
	void RestoreInventory(UInventoryComponent* Inventory, const TArray<FDriftwakeSavedItem>& Items);
	TArray<FDriftwakeSavedItem> DumpInventory(const UInventoryComponent* Inventory) const;

	UPROPERTY()
	TObjectPtr<UDriftwakePersistenceBackend> Backend;

	UPROPERTY()
	TArray<FDriftwakePlayerSave> CachedPlayers;

	bool bLoaded = false;
};
