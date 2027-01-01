// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ConfirmMenuWidget.generated.h"

class UTextBlock;

UCLASS()
class SKYBURNPROTOCOL_API UConfirmMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void Setup(const FText& Title, const FText& InBody);

	DECLARE_DELEGATE(FConfirmClicked);
	FConfirmClicked OnConfirm;
	FConfirmClicked OnCancel;

protected:
	UFUNCTION() void HandleConfirm();
	UFUNCTION() void HandleCancel();

	UPROPERTY() TObjectPtr<UTextBlock> TitleLabel;
	UPROPERTY() TObjectPtr<UTextBlock> BodyLabel;
};
