// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UI/Haven/HavenPanelWidget.h"
#include "HavenRouletteHudWidget.generated.h"

class UHavenClickProxy;
class AHavenRouletteTableActor;

UCLASS()
class SKYBURNPROTOCOL_API UHavenRouletteHudWidget : public UHavenPanelWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void SetupTable(AHavenRouletteTableActor* Table);
	void RefreshFromTable();
	void SetTotalBet(int32 TotalBet);
	int32 GetSelectedChip() const { return SelectedChip; }

protected:
	void Rebuild();
	void HandleAction(int32 Index);

	UPROPERTY() TArray<TObjectPtr<UHavenClickProxy>> ActionProxies;
	TWeakObjectPtr<AHavenRouletteTableActor> TableActor;
	int32 SelectedChip = 1000;
};
