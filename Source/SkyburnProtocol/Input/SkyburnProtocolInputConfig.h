// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "SkyburnProtocolInputConfig.generated.h"

class UInputAction;
class UInputMappingContext;

/** Loads generated input assets, or builds them at runtime if they are missing. */
UCLASS()
class SKYBURNPROTOCOL_API USkyburnProtocolInputConfig : public UObject
{
	GENERATED_BODY()

public:
	void EnsureReady(UObject* Outer);

	UPROPERTY() TObjectPtr<UInputMappingContext> OnFootContext;
	UPROPERTY() TObjectPtr<UInputMappingContext> ShipContext;
	UPROPERTY() TObjectPtr<UInputMappingContext> MenuContext;

	UPROPERTY() TObjectPtr<UInputAction> Move;
	UPROPERTY() TObjectPtr<UInputAction> Look;
	UPROPERTY() TObjectPtr<UInputAction> Jump;
	UPROPERTY() TObjectPtr<UInputAction> Sprint;
	UPROPERTY() TObjectPtr<UInputAction> Crouch;
	UPROPERTY() TObjectPtr<UInputAction> ADS;
	UPROPERTY() TObjectPtr<UInputAction> TogglePerspective;
	UPROPERTY() TObjectPtr<UInputAction> SwapShoulder;
	UPROPERTY() TObjectPtr<UInputAction> Interact;
	UPROPERTY() TObjectPtr<UInputAction> Inventory;
	UPROPERTY() TObjectPtr<UInputAction> Map;
	UPROPERTY() TObjectPtr<UInputAction> Fire;
	UPROPERTY() TObjectPtr<UInputAction> Reload;
	UPROPERTY() TObjectPtr<UInputAction> HotbarScroll;
	UPROPERTY() TObjectPtr<UInputAction> Pause;
	UPROPERTY() TObjectPtr<UInputAction> Hotbar1;
	UPROPERTY() TObjectPtr<UInputAction> Hotbar2;
	UPROPERTY() TObjectPtr<UInputAction> Hotbar3;
	UPROPERTY() TObjectPtr<UInputAction> Hotbar4;
	UPROPERTY() TObjectPtr<UInputAction> Hotbar5;
	UPROPERTY() TObjectPtr<UInputAction> Hotbar6;
	UPROPERTY() TObjectPtr<UInputAction> ShipMove;
	UPROPERTY() TObjectPtr<UInputAction> ShipLook;
	UPROPERTY() TObjectPtr<UInputAction> ShipLift;
	UPROPERTY() TObjectPtr<UInputAction> ShipBoost;
	UPROPERTY() TObjectPtr<UInputAction> ShipFire;
	UPROPERTY() TObjectPtr<UInputAction> ShipExitHold;
	UPROPERTY() TObjectPtr<UInputAction> ShipBail;
	UPROPERTY() TObjectPtr<UInputAction> AtmosphereExitHold;
	UPROPERTY() TObjectPtr<UInputAction> DebugOverlay;
	UPROPERTY() TObjectPtr<UInputAction> UsePlate;
	UPROPERTY() TObjectPtr<UInputAction> Ping;

private:
	UInputAction* LoadOrCreateAction(UObject* Outer, const TCHAR* AssetPath, const TCHAR* Name, uint8 ValueType);
	UInputMappingContext* LoadOrCreateContext(UObject* Outer, const TCHAR* AssetPath, const TCHAR* Name);
	void BuildDefaultMappings();
	bool bReady = false;
};
