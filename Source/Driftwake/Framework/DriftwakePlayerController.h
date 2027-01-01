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
	void ShowHitmarker(bool bKill);

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void ToggleDebugOverlay();

	void SetPendingHomesteadPlot(FName PlotId);

	UFUNCTION(Server, Reliable)
	void ServerConfirmHomesteadPlot(FName PlotId);

	UFUNCTION(Server, Reliable)
	void ServerChooseRespawn(EDriftwakeRespawnChoice Choice);

	UFUNCTION(Server, Reliable)
	void ServerTravelToPlanet(EDriftwakePlanet Planet);

	UFUNCTION(Server, Reliable)
	void ServerRequestAtmosphereExit();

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
	void OnConfirmMenuAccepted();
	void OnConfirmMenuCancelled();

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

	bool bInventoryOpen = false;
	bool bPlanetMapOpen = false;
	bool bStarMapOpen = false;
	bool bConfirmOpen = false;
	bool bRespawnOpen = false;
	FName PendingHomesteadPlotId = NAME_None;
};
