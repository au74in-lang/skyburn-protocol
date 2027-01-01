// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SkyburnProtocolShipTabletWidget.generated.h"

class UCanvasPanel;
class UTextBlock;
class UBorder;
class ASkyburnProtocolShipPawn;

/** Ship tablet. Tab opens it and shows a cursor. */
UCLASS()
class SKYBURNPROTOCOL_API USkyburnProtocolShipTabletWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void RefreshFromShip(const ASkyburnProtocolShipPawn* Ship);

protected:
	void BuildLayout();

	UPROPERTY() TObjectPtr<UCanvasPanel> RootCanvas;
	UPROPERTY() TObjectPtr<UBorder> Panel;
	UPROPERTY() TObjectPtr<UTextBlock> Body;
};
