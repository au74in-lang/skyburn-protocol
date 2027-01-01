// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/SkyburnProtocolTypes.h"
#include "SkyburnProtocolStarMapOverlayWidget.generated.h"

class UCanvasPanel;
class UTextBlock;
class UButton;
class ASkyburnProtocolStarMapActor;

/** Labels and land/back actions for the 3D star map. Selection is click-only. */
UCLASS()
class SKYBURNPROTOCOL_API USkyburnProtocolStarMapOverlayWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void BindStarMap(ASkyburnProtocolStarMapActor* InStarMap);
	void SetHoverName(const FText& Name);
	void ShowAvailability(ESkyburnProtocolPlanet Planet, const FText& Title, const FText& Availability);
	void ClearSelection();

protected:
	void BuildLayout();

	UFUNCTION() void OnLandClicked();
	UFUNCTION() void OnBackClicked();

	UPROPERTY() TObjectPtr<UCanvasPanel> RootCanvas;
	UPROPERTY() TObjectPtr<UTextBlock> TitleLabel;
	UPROPERTY() TObjectPtr<UTextBlock> HoverLabel;
	UPROPERTY() TObjectPtr<UTextBlock> DetailLabel;
	UPROPERTY() TObjectPtr<UButton> LandButton;
	UPROPERTY() TObjectPtr<UButton> BackButton;
	UPROPERTY() TWeakObjectPtr<ASkyburnProtocolStarMapActor> StarMap;
};
