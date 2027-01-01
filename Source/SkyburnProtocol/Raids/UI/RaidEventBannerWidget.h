// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RaidEventBannerWidget.generated.h"

class UTextBlock;

/** Top-center raid banner. No percentages. */
UCLASS()
class SKYBURNPROTOCOL_API URaidEventBannerWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void SetBanner(const FText& Message);
	void SetCountdown(const FText& Message, bool bVisible);

protected:
	UPROPERTY()
	TObjectPtr<UTextBlock> BannerLabel;

	UPROPERTY()
	TObjectPtr<UTextBlock> CountdownLabel;
};
