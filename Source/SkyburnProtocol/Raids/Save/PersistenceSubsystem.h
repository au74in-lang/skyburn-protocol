// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Raids/Save/SkyburnProtocolSaveGame.h"
#include "PersistenceSubsystem.generated.h"

class APlayerController;
class ASkyburnProtocolPlayerState;
class USkyburnProtocolPersistenceBackend;
class UInventoryComponent;

/**
 * Server-side persistence for currency, homes, ships, and extracted items.
 * Uses a backend interface so SaveGame can be replaced later.
 */
UCLASS()
class SKYBURNPROTOCOL_API UPersistenceSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol|Save")
	void SetBackend(USkyburnProtocolPersistenceBackend* NewBackend);

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol|Save")
	void LoadAll();

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol|Save")
	void SaveAllFromWorld(UWorld* World);

	void ApplyLoadedState(APlayerController* Controller, bool bRaidEqualStart);
	void CapturePlayer(APlayerController* Controller, bool bBankCarriedItems);
	void BankCarriedItems(APlayerController* Controller);

	FString MakePlayerKey(const APlayerController* Controller) const;
	FSkyburnProtocolPlayerSave* FindOrAdd(const FString& PlayerKey);

protected:
	void EnsureBackend();
	void RestoreInventory(UInventoryComponent* Inventory, const TArray<FSkyburnProtocolSavedItem>& Items);
	TArray<FSkyburnProtocolSavedItem> DumpInventory(const UInventoryComponent* Inventory) const;

	UPROPERTY()
	TObjectPtr<USkyburnProtocolPersistenceBackend> Backend;

	UPROPERTY()
	TArray<FSkyburnProtocolPlayerSave> CachedPlayers;

	bool bLoaded = false;
};
