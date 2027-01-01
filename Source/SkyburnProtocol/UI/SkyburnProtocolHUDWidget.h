// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SkyburnProtocolHUDWidget.generated.h"

class UCanvasPanel;
class UProgressBar;
class UTextBlock;
class UBorder;
class UHorizontalBox;
class USkyburnProtocolCompassWidget;
class APawn;

/** HUD: slim vitals bottom-left, hotbar right, circular minimap top-right, compass top-center. */
UCLASS()
class SKYBURNPROTOCOL_API USkyburnProtocolHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	void RefreshFromPawn(APawn* Pawn);
	void FlashHitmarker(bool bKill, bool bHeadshot = false);
	void SetBanner(const FText& Message);
	void ToggleDebugOverlay();
	void SetDebugOverlayVisible(bool bVisible);

protected:
	void BuildLayout();
	float HudScale() const;
	void ApplyMinimapShape(float MapSize);
	void BuildMinimapFace(float FaceSize);
	UProgressBar* MakeBar(const FName& Name, const FLinearColor& Fill);
	UTextBlock* MakeLabel(const FName& Name, const FString& Text, int32 Size);
	void BindBanner();

	UFUNCTION()
	void HandleBanner(const FText& Message);

	UPROPERTY() TObjectPtr<UCanvasPanel> RootCanvas;
	UPROPERTY() TObjectPtr<UProgressBar> HealthBar;
	UPROPERTY() TArray<TObjectPtr<UProgressBar>> ShieldBars;
	UPROPERTY() TObjectPtr<UBorder> Minimap;
	UPROPERTY() TObjectPtr<UBorder> MinimapRim;
	UPROPERTY() TObjectPtr<UCanvasPanel> MinimapFace;
	UPROPERTY() TObjectPtr<UTextBlock> MinimapPlayer;
	UPROPERTY() TObjectPtr<UTextBlock> MinimapLabel;
	UPROPERTY(EditAnywhere, Category = "HUD")
	bool bCircularMinimap = true;
	UPROPERTY() TObjectPtr<USkyburnProtocolCompassWidget> Compass;
	UPROPERTY() TObjectPtr<UHorizontalBox> HotbarBox;
	UPROPERTY() TArray<TObjectPtr<UTextBlock>> HotbarSlots;
	UPROPERTY() TObjectPtr<UTextBlock> BannerLabel;
	UPROPERTY() TObjectPtr<UTextBlock> HitmarkerLabel;
	UPROPERTY() TObjectPtr<UTextBlock> PromptLabel;
	UPROPERTY() TObjectPtr<UTextBlock> AmmoLabel;
	UPROPERTY() TObjectPtr<UTextBlock> DebugLabel;

	float HitmarkerTime = 0.f;
	float BannerTime = 0.f;
	bool bDebugOverlayVisible = false;
	float DebugSmoothedDelta = 0.016f;
	bool bBannerBound = false;
};
