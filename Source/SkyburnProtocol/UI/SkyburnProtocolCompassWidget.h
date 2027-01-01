// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SkyburnProtocolCompassWidget.generated.h"

class UCanvasPanel;
class UTextBlock;
class UBorder;

/** Horizontal heading tape. North is world +Y, matching the planet layouts. */
UCLASS()
class SKYBURNPROTOCOL_API USkyburnProtocolCompassWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void SetHeadingYaw(float CameraYawDegrees);

	static float HeadingFromYaw(float CameraYawDegrees);

protected:
	void BuildLayout();
	float HudScale() const;

	UPROPERTY() TObjectPtr<UCanvasPanel> RootCanvas;
	UPROPERTY() TObjectPtr<UCanvasPanel> TapeCanvas;
	UPROPERTY() TObjectPtr<UBorder> CenterNotch;
	UPROPERTY() TObjectPtr<UTextBlock> HeadingLabel;
	UPROPERTY() TArray<TObjectPtr<UWidget>> TapeMarks;

	float TapeWidth = 600.f;
	float DegreesVisible = 180.f;
};
