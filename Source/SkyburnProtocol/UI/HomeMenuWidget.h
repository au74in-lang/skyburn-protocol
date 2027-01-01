// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HomeMenuWidget.generated.h"

class UTextBlock;
class ASkyburnProtocolPlayerController;

UCLASS()
class SKYBURNPROTOCOL_API UHomeMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void RefreshFromController(ASkyburnProtocolPlayerController* PC);

	DECLARE_DELEGATE(FHomeClosed);
	FHomeClosed OnClosed;
	DECLARE_DELEGATE(FHomeUpgrade);
	FHomeUpgrade OnUpgrade;
	DECLARE_DELEGATE_OneParam(FResearchPicked, FName);
	FResearchPicked OnResearch;

protected:
	UFUNCTION() void Close();
	UFUNCTION() void Upgrade();
	UFUNCTION() void Guns();
	UFUNCTION() void Armor();
	UFUNCTION() void ShipGuns();
	UFUNCTION() void Shields();
	UFUNCTION() void Engines();
	UFUNCTION() void Cargo();
	UFUNCTION() void Defenses();
	UFUNCTION() void Business();

	UPROPERTY() TObjectPtr<UTextBlock> Body;
};
