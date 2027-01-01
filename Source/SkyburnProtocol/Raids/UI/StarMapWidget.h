// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/SkyburnProtocolTypes.h"
#include "StarMapWidget.generated.h"

class UCanvasPanel;
class UButton;
class UTextBlock;
class UBorder;

/** Destiny-style star map. Planets rotate. Selection happens on click, never hover. */
UCLASS()
class SKYBURNPROTOCOL_API UStarMapWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	void ResetView();

protected:
	void BuildLayout();
	void ShowPlanetDetail(ESkyburnProtocolPlanet Planet);
	void TravelToSelected();

	UFUNCTION() void OnHavenClicked();
	UFUNCTION() void OnHomesteadClicked();
	UFUNCTION() void OnAshwakeClicked();
	UFUNCTION() void OnConfirmTravel();
	UFUNCTION() void OnBack();

	UPROPERTY() TObjectPtr<UCanvasPanel> RootCanvas;
	UPROPERTY() TObjectPtr<UButton> HavenButton;
	UPROPERTY() TObjectPtr<UButton> HomesteadButton;
	UPROPERTY() TObjectPtr<UButton> AshwakeButton;
	UPROPERTY() TObjectPtr<UButton> TravelButton;
	UPROPERTY() TObjectPtr<UButton> BackButton;
	UPROPERTY() TObjectPtr<UTextBlock> TitleLabel;
	UPROPERTY() TObjectPtr<UTextBlock> DetailLabel;
	UPROPERTY() TObjectPtr<UBorder> HavenOrb;
	UPROPERTY() TObjectPtr<UBorder> HomesteadOrb;
	UPROPERTY() TObjectPtr<UBorder> AshwakeOrb;

	float OrbitTime = 0.f;
	bool bZoomed = false;
	ESkyburnProtocolPlanet SelectedPlanet = ESkyburnProtocolPlanet::Haven;
};
