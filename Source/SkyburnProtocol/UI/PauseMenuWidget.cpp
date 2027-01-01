// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/PauseMenuWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Characters/SkyburnProtocolCharacter.h"
#include "Framework/SkyburnProtocolGameInstance.h"

void UPauseMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("PauseRoot"));
	WidgetTree->RootWidget = Root;
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PausePanel"));
	Panel->SetBrushColor(FLinearColor(0.04f, 0.04f, 0.05f, 0.94f));
	Body = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("PauseBody"));

	auto Make = [this](const FName& Name, const FString& Label) -> UButton*
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Text->SetText(FText::FromString(Label));
		Button->AddChild(Text);
		return Button;
	};

	UButton* Down = Make(TEXT("FOVDown"), TEXT("FOV -"));
	Down->OnClicked.AddDynamic(this, &UPauseMenuWidget::FOVDown);
	UButton* Up = Make(TEXT("FOVUp"), TEXT("FOV +"));
	Up->OnClicked.AddDynamic(this, &UPauseMenuWidget::FOVUp);
	UButton* Bob = Make(TEXT("Bob"), TEXT("Head bob"));
	Bob->OnClicked.AddDynamic(this, &UPauseMenuWidget::CycleBob);
	UButton* CamBtn = Make(TEXT("PauseCamera"), TEXT("Camera"));
	CamBtn->OnClicked.AddDynamic(this, &UPauseMenuWidget::TogglePreset);
	UButton* CloseBtn = Make(TEXT("PauseClose"), TEXT("Resume"));
	CloseBtn->OnClicked.AddDynamic(this, &UPauseMenuWidget::Close);

	auto Place = [Root](UWidget* Widget, const FVector2D& Pos, const FVector2D& Size)
	{
		if (UCanvasPanelSlot* NewSlot = Root->AddChildToCanvas(Widget))
		{
			NewSlot->SetAnchors(FAnchors(0.5f, 0.5f));
			NewSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			NewSlot->SetPosition(Pos);
			NewSlot->SetSize(Size);
		}
	};

	Place(Panel, FVector2D::ZeroVector, FVector2D(480.f, 380.f));
	Place(Body, FVector2D(0.f, -80.f), FVector2D(420.f, 80.f));
	Place(Down, FVector2D(-120.f, 10.f), FVector2D(140.f, 36.f));
	Place(Up, FVector2D(120.f, 10.f), FVector2D(140.f, 36.f));
	Place(Bob, FVector2D(0.f, 60.f), FVector2D(160.f, 36.f));
		const USkyburnProtocolGameInstance* DevGI = Cast<USkyburnProtocolGameInstance>(GetGameInstance());
		if (!DevGI || !DevGI->bShowDevCameraOptions)
		{
			Bob->SetVisibility(ESlateVisibility::Collapsed);
			CamBtn->SetVisibility(ESlateVisibility::Collapsed);
		}
	Place(CamBtn, FVector2D(0.f, 110.f), FVector2D(220.f, 36.f));
	Place(CloseBtn, FVector2D(0.f, 160.f), FVector2D(160.f, 36.f));
}

void UPauseMenuWidget::RefreshFromController(ASkyburnProtocolPlayerController* PC)
{
	if (!Body)
	{
		return;
	}
	float FOV = 103.f;
	FString Bob = TEXT("Low");
	if (PC)
	{
		if (ASkyburnProtocolCharacter* Char = Cast<ASkyburnProtocolCharacter>(PC->GetPawn()))
		{
			FOV = Char->GetCameraFOV();
			switch (Char->GetHeadBob())
			{
			case ESkyburnProtocolHeadBob::None: Bob = TEXT("None"); break;
			case ESkyburnProtocolHeadBob::Full: Bob = TEXT("Full"); break;
			default: Bob = TEXT("Low"); break;
			}
		}
	}
	const TCHAR* Preset = (PC && Cast<ASkyburnProtocolCharacter>(PC->GetPawn()) && Cast<ASkyburnProtocolCharacter>(PC->GetPawn())->GetCameraPreset() == 0) ? TEXT("Classic") : TEXT("Close");
	Body->SetText(FText::FromString(FString::Printf(TEXT("Paused\nFOV %.0f   Head bob %s\nCamera %s"), FOV, *Bob, Preset)));
}

void UPauseMenuWidget::Close() { OnClosed.ExecuteIfBound(); }
void UPauseMenuWidget::FOVDown() { OnFOV.ExecuteIfBound(-5.f); }
void UPauseMenuWidget::FOVUp() { OnFOV.ExecuteIfBound(5.f); }
void UPauseMenuWidget::CycleBob() { OnHeadBob.ExecuteIfBound(); }
void UPauseMenuWidget::TogglePreset() { OnCameraPreset.ExecuteIfBound(); }
