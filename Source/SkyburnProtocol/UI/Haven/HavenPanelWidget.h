// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HavenPanelWidget.generated.h"

class UCanvasPanel;
class UBorder;
class UTextBlock;
class UVerticalBox;
class APlayerController;

UCLASS()
class SKYBURNPROTOCOL_API UHavenPanelWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	void SetOwnerController(APlayerController* PC) { OwnerPC = PC; }

	DECLARE_DELEGATE(FHavenPanelClosed);
	FHavenPanelClosed OnClosed;

protected:
	void BuildChrome(const FString& Title, const FVector2D& Size);
	UFUNCTION() void CloseClicked();

	UPROPERTY() TObjectPtr<UCanvasPanel> RootCanvas;
	UPROPERTY() TObjectPtr<UBorder> Panel;
	UPROPERTY() TObjectPtr<UTextBlock> TitleLabel;
	UPROPERTY() TObjectPtr<UTextBlock> BodyLabel;
	UPROPERTY() TObjectPtr<UVerticalBox> ContentBox;
	TWeakObjectPtr<APlayerController> OwnerPC;
};
