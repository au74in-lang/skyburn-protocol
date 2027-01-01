// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PlanetMapWidget.generated.h"

class UTextBlock;
class APlayerController;

/** District / hex map. Only viewable while on that planet. */
UCLASS()
class SKYBURNPROTOCOL_API UPlanetMapWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void RefreshForCurrentPlanet(APlayerController* PC);

protected:
	UPROPERTY()
	TObjectPtr<UTextBlock> Body;
};
