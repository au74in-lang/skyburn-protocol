// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HavenQuestTrackerWidget.generated.h"

class UTextBlock;
class UBorder;

UCLASS()
class SKYBURNPROTOCOL_API UHavenQuestTrackerWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void RefreshFromPlayer(APlayerController* PC);

protected:
	UPROPERTY() TObjectPtr<UBorder> Frame;
	UPROPERTY() TObjectPtr<UTextBlock> Label;
};
