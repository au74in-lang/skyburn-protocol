// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "RaidPresentationSubsystem.generated.h"

class URaidEventBannerWidget;
class UVaultHackWidget;
class UTravelTransitionWidget;
class APlayerController;
class ASkyburnProtocolGameState;

/** Client presentation for raid banners, vault hold bar, alarm countdown, and travel fade. */
UCLASS()
class SKYBURNPROTOCOL_API URaidPresentationSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	void ShowTravelTransition(const FText& Destination);

protected:
	void EnsureWidgets(APlayerController* PC);
	void BindGameState();
	APlayerController* GetLocalController() const;

	UFUNCTION()
	void HandleBanner(const FText& Message);

	UPROPERTY()
	TObjectPtr<URaidEventBannerWidget> BannerWidget;

	UPROPERTY()
	TObjectPtr<UVaultHackWidget> VaultWidget;

	UPROPERTY()
	TObjectPtr<UTravelTransitionWidget> TravelWidget;

	UPROPERTY()
	TWeakObjectPtr<ASkyburnProtocolGameState> BoundGameState;

	float BannerTime = 0.f;
	float TravelTime = 0.f;
};
