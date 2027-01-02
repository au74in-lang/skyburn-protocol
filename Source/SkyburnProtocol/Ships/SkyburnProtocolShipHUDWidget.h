// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SkyburnProtocolShipHUDWidget.generated.h"

class UCanvasPanel;
class UProgressBar;
class UTextBlock;
class USkyburnProtocolCompassWidget;
class ASkyburnProtocolShipPawn;

/** In-cockpit ship HUD. Hold bars show no numbers or percentages. */
UCLASS()
class SKYBURNPROTOCOL_API USkyburnProtocolShipHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void RefreshFromShip(const ASkyburnProtocolShipPawn* Ship);

protected:
	void BuildLayout();
	UProgressBar* MakeBar(const FName& Name, const FLinearColor& Fill);
	UTextBlock* MakeLabel(const FName& Name, const FString& Text, int32 Size);

	UPROPERTY() TObjectPtr<UCanvasPanel> RootCanvas;
	UPROPERTY() TObjectPtr<UProgressBar> HullBar;
	UPROPERTY() TObjectPtr<UProgressBar> BoostBar;
	UPROPERTY() TObjectPtr<UProgressBar> ShieldBar;
	UPROPERTY() TObjectPtr<UProgressBar> StartupBar;
	UPROPERTY() TObjectPtr<UProgressBar> ExitBar;
	UPROPERTY() TObjectPtr<UTextBlock> ShipLabel;
	UPROPERTY() TObjectPtr<UTextBlock> PromptLabel;
	UPROPERTY() TObjectPtr<UTextBlock> StartupLabel;
	UPROPERTY() TObjectPtr<UTextBlock> ExitLabel;
	UPROPERTY() TObjectPtr<USkyburnProtocolCompassWidget> Compass;
};
