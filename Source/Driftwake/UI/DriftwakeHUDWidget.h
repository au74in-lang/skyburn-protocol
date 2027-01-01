// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DriftwakeHUDWidget.generated.h"

class UCanvasPanel;
class UProgressBar;
class UTextBlock;
class UBorder;
class APawn;

/** Rob Run-style HUD: vitals bottom-left with no numbers, hotbar right, minimap top-left, banners top-center. */
UCLASS()
class DRIFTWAKE_API UDriftwakeHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	void RefreshFromPawn(APawn* Pawn);
	void FlashHitmarker(bool bKill);
	void SetBanner(const FText& Message);
	void ToggleDebugOverlay();
	void SetDebugOverlayVisible(bool bVisible);

protected:
	void BuildLayout();
	UProgressBar* MakeBar(const FName& Name, const FLinearColor& Fill);
	UTextBlock* MakeLabel(const FName& Name, const FString& Text, int32 Size);

	UPROPERTY() TObjectPtr<UCanvasPanel> RootCanvas;
	UPROPERTY() TObjectPtr<UProgressBar> HealthBar;
	UPROPERTY() TObjectPtr<UProgressBar> ShieldBar;
	UPROPERTY() TObjectPtr<UBorder> Minimap;
	UPROPERTY() TObjectPtr<UTextBlock> HotbarLabel;
	UPROPERTY() TObjectPtr<UTextBlock> BannerLabel;
	UPROPERTY() TObjectPtr<UTextBlock> HitmarkerLabel;
	UPROPERTY() TObjectPtr<UTextBlock> PromptLabel;
	UPROPERTY() TObjectPtr<UTextBlock> DebugLabel;

	float HitmarkerTime = 0.f;
	float BannerTime = 0.f;
	bool bDebugOverlayVisible = false;
	float DebugSmoothedDelta = 0.016f;
};
