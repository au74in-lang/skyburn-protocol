// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UI/Haven/HavenPanelWidget.h"
#include "HavenQuestTerminalWidget.generated.h"

class UHavenClickProxy;

UCLASS()
class SKYBURNPROTOCOL_API UHavenQuestTerminalWidget : public UHavenPanelWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void RefreshFromPlayer();
	void SetRelayLine(const FString& Line);

protected:
	void Rebuild();
	void HandleAction(int32 Index);

	UFUNCTION() void AcceptClicked();
	UFUNCTION() void TrackClicked();
	UFUNCTION() void AbandonClicked();

	UPROPERTY() TArray<TObjectPtr<UHavenClickProxy>> QuestProxies;
	TArray<FName> VisibleIds;
	int32 SelectedIndex = 0;
};
