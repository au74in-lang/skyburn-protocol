// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DriftwakeShipTabletWidget.generated.h"

class UCanvasPanel;
class UTextBlock;
class UBorder;
class ADriftwakeShipPawn;

/** Ship tablet. Tab opens it and shows a cursor. */
UCLASS()
class DRIFTWAKE_API UDriftwakeShipTabletWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void RefreshFromShip(const ADriftwakeShipPawn* Ship);

protected:
	void BuildLayout();

	UPROPERTY() TObjectPtr<UCanvasPanel> RootCanvas;
	UPROPERTY() TObjectPtr<UBorder> Panel;
	UPROPERTY() TObjectPtr<UTextBlock> Body;
};
