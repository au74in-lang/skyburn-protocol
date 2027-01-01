// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UI/Haven/HavenPanelWidget.h"
#include "Core/SkyburnProtocolTypes.h"
#include "HavenCasinoGameWidget.generated.h"

class UHavenClickProxy;

UCLASS()
class SKYBURNPROTOCOL_API UHavenCasinoGameWidget : public UHavenPanelWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void SetupGame(ESkyburnProtocolCasinoGame Game);
	void SetStatus(const FText& Status);

protected:
	void Rebuild();
	void HandleAction(int32 Index);
	void RefreshWalletLine();

	UPROPERTY() TArray<TObjectPtr<UHavenClickProxy>> ActionProxies;
	ESkyburnProtocolCasinoGame CurrentGame = ESkyburnProtocolCasinoGame::Slots;
	int32 SelectedBet = 1000;
	FName PendingChoice = NAME_None;
};
