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
	void SetWaypointMarker(bool bVisible, float RelativeYawDegrees, float DistanceMeters, bool bClamped);

	static float HeadingFromYaw(float CameraYawDegrees);

protected:
	void BuildLayout();
	float HudScale() const;

	UPROPERTY() TObjectPtr<UCanvasPanel> RootCanvas;
	UPROPERTY() TObjectPtr<UCanvasPanel> TapeCanvas;
	UPROPERTY() TObjectPtr<UBorder> CenterNotch;
	UPROPERTY() TObjectPtr<UTextBlock> HeadingLabel;
	UPROPERTY() TObjectPtr<UTextBlock> WaypointMark;
	UPROPERTY() TObjectPtr<UTextBlock> WaypointDistance;
	UPROPERTY() TArray<TObjectPtr<UWidget>> TapeMarks;

	float TapeWidth = 600.f;
	float DegreesVisible = 180.f;
};
