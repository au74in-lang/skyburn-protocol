// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Core/DriftwakeTypes.h"
#include "DriftwakePlayerController.generated.h"

class UDriftwakeInputConfig;
class UDriftwakeHUDWidget;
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
class ADriftwakeShipPawn;

UCLASS()
class DRIFTWAKE_API ADriftwakePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ADriftwakePlayerController();

	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void AcknowledgePossession(APawn* P) override;
	virtual void PlayerTick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void SetMenuCursorVisible(bool bVisible);

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void ToggleInventory();

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void TogglePlanetMap();

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void ShowStarMap();

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void HideStarMap();

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void ShowConfirmMenu(const FText& Title, const FText& Body);

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void HideConfirmMenu();

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void ShowRespawnMenu(float SecondsRemaining, bool bCanChooseHome);

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void HideRespawnMenu();

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void SetAtmosphereHoldProgress(float Progress, bool bVisible);

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void ShowHitmarker(bool bKill, bool bHeadshot = false);

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void ToggleDebugOverlay();

	void SetPendingHomesteadPlot(FName PlotId);

	void ShowCasinoMenu(EDriftwakeCasinoGame Game);
	void ShowCosmeticsMenu();
	void ShowQuestMenu(FName NPCId);
	void ShowHomeMenu();
	void TogglePauseMenu();

	UFUNCTION(Client, Reliable)
	void ClientShowConfirmMenu(const FText& Title, const FText& Body);

	UFUNCTION(Client, Reliable)
	void ClientShowCasinoMenu(EDriftwakeCasinoGame Game);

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
	void ServerChooseRespawn(EDriftwakeRespawnChoice Choice);

	UFUNCTION(Server, Reliable)
	void ServerTravelToPlanet(EDriftwakePlanet Planet);

	UFUNCTION(Server, Reliable)
	void ServerRequestAtmosphereExit();

	UFUNCTION(Server, Reliable)
	void ServerCasinoBet(EDriftwakeCasinoGame Game, int32 Amount, FName Choice);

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

	UDriftwakeInputConfig* GetInputConfig() const { return InputConfig; }

	bool IsAnyMenuOpen() const;

protected:
	void EnsureWidgets();
	void BindControllerInput();
	void ApplyOnFootMapping();
	void ApplyShipMapping();
	void RefreshCursorMode();

	void OnInventoryPressed();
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
	void OnHomeClosed();
	void OnHomeUpgrade();
	void OnHomeResearch(FName Tree);

	int32 DrawCard();
	int32 HandValue(const TArray<int32>& Cards) const;
	void ResolveBlackjack(bool bStand);

	UPROPERTY()
	TObjectPtr<UDriftwakeInputConfig> InputConfig;

	UPROPERTY()
	TObjectPtr<UDriftwakeHUDWidget> HUDWidget;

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
	bool bPlanetMapOpen = false;
	bool bStarMapOpen = false;
	bool bConfirmOpen = false;
	bool bRespawnOpen = false;
	bool bCasinoOpen = false;
	bool bCosmeticsOpen = false;
	bool bQuestOpen = false;
	bool bPauseOpen = false;
	bool bHomeOpen = false;
	FName PendingHomesteadPlotId = NAME_None;
	EDriftwakeCasinoGame PendingCasinoGame = EDriftwakeCasinoGame::Roulette;
	int32 PendingCasinoBet = 10;
	TArray<int32> BlackjackPlayer;
	TArray<int32> BlackjackDealer;
	bool bBlackjackLive = false;
};
