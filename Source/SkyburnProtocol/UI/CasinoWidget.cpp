// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/CasinoWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Combat/SkyburnProtocolWeaponCatalog.h"
#include "Framework/SkyburnProtocolPlayerController.h"

void UCasinoWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("CasinoRoot"));
	WidgetTree->RootWidget = Root;
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("CasinoPanel"));
	Panel->SetBrushColor(FLinearColor(0.05f, 0.04f, 0.07f, 0.94f));

	TitleLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("CasinoTitle"));
	StatusLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("CasinoStatus"));
	StatusLabel->SetText(FText::FromString(TEXT("Scrip only. Pick a bet.")));

	auto MakeButton = [this](const FName& Name, const FString& Label, FName Func) -> UButton*
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), *FString::Printf(TEXT("%sText"), *Name.ToString()));
		Text->SetText(FText::FromString(Label));
		Button->AddChild(Text);
		if (Func == TEXT("BetSmall")) Button->OnClicked.AddDynamic(this, &UCasinoWidget::BetSmall);
		else if (Func == TEXT("BetLarge")) Button->OnClicked.AddDynamic(this, &UCasinoWidget::BetLarge);
		else if (Func == TEXT("ChoiceA")) Button->OnClicked.AddDynamic(this, &UCasinoWidget::ChoiceA);
		else if (Func == TEXT("ChoiceB")) Button->OnClicked.AddDynamic(this, &UCasinoWidget::ChoiceB);
		else if (Func == TEXT("ChoiceC")) Button->OnClicked.AddDynamic(this, &UCasinoWidget::ChoiceC);
		else Button->OnClicked.AddDynamic(this, &UCasinoWidget::Close);
		return Button;
	};

	UButton* Small = MakeButton(TEXT("BetSmall"), TEXT("Bet 10"), TEXT("BetSmall"));
	UButton* Large = MakeButton(TEXT("BetLarge"), TEXT("Bet 25"), TEXT("BetLarge"));
	UButton* A = MakeButton(TEXT("ChoiceA"), TEXT("A"), TEXT("ChoiceA"));
	UButton* B = MakeButton(TEXT("ChoiceB"), TEXT("B"), TEXT("ChoiceB"));
	UButton* C = MakeButton(TEXT("ChoiceC"), TEXT("C"), TEXT("ChoiceC"));
	UButton* CloseBtn = MakeButton(TEXT("CasinoClose"), TEXT("Leave table"), TEXT("Close"));
	ChoiceALabel = Cast<UTextBlock>(A->GetChildAt(0));
	ChoiceBLabel = Cast<UTextBlock>(B->GetChildAt(0));
	ChoiceCLabel = Cast<UTextBlock>(C->GetChildAt(0));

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

	Place(Panel, FVector2D(0.f, 0.f), FVector2D(560.f, 420.f));
	Place(TitleLabel, FVector2D(0.f, -170.f), FVector2D(500.f, 32.f));
	Place(StatusLabel, FVector2D(0.f, -120.f), FVector2D(500.f, 80.f));
	Place(Small, FVector2D(-120.f, -40.f), FVector2D(160.f, 36.f));
	Place(Large, FVector2D(120.f, -40.f), FVector2D(160.f, 36.f));
	Place(A, FVector2D(-160.f, 20.f), FVector2D(140.f, 36.f));
	Place(B, FVector2D(0.f, 20.f), FVector2D(140.f, 36.f));
	Place(C, FVector2D(160.f, 20.f), FVector2D(140.f, 36.f));
	Place(CloseBtn, FVector2D(0.f, 160.f), FVector2D(180.f, 36.f));
}

void UCasinoWidget::Setup(ASkyburnProtocolPlayerController* PC, ESkyburnProtocolCasinoGame Game)
{
	(void)PC;
	CurrentGame = Game;
	RebuildChoices();
}

void UCasinoWidget::RebuildChoices()
{
	FString Title = TEXT("Neon Wake");
	FString A = TEXT("Red");
	FString B = TEXT("Black");
	FString C = TEXT("Green");
	switch (CurrentGame)
	{
	case ESkyburnProtocolCasinoGame::Slots:
		Title = TEXT("Slots");
		A = TEXT("Spin"); B = TEXT(""); C = TEXT("");
		break;
	case ESkyburnProtocolCasinoGame::Blackjack:
		Title = TEXT("Blackjack");
		A = TEXT("Deal"); B = TEXT("Hit"); C = TEXT("Stand");
		break;
	case ESkyburnProtocolCasinoGame::Dice:
		Title = TEXT("Drift dice");
		A = TEXT("Low"); B = TEXT("High"); C = TEXT("Seven");
		break;
	default:
		Title = TEXT("Roulette");
		break;
	}
	if (TitleLabel) TitleLabel->SetText(FText::FromString(Title));
	if (ChoiceALabel) ChoiceALabel->SetText(FText::FromString(A));
	if (ChoiceBLabel) ChoiceBLabel->SetText(FText::FromString(B));
	if (ChoiceCLabel) ChoiceCLabel->SetText(FText::FromString(C));
}

void UCasinoWidget::SetStatus(const FText& Status)
{
	if (StatusLabel) StatusLabel->SetText(Status);
}

void UCasinoWidget::BetSmall() { OnBet.ExecuteIfBound(10); }
void UCasinoWidget::BetLarge() { OnBet.ExecuteIfBound(25); }
void UCasinoWidget::ChoiceA()
{
	FName Choice = TEXT("red");
	if (CurrentGame == ESkyburnProtocolCasinoGame::Slots) Choice = TEXT("spin");
	else if (CurrentGame == ESkyburnProtocolCasinoGame::Blackjack) Choice = TEXT("deal");
	else if (CurrentGame == ESkyburnProtocolCasinoGame::Dice) Choice = TEXT("low");
	OnChoice.ExecuteIfBound(Choice);
}
void UCasinoWidget::ChoiceB()
{
	FName Choice = TEXT("black");
	if (CurrentGame == ESkyburnProtocolCasinoGame::Blackjack) Choice = TEXT("hit");
	else if (CurrentGame == ESkyburnProtocolCasinoGame::Dice) Choice = TEXT("high");
	OnChoice.ExecuteIfBound(Choice);
}
void UCasinoWidget::ChoiceC()
{
	FName Choice = TEXT("green");
	if (CurrentGame == ESkyburnProtocolCasinoGame::Blackjack) Choice = TEXT("stand");
	else if (CurrentGame == ESkyburnProtocolCasinoGame::Dice) Choice = TEXT("seven");
	OnChoice.ExecuteIfBound(Choice);
}
void UCasinoWidget::Close() { OnClosed.ExecuteIfBound(); }
