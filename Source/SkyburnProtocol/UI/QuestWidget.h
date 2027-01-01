// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "QuestWidget.generated.h"

class UTextBlock;
class ASkyburnProtocolPlayerController;

UCLASS()
class SKYBURNPROTOCOL_API UQuestWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void Setup(ASkyburnProtocolPlayerController* PC, FName NPCId);

	DECLARE_DELEGATE_OneParam(FQuestAction, FName);
	FQuestAction OnAccept;
	FQuestAction OnTurnIn;
	DECLARE_DELEGATE(FQuestClosed);
	FQuestClosed OnClosed;

protected:
	UFUNCTION() void Accept0();
	UFUNCTION() void Accept1();
	UFUNCTION() void Accept2();
	UFUNCTION() void Accept3();
	UFUNCTION() void Accept4();
	UFUNCTION() void Turn0();
	UFUNCTION() void Turn1();
	UFUNCTION() void Turn2();
	UFUNCTION() void Turn3();
	UFUNCTION() void Turn4();
	UFUNCTION() void Close();
	void BindQuestButtons();

	UPROPERTY() TObjectPtr<UTextBlock> Body;
	TArray<FName> VisibleQuests;
	FName CurrentNPC = TEXT("mira");
};
