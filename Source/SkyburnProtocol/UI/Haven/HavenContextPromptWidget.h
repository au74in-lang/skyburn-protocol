// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HavenContextPromptWidget.generated.h"

class UTextBlock;
class UBorder;

UCLASS()
class SKYBURNPROTOCOL_API UHavenContextPromptWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void SetPrompt(const FText& Action);
	void SetRawPrompt(const FText& Text);
	void SetVerticalCasinoPrompt();
	void SetPromptAlpha(float Alpha);

protected:
	UPROPERTY() TObjectPtr<UBorder> Frame;
	UPROPERTY() TObjectPtr<UTextBlock> Label;
};
