// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "VaultHackWidget.generated.h"

class UProgressBar;
class UTextBlock;

/** Vault hack hold bar. Fill only, no percentage. */
UCLASS()
class SKYBURNPROTOCOL_API UVaultHackWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void SetProgress(float Progress, bool bVisible);

protected:
	UPROPERTY()
	TObjectPtr<UProgressBar> Bar;

	UPROPERTY()
	TObjectPtr<UTextBlock> Label;
};
