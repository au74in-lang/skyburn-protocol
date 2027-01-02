// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Core/SkyburnProtocolTypes.h"
#include "Loot/SkyburnProtocolLootTypes.h"
#include "UI/InventorySlotWidget.h"
#include "SkyburnProtocolPlayerController.generated.h"

class USkyburnProtocolInputConfig;
class USkyburnProtocolHUDWidget;
class UStarMapWidget;
class UInventoryWidget;
class UPlanetMapWidget;
class UConfirmMenuWidget;
class UAtmosphereExitWidget;
class URespawnWidget;
class UCasinoWidget;
class UCosmeticsWidget;
class UQuestWidget;
class UPauseMenuWidget;
class UHomeMenuWidget;
class ASkyburnProtocolShipPawn;
class ALootContainer;
class UInventoryComponent;

UCLASS()
class SKYBURNPROTOCOL_API ASkyburnProtocolPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ASkyburnProtocolPlayerController();

	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void AcknowledgePossession(APawn* P) override;
	virtual void PlayerTick(float DeltaTime) override;

	float GetMouseSensitivity() const;
	void AdjustMouseSensitivity(float Step);

	void PlaceOrTogglePing(const FVector& WorldLocation);
	void SetWaypoint(const FVector& WorldLocation, const FString& Name, FName PoiId);
	void ClearWaypoint();
	void TogglePoiWaypoint(const FVector& WorldLocation, const FString& Name, FName PoiId);
	bool HasWorldPing() const { return bHasWorldPing; }
	FVector GetWorldPing() const { return WorldPing; }
	FString GetWaypointName() const { return WaypointName; }
	FName GetWaypointPoiId() const { return WaypointPoiId; }
	FString ConsumeWaypointToast();
	bool IsPlanetMapOpen() const { return bPlanetMapOpen; }

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	void SetMenuCursorVisible(bool bVisible);

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	void ToggleInventory();

	void OpenInventory();
	void CloseInventory();
	void OpenLootInventory(ALootContainer* Container);
	void OpenStashInventory();
	bool IsInventoryOpen() const { return bInventoryOpen; }
	bool ShouldShowInventoryLeftColumn() const;
	FText GetInventoryLeftTitle() const;
	ALootContainer* GetActiveLootContainer() const { return ActiveLootContainer.Get(); }
	const TArray<FSkyburnProtocolItemStack>& GetRevealedLoot() const { return RevealedLoot; }
	UInventoryComponent* GetOpenContainerInventory() const;

	void RequestInventoryDrop(ESkyburnProtocolInvColumn FromColumn, int32 FromIndex, ESkyburnProtocolEquipSlot FromEquip, ESkyburnProtocolInvColumn ToColumn, int32 ToIndex, ESkyburnProtocolEquipSlot ToEquip);
	void RequestInventoryQuickTransfer(ESkyburnProtocolInvColumn Column, int32 Index, ESkyburnProtocolEquipSlot EquipSlot);
	void RequestInventoryTakeAll();
	void RequestInventoryQuickTransferAll();

	void TogglePlanetMap(const TCHAR* Source);

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	void ShowStarMap();

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	void HideStarMap();

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	void ShowConfirmMenu(const FText& Title, const FText& Body);

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	void HideConfirmMenu();

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	void ShowRespawnMenu(float SecondsRemaining, bool bCanChooseHome);

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	void HideRespawnMenu();

	void PrepareDeathOverlay();
	void DeathRespawnTravel();

	UFUNCTION(BlueprintPure, Category = "Skyburn Protocol")
	int32 GetDeathOverlayState() const { return DeathOverlayState; }

	UFUNCTION(BlueprintPure, Category = "Skyburn Protocol")
	URespawnWidget* GetRespawnWidget() const { return RespawnWidget; }

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	void SetAtmosphereHoldProgress(float Progress, bool bVisible);

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	void ShowHitmarker(bool bKill, bool bHeadshot = false);

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	void ToggleDebugOverlay();

	void SetPendingHomesteadPlot(FName PlotId);

	void ShowCasinoMenu(ESkyburnProtocolCasinoGame Game);
	void ShowCosmeticsMenu();
	void ShowQuestMenu(FName NPCId);
	void ShowHomeMenu();
	void TogglePauseMenu();
	void ClosePanelsAndShowPause();
	bool IsPauseOpen() const { return bPauseOpen; }

	UFUNCTION(Exec) void SkyburnGiveVest(int32 Tier);
	UFUNCTION(Exec) void SkyburnGiveRig(int32 Slots);
	UFUNCTION(Exec) void SkyburnGivePlates(int32 Count);

	UFUNCTION(Client, Reliable)
	void ClientShowConfirmMenu(const FText& Title, const FText& Body);

	UFUNCTION(Client, Reliable)
	void ClientShowCasinoMenu(ESkyburnProtocolCasinoGame Game);

	UFUNCTION(Client, Reliable)
	void ClientShowQuestMenu(FName NPCId);

	UFUNCTION(Client, Reliable)
	void ClientShowCosmeticsMenu();

	UFUNCTION(Client, Reliable)
	void ClientShowHomeMenu();

	UFUNCTION(Client, Reliable)
	void ClientCasinoStatus(const FText& Status);

	UFUNCTION(Server, Reliable)
	void ServerConfirmHomesteadPlot(FName PlotId);

	UFUNCTION(Server, Reliable)
	void ServerChooseRespawn(ESkyburnProtocolRespawnChoice Choice);

	UFUNCTION(Server, Reliable)
	void ServerTravelToPlanet(ESkyburnProtocolPlanet Planet);

	UFUNCTION(Server, Reliable)
	void ServerRequestAtmosphereExit();

	UFUNCTION(Server, Reliable)
	void ServerCasinoBet(ESkyburnProtocolCasinoGame Game, int32 Amount, FName Choice);

	UFUNCTION(Server, Reliable)
	void ServerBuyCosmetic(FName CosmeticId);

	UFUNCTION(Server, Reliable)
	void ServerAcceptQuest(FName QuestId);

	UFUNCTION(Server, Reliable)
	void ServerTurnInQuest(FName QuestId);

	UFUNCTION(Server, Reliable)
	void ServerUpgradeHome();

	UFUNCTION(Server, Reliable)
	void ServerBuyResearch(FName Tree);

	UFUNCTION(Server, Reliable)
	void ServerInventoryDrop(ESkyburnProtocolInvColumn FromColumn, int32 FromIndex, ESkyburnProtocolEquipSlot FromEquip, ESkyburnProtocolInvColumn ToColumn, int32 ToIndex, ESkyburnProtocolEquipSlot ToEquip);

	UFUNCTION(Server, Reliable)
	void ServerInventoryQuickTransfer(ESkyburnProtocolInvColumn Column, int32 Index, ESkyburnProtocolEquipSlot EquipSlot);

	UFUNCTION(Server, Reliable)
	void ServerInventoryTakeAll();

	UFUNCTION(Server, Reliable)
	void ServerInventoryQuickTransferAll();

	UFUNCTION(Client, Reliable)
	void ClientOpenLootInventory(ALootContainer* Container, const TArray<FSkyburnProtocolItemStack>& Contents);

	UFUNCTION(Client, Reliable)
	void ClientRefreshLootInventory(const TArray<FSkyburnProtocolItemStack>& Contents);

	UFUNCTION(Client, Reliable)
	void ClientOpenStashInventory();

	USkyburnProtocolInputConfig* GetInputConfig() const { return InputConfig; }

	bool IsAnyMenuOpen() const;

protected:
	void EnsureWidgets();
	void BindControllerInput();
	void DecreaseMouseSensitivity();
	void IncreaseMouseSensitivity();
	void ApplyOnFootMapping();
	void ApplyShipMapping();
	void RefreshCursorMode();

	void OnInventoryPressed();
	void CloseOtherMenusForInventory();
	void RefreshLootFromContainer();
	UInventoryComponent* GetPlayerInventory() const;
	bool CanReachActor(const AActor* Actor) const;
	void OnMapPressed();
	void OnHotbarPressed(int32 Index);
	void OnDebugOverlayPressed();
	void OnPausePressed();
	void OnConfirmMenuAccepted();
	void OnConfirmMenuCancelled();
	void OnCasinoBet(int32 Amount);
	void OnCasinoChoice(FName Choice);
	void OnCasinoClosed();
	void OnCosmeticPicked(FName CosmeticId);
	void OnCosmeticsClosed();
	void OnQuestAccept(FName QuestId);
	void OnQuestTurnIn(FName QuestId);
	void OnQuestClosed();
	void OnPauseClosed();
	void OnPauseFOV(float Delta);
	void OnPauseHeadBob();
	void OnPauseCameraPreset();
	void OnHomeClosed();
	void OnHomeUpgrade();
	void OnHomeResearch(FName Tree);

	int32 DrawCard();
	int32 HandValue(const TArray<int32>& Cards) const;
	void ResolveBlackjack(bool bStand);

	UPROPERTY()
	TObjectPtr<USkyburnProtocolInputConfig> InputConfig;

	UPROPERTY()
	TObjectPtr<USkyburnProtocolHUDWidget> HUDWidget;

	UPROPERTY()
	TObjectPtr<UStarMapWidget> StarMapWidget;

	UPROPERTY()
	TObjectPtr<UInventoryWidget> InventoryWidget;

	UPROPERTY()
	TObjectPtr<UPlanetMapWidget> PlanetMapWidget;

	UPROPERTY()
	TObjectPtr<UConfirmMenuWidget> ConfirmMenuWidget;

	UPROPERTY()
	TObjectPtr<UAtmosphereExitWidget> AtmosphereWidget;

	UPROPERTY()
	TObjectPtr<URespawnWidget> RespawnWidget;

	UPROPERTY()
	TObjectPtr<UCasinoWidget> CasinoWidget;

	UPROPERTY()
	TObjectPtr<UCosmeticsWidget> CosmeticsWidget;

	UPROPERTY()
	TObjectPtr<UQuestWidget> QuestWidget;

	UPROPERTY()
	TObjectPtr<UPauseMenuWidget> PauseMenuWidget;

	UPROPERTY()
	TObjectPtr<UHomeMenuWidget> HomeMenuWidget;

	bool bInventoryOpen = false;
	bool bStashColumnOpen = false;
	TWeakObjectPtr<ALootContainer> ActiveLootContainer;
	TArray<FSkyburnProtocolItemStack> RevealedLoot;
	bool bPlanetMapOpen = false;
	bool bHasWorldPing = false;
	FVector WorldPing = FVector::ZeroVector;
	FString WaypointName;
	FName WaypointPoiId = NAME_None;
	FString WaypointToast;
	bool bStarMapOpen = false;
	bool bConfirmOpen = false;
	bool bRespawnOpen = false;

	// 0 = hidden, 1 = dead, 2 = waiting for new pawn, 3 = traveling, 4 = fading out
	int32 DeathOverlayState = 0;
	float DeathOverlayOpacity = 0.f;
	int32 DeathRespawnFrames = 0;
	TWeakObjectPtr<APawn> DeathPreviousPawn;
	TWeakObjectPtr<APawn> DeathRespawnPawn;
	void UpdateDeathOverlay(float DeltaTime);
	bool bCasinoOpen = false;
	bool bCosmeticsOpen = false;
	bool bQuestOpen = false;
	bool bPauseOpen = false;
	bool bHomeOpen = false;
	FName PendingHomesteadPlotId = NAME_None;
	ESkyburnProtocolCasinoGame PendingCasinoGame = ESkyburnProtocolCasinoGame::Roulette;
	int32 PendingCasinoBet = 10;
	TArray<int32> BlackjackPlayer;
	TArray<int32> BlackjackDealer;
	bool bBlackjackLive = false;
};
