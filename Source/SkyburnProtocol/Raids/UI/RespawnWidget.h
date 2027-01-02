// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RespawnWidget.generated.h"

class UTextBlock;
class UButton;
class UBorder;

UCLASS()
class SKYBURNPROTOCOL_API URespawnWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	void Setup(float SecondsRemaining, bool bCanChooseHome);
	void SetOverlayOpacity(float Opacity);
	void ShowRespawning();

	UFUNCTION(BlueprintPure, Category = "Respawn")
	float GetOverlayOpacity() const { return OverlayOpacity; }

protected:
	UFUNCTION() void OnHaven();
	UFUNCTION() void OnHome();

	UPROPERTY() TObjectPtr<UBorder> Background;
	UPROPERTY() TObjectPtr<UTextBlock> Label;
	UPROPERTY() TObjectPtr<UButton> HavenButton;
	UPROPERTY() TObjectPtr<UButton> HomeButton;
	float OverlayOpacity = 0.f;
};
