// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/QuestWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Framework/SkyburnProtocolPlayerState.h"

void UQuestWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("QuestRoot"));
	WidgetTree->RootWidget = Root;
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("QuestPanel"));
	Panel->SetBrushColor(FLinearColor(0.05f, 0.05f, 0.06f, 0.94f));
	Body = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("QuestBody"));

	auto Make = [this](const FName& Name, const FString& Label) -> UButton*
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Text->SetText(FText::FromString(Label));
		Button->AddChild(Text);
		return Button;
	};

	UButton* A0 = Make(TEXT("QA0"), TEXT("Accept 1")); A0->OnClicked.AddDynamic(this, &UQuestWidget::Accept0);
	UButton* A1 = Make(TEXT("QA1"), TEXT("Accept 2")); A1->OnClicked.AddDynamic(this, &UQuestWidget::Accept1);
	UButton* A2 = Make(TEXT("QA2"), TEXT("Accept 3")); A2->OnClicked.AddDynamic(this, &UQuestWidget::Accept2);
	UButton* A3 = Make(TEXT("QA3"), TEXT("Accept 4")); A3->OnClicked.AddDynamic(this, &UQuestWidget::Accept3);
	UButton* A4 = Make(TEXT("QA4"), TEXT("Accept 5")); A4->OnClicked.AddDynamic(this, &UQuestWidget::Accept4);
	UButton* T0 = Make(TEXT("QT0"), TEXT("Turn in 1")); T0->OnClicked.AddDynamic(this, &UQuestWidget::Turn0);
	UButton* T1 = Make(TEXT("QT1"), TEXT("Turn in 2")); T1->OnClicked.AddDynamic(this, &UQuestWidget::Turn1);
	UButton* T2 = Make(TEXT("QT2"), TEXT("Turn in 3")); T2->OnClicked.AddDynamic(this, &UQuestWidget::Turn2);
	UButton* T3 = Make(TEXT("QT3"), TEXT("Turn in 4")); T3->OnClicked.AddDynamic(this, &UQuestWidget::Turn3);
	UButton* T4 = Make(TEXT("QT4"), TEXT("Turn in 5")); T4->OnClicked.AddDynamic(this, &UQuestWidget::Turn4);
	UButton* CloseBtn = Make(TEXT("QClose"), TEXT("Close")); CloseBtn->OnClicked.AddDynamic(this, &UQuestWidget::Close);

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

	Place(Panel, FVector2D::ZeroVector, FVector2D(640.f, 480.f));
	Place(Body, FVector2D(0.f, -80.f), FVector2D(580.f, 240.f));
	Place(A0, FVector2D(-200.f, 70.f), FVector2D(110.f, 28.f));
	Place(A1, FVector2D(-70.f, 70.f), FVector2D(110.f, 28.f));
	Place(A2, FVector2D(60.f, 70.f), FVector2D(110.f, 28.f));
	Place(A3, FVector2D(190.f, 70.f), FVector2D(110.f, 28.f));
	Place(A4, FVector2D(-200.f, 104.f), FVector2D(110.f, 28.f));
	Place(T0, FVector2D(-70.f, 104.f), FVector2D(110.f, 28.f));
	Place(T1, FVector2D(60.f, 104.f), FVector2D(110.f, 28.f));
	Place(T2, FVector2D(190.f, 104.f), FVector2D(110.f, 28.f));
	Place(T3, FVector2D(-70.f, 138.f), FVector2D(110.f, 28.f));
	Place(T4, FVector2D(60.f, 138.f), FVector2D(110.f, 28.f));
	Place(CloseBtn, FVector2D(0.f, 190.f), FVector2D(160.f, 36.f));
}

void UQuestWidget::Setup(ASkyburnProtocolPlayerController* PC, FName NPCId)
{
	CurrentNPC = NPCId;
	VisibleQuests.Reset();
	if (NPCId == TEXT("orrin"))
	{
		VisibleQuests = { TEXT("relic"), TEXT("homestead"), TEXT("ship") };
	}
	else
	{
		VisibleQuests = { TEXT("arm-up"), TEXT("wafers"), TEXT("raiders"), TEXT("plates"), TEXT("plot") };
	}

	FString Text = (NPCId == TEXT("orrin")) ? TEXT("Orrin Bell\n") : TEXT("Mira Quill\n");
	if (PC)
	{
		if (ASkyburnProtocolPlayerState* PS = PC->GetPlayerState<ASkyburnProtocolPlayerState>())
		{
			for (const FName& Id : VisibleQuests)
			{
				Text += (Id == TEXT("raiders")) ? TEXT("Skyburns") : Id.ToString();
				for (const FSkyburnProtocolQuestState& Q : PS->GetQuests())
				{
					if (Q.QuestId == Id)
					{
						Text += FString::Printf(TEXT("  %d/%d%s%s\n"), Q.Progress, Q.Goal,
							Q.bAccepted ? TEXT(" accepted") : TEXT(""),
							Q.bTurnedIn ? TEXT(" done") : TEXT(""));
					}
				}
			}
		}
	}
	if (Body) Body->SetText(FText::FromString(Text));
}

void UQuestWidget::Accept0() { if (VisibleQuests.IsValidIndex(0)) OnAccept.ExecuteIfBound(VisibleQuests[0]); }
void UQuestWidget::Accept1() { if (VisibleQuests.IsValidIndex(1)) OnAccept.ExecuteIfBound(VisibleQuests[1]); }
void UQuestWidget::Accept2() { if (VisibleQuests.IsValidIndex(2)) OnAccept.ExecuteIfBound(VisibleQuests[2]); }
void UQuestWidget::Accept3() { if (VisibleQuests.IsValidIndex(3)) OnAccept.ExecuteIfBound(VisibleQuests[3]); }
void UQuestWidget::Accept4() { if (VisibleQuests.IsValidIndex(4)) OnAccept.ExecuteIfBound(VisibleQuests[4]); }
void UQuestWidget::Turn0() { if (VisibleQuests.IsValidIndex(0)) OnTurnIn.ExecuteIfBound(VisibleQuests[0]); }
void UQuestWidget::Turn1() { if (VisibleQuests.IsValidIndex(1)) OnTurnIn.ExecuteIfBound(VisibleQuests[1]); }
void UQuestWidget::Turn2() { if (VisibleQuests.IsValidIndex(2)) OnTurnIn.ExecuteIfBound(VisibleQuests[2]); }
void UQuestWidget::Turn3() { if (VisibleQuests.IsValidIndex(3)) OnTurnIn.ExecuteIfBound(VisibleQuests[3]); }
void UQuestWidget::Turn4() { if (VisibleQuests.IsValidIndex(4)) OnTurnIn.ExecuteIfBound(VisibleQuests[4]); }
void UQuestWidget::Close() { OnClosed.ExecuteIfBound(); }
void UQuestWidget::BindQuestButtons() {}
