// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Core/SkyburnProtocolTypes.h"
#include "SkyburnProtocolGameInstance.generated.h"

class USkyburnProtocolDataCatalog;
class UStarMapSubsystem;

UCLASS(Config = Game)
class SKYBURNPROTOCOL_API USkyburnProtocolGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	USkyburnProtocolDataCatalog* GetCatalog();

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Skyburn Protocol")
	int32 StartingCurrency = 0;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Skyburn Protocol")
	float LootBagDespawnSeconds = 330.f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Skyburn Protocol")
	float RespawnBaseSeconds = 15.f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Skyburn Protocol")
	float RespawnSecondsPerDeath = 10.f;

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Skyburn Protocol")
	float RespawnResetIdleSeconds = 300.f;

	/** Mouse look scale. 1.0 is the old raw look; 0.35 is the default after the sensitivity pass. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Skyburn Protocol")
	float MouseSensitivity = 0.15f;

	/** Saved camera options. Head bob defaults Off; FOV defaults to 103. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Skyburn Protocol")
	int32 SavedHeadBob = 0;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Skyburn Protocol")
	float SavedCameraFOV = 90.f;

	UPROPERTY(Config)
	bool bShooterCameraFOV90Applied = false;

	/** Set once the saved FOV has been moved to the 110 default. */
	UPROPERTY(Config)
	bool bCameraFOV110Applied = false;

	/** On-foot camera preset: 1 = close low chase cam (default), 0 = classic framing. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Skyburn Protocol")
	int32 SavedCameraPreset = 1;

	/** Auto world events (bank heist etc.) and their pop-up banners. Off for now. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Skyburn Protocol")
	bool bAutoWorldEventsEnabled = false;

	UPROPERTY(Config, EditAnywhere, BlueprintReadWrite, Category = "Skyburn Protocol")
	bool bEventBannersEnabled = false;

	/** Dev-only: show the pause-menu Camera preset and Head bob buttons. Released game: players cannot change framing, only FOV. Default off in shipping. */
	UPROPERTY(Config, EditAnywhere, Category = "Skyburn Protocol")
	bool bShowDevCameraOptions = UE_BUILD_SHIPPING ? false : true;

	/** Carries the opaque death overlay across a respawn level change. */
	bool bDeathOverlayTravel = false;

protected:
	UPROPERTY()
	TObjectPtr<USkyburnProtocolDataCatalog> Catalog;
};
