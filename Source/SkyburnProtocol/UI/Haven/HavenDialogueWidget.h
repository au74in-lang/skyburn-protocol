// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UI/Haven/HavenPanelWidget.h"
#include "Core/SkyburnProtocolTypes.h"
#include "HavenDialogueWidget.generated.h"

class UHavenClickProxy;
class AHavenStationActor;

UCLASS()
class SKYBURNPROTOCOL_API UHavenDialogueWidget : public UHavenPanelWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void SetupDealer(AHavenStationActor* Station, ESkyburnProtocolCasinoGame Game, const FString& DealerName);
	void SetupQuestGiver(AHavenStationActor* Station);

protected:
	void ShowNode(int32 Node);
	void RebuildChoices(const TArray<FString>& Choices);
	void HandleChoice(int32 Index);

	UPROPERTY() TArray<TObjectPtr<UHavenClickProxy>> ChoiceProxies;
	TWeakObjectPtr<AHavenStationActor> StationActor;
	ESkyburnProtocolCasinoGame Game = ESkyburnProtocolCasinoGame::Slots;
	FString Speaker;
	int32 CurrentNode = 0;
	bool bQuestGiver = false;
};
