// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InventoryWidget.generated.h"

class UTextBlock;
class APlayerController;

UCLASS()
class SKYBURNPROTOCOL_API UInventoryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void RefreshFromController(APlayerController* PC);

protected:
	UPROPERTY()
	TObjectPtr<UTextBlock> Body;
};
