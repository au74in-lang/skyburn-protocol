// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TravelTransitionWidget.generated.h"

class UTextBlock;
class UBorder;

/** Full-screen loading beat between star map selection and the destination planet. */
UCLASS()
class SKYBURNPROTOCOL_API UTravelTransitionWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void Setup(const FText& Destination);
};
