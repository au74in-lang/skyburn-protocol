// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UI/Haven/HavenPanelWidget.h"
#include "HavenMarketBrowseWidget.generated.h"

UCLASS()
class SKYBURNPROTOCOL_API UHavenMarketBrowseWidget : public UHavenPanelWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void SetupStall(const FString& StallName);

protected:
	UFUNCTION() void OpenStore();
};
