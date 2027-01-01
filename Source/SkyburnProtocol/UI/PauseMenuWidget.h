// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PauseMenuWidget.generated.h"

class UTextBlock;
class ASkyburnProtocolPlayerController;

UCLASS()
class SKYBURNPROTOCOL_API UPauseMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void RefreshFromController(ASkyburnProtocolPlayerController* PC);

	DECLARE_DELEGATE(FPauseClosed);
	FPauseClosed OnClosed;
	DECLARE_DELEGATE_OneParam(FFOVChanged, float);
	FFOVChanged OnFOV;
	DECLARE_DELEGATE(FHeadBobCycled);
	FHeadBobCycled OnHeadBob;
	DECLARE_DELEGATE(FCameraPresetToggled);
	FCameraPresetToggled OnCameraPreset;

protected:
	UFUNCTION() void Close();
	UFUNCTION() void FOVDown();
	UFUNCTION() void FOVUp();
	UFUNCTION() void CycleBob();
	UFUNCTION() void TogglePreset();

	UPROPERTY() TObjectPtr<UTextBlock> Body;
};
