// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/CosmeticsWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Framework/SkyburnProtocolPlayerState.h"

void UCosmeticsWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("CosRoot"));
	WidgetTree->RootWidget = Root;
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("CosPanel"));
	Panel->SetBrushColor(FLinearColor(0.05f, 0.05f, 0.06f, 0.94f));
	Body = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("CosBody"));

	auto Make = [this](const FName& Name, const FString& Label) -> UButton*
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Text->SetText(FText::FromString(Label));
		Button->AddChild(Text);
		return Button;
	};

	UButton* Male = Make(TEXT("Male"), TEXT("Male frame"));
	Male->OnClicked.AddDynamic(this, &UCosmeticsWidget::PickMale);
	UButton* Female = Make(TEXT("Female"), TEXT("Female frame"));
	Female->OnClicked.AddDynamic(this, &UCosmeticsWidget::PickFemale);
	UButton* Stock = Make(TEXT("Stock"), TEXT("Stock helmet"));
	Stock->OnClicked.AddDynamic(this, &UCosmeticsWidget::PickStock);
	UButton* Dusk = Make(TEXT("Dusk"), TEXT("Dusk helmet 45"));
	Dusk->OnClicked.AddDynamic(this, &UCosmeticsWidget::PickDusk);
	UButton* Slate = Make(TEXT("Slate"), TEXT("Slate suit 40"));
	Slate->OnClicked.AddDynamic(this, &UCosmeticsWidget::PickSlate);
	UButton* Ember = Make(TEXT("Ember"), TEXT("Ember suit 40"));
	Ember->OnClicked.AddDynamic(this, &UCosmeticsWidget::PickEmber);
	UButton* Bloom = Make(TEXT("Bloom"), TEXT("Bloom suit 55"));
	Bloom->OnClicked.AddDynamic(this, &UCosmeticsWidget::PickBloom);
	UButton* Night = Make(TEXT("Night"), TEXT("Night suit 70"));
	Night->OnClicked.AddDynamic(this, &UCosmeticsWidget::PickNight);
	UButton* Scarf = Make(TEXT("Scarf"), TEXT("Scarf 35"));
	Scarf->OnClicked.AddDynamic(this, &UCosmeticsWidget::PickScarf);
	UButton* Visor = Make(TEXT("Visor"), TEXT("Visor 50"));
	Visor->OnClicked.AddDynamic(this, &UCosmeticsWidget::PickVisor);
	UButton* CloseBtn = Make(TEXT("CosClose"), TEXT("Close"));
	CloseBtn->OnClicked.AddDynamic(this, &UCosmeticsWidget::Close);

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

	Place(Panel, FVector2D::ZeroVector, FVector2D(620.f, 520.f));
	Place(Body, FVector2D(0.f, -220.f), FVector2D(560.f, 40.f));
	Place(Male, FVector2D(-150.f, -160.f), FVector2D(180.f, 32.f));
	Place(Female, FVector2D(150.f, -160.f), FVector2D(180.f, 32.f));
	Place(Stock, FVector2D(-150.f, -110.f), FVector2D(180.f, 32.f));
	Place(Dusk, FVector2D(150.f, -110.f), FVector2D(180.f, 32.f));
	Place(Slate, FVector2D(-150.f, -60.f), FVector2D(180.f, 32.f));
	Place(Ember, FVector2D(150.f, -60.f), FVector2D(180.f, 32.f));
	Place(Bloom, FVector2D(-150.f, -10.f), FVector2D(180.f, 32.f));
	Place(Night, FVector2D(150.f, -10.f), FVector2D(180.f, 32.f));
	Place(Scarf, FVector2D(-150.f, 40.f), FVector2D(180.f, 32.f));
	Place(Visor, FVector2D(150.f, 40.f), FVector2D(180.f, 32.f));
	Place(CloseBtn, FVector2D(0.f, 200.f), FVector2D(160.f, 36.f));
}

void UCosmeticsWidget::RefreshFromController(ASkyburnProtocolPlayerController* PC)
{
	if (!Body || !PC)
	{
		return;
	}
	int32 Scrip = 0;
	if (ASkyburnProtocolPlayerState* PS = PC->GetPlayerState<ASkyburnProtocolPlayerState>())
	{
		Scrip = PS->GetCurrency();
	}
	Body->SetText(FText::FromString(FString::Printf(TEXT("Cosmetics  ·  %d scrip  ·  same height and hitboxes"), Scrip)));
}

void UCosmeticsWidget::PickMale() { OnPicked.ExecuteIfBound(TEXT("frame-male")); }
void UCosmeticsWidget::PickFemale() { OnPicked.ExecuteIfBound(TEXT("frame-female")); }
void UCosmeticsWidget::PickStock() { OnPicked.ExecuteIfBound(TEXT("helmet-stock")); }
void UCosmeticsWidget::PickDusk() { OnPicked.ExecuteIfBound(TEXT("helmet-dusk")); }
void UCosmeticsWidget::PickSlate() { OnPicked.ExecuteIfBound(TEXT("suit-slate")); }
void UCosmeticsWidget::PickEmber() { OnPicked.ExecuteIfBound(TEXT("suit-ember")); }
void UCosmeticsWidget::PickBloom() { OnPicked.ExecuteIfBound(TEXT("suit-bloom")); }
void UCosmeticsWidget::PickNight() { OnPicked.ExecuteIfBound(TEXT("suit-night")); }
void UCosmeticsWidget::PickScarf() { OnPicked.ExecuteIfBound(TEXT("scarf")); }
void UCosmeticsWidget::PickVisor() { OnPicked.ExecuteIfBound(TEXT("visor")); }
void UCosmeticsWidget::Close() { OnClosed.ExecuteIfBound(); }
