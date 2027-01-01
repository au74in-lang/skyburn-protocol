// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/SkyburnProtocolTypes.h"
#include "CasinoWidget.generated.h"

class UTextBlock;
class UVerticalBox;
class ASkyburnProtocolPlayerController;

UCLASS()
class SKYBURNPROTOCOL_API UCasinoWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void Setup(ASkyburnProtocolPlayerController* PC, ESkyburnProtocolCasinoGame Game);
	void SetStatus(const FText& Status);

	DECLARE_DELEGATE_OneParam(FCasinoBet, int32);
	DECLARE_DELEGATE_OneParam(FCasinoChoice, FName);
	FCasinoBet OnBet;
	FCasinoChoice OnChoice;
	DECLARE_DELEGATE(FCasinoClosed);
	FCasinoClosed OnClosed;

protected:
	UFUNCTION() void BetSmall();
	UFUNCTION() void BetLarge();
	UFUNCTION() void ChoiceA();
	UFUNCTION() void ChoiceB();
	UFUNCTION() void ChoiceC();
	UFUNCTION() void Close();
	void RebuildChoices();

	UPROPERTY() TObjectPtr<UTextBlock> TitleLabel;
	UPROPERTY() TObjectPtr<UTextBlock> StatusLabel;
	UPROPERTY() TObjectPtr<UTextBlock> ChoiceALabel;
	UPROPERTY() TObjectPtr<UTextBlock> ChoiceBLabel;
	UPROPERTY() TObjectPtr<UTextBlock> ChoiceCLabel;
	ESkyburnProtocolCasinoGame CurrentGame = ESkyburnProtocolCasinoGame::Roulette;
};
