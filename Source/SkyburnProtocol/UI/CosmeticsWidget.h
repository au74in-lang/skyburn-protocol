// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CosmeticsWidget.generated.h"

class UTextBlock;
class ASkyburnProtocolPlayerController;

UCLASS()
class SKYBURNPROTOCOL_API UCosmeticsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void RefreshFromController(ASkyburnProtocolPlayerController* PC);

	DECLARE_DELEGATE_OneParam(FCosmeticPicked, FName);
	FCosmeticPicked OnPicked;
	DECLARE_DELEGATE(FCosmeticsClosed);
	FCosmeticsClosed OnClosed;

protected:
	UFUNCTION() void PickMale();
	UFUNCTION() void PickFemale();
	UFUNCTION() void PickStock();
	UFUNCTION() void PickDusk();
	UFUNCTION() void PickSlate();
	UFUNCTION() void PickEmber();
	UFUNCTION() void PickBloom();
	UFUNCTION() void PickNight();
	UFUNCTION() void PickScarf();
	UFUNCTION() void PickVisor();
	UFUNCTION() void Close();

	UPROPERTY() TObjectPtr<UTextBlock> Body;
};
