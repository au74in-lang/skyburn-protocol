// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UI/Haven/HavenPanelWidget.h"
#include "HavenSlotsWidget.generated.h"

class UHavenClickProxy;
class UTextBlock;

UCLASS()
class SKYBURNPROTOCOL_API UHavenSlotsWidget : public UHavenPanelWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void SetupMachine();
	void ShowResult(int32 ReelA, int32 ReelB, int32 ReelC, int32 Paid, const FString& Message);
	void SetMachineStatus(const FString& Message);

protected:
	void RebuildBets();
	void HandleAction(int32 Index);
	void RefreshReels(int32 ReelA, int32 ReelB, int32 ReelC);
	FString SymbolName(int32 Symbol) const;

	UFUNCTION() void SpinClicked();

	UPROPERTY() TArray<TObjectPtr<UHavenClickProxy>> BetProxies;
	UPROPERTY() TArray<TObjectPtr<UTextBlock>> ReelLabels;
	UPROPERTY() TObjectPtr<UTextBlock> PaylineLabel;
	int32 SelectedBet = 1000;
};
