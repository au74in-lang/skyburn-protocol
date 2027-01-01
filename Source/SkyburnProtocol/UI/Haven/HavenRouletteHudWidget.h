// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UI/Haven/HavenPanelWidget.h"
#include "HavenRouletteHudWidget.generated.h"

class UHavenClickProxy;
class AHavenRouletteTableActor;
class UTextBlock;
class UBorder;

UCLASS()
class SKYBURNPROTOCOL_API UHavenRouletteHudWidget : public UHavenPanelWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	void SetupTable(AHavenRouletteTableActor* Table);
	void RefreshFromTable();
	void SetTotalBet(int32 TotalBet);
	int32 GetSelectedChip() const { return SelectedChip; }

protected:
	void Rebuild();
	void HandleAction(int32 Index);

	UPROPERTY() TArray<TObjectPtr<UHavenClickProxy>> ActionProxies;
	UPROPERTY() TObjectPtr<UTextBlock> PhaseBannerLabel;
	UPROPERTY() TObjectPtr<UTextBlock> WinnersBannerLabel;
	UPROPERTY() TObjectPtr<UBorder> WinnersBannerBox;
	TArray<FName> SpotActions;
	TWeakObjectPtr<AHavenRouletteTableActor> TableActor;
	int32 SelectedChip = 1000;
	int32 CachedTotalBet = 0;
	float RefreshAccum = 0.f;
};
