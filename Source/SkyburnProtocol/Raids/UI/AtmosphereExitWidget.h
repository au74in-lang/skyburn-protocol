// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "AtmosphereExitWidget.generated.h"

class UProgressBar;
class UTextBlock;

UCLASS()
class SKYBURNPROTOCOL_API UAtmosphereExitWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void SetProgress(float Progress);

protected:
	UPROPERTY() TObjectPtr<UProgressBar> Bar;
	UPROPERTY() TObjectPtr<UTextBlock> Label;
};
