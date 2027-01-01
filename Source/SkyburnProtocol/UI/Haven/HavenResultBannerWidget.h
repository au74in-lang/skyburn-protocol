// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HavenResultBannerWidget.generated.h"

class UTextBlock;
class UBorder;

UCLASS()
class SKYBURNPROTOCOL_API UHavenResultBannerWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	void ShowBanner(const FString& Title, const FString& Body);

protected:
	UPROPERTY() TObjectPtr<UBorder> Frame;
	UPROPERTY() TObjectPtr<UTextBlock> TitleLabel;
	UPROPERTY() TObjectPtr<UTextBlock> BodyLabel;
	float Remain = 0.f;
};
