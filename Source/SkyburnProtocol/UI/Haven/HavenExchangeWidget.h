// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UI/Haven/HavenPanelWidget.h"
#include "HavenExchangeWidget.generated.h"

class UHavenClickProxy;
class UTextBlock;

UCLASS()
class SKYBURNPROTOCOL_API UHavenExchangeWidget : public UHavenPanelWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void RefreshFromPlayer();

protected:
	void Rebuild();
	void HandleAction(int32 Index);

	UFUNCTION() void TabChips();
	UFUNCTION() void TabMoney();
	UFUNCTION() void ConfirmClicked();

	UPROPERTY() TArray<TObjectPtr<UHavenClickProxy>> ActionProxies;
	UPROPERTY() TObjectPtr<UTextBlock> BagLabel;
	UPROPERTY() TObjectPtr<UTextBlock> ScripLabel;
	bool bMoneyTab = false;
	int32 SelectedDenom = 1000;
	int32 SelectedCount = 1;
};
