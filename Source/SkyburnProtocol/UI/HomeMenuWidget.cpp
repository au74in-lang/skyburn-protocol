// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/HomeMenuWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Framework/SkyburnProtocolPlayerState.h"

void UHomeMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("HomeRoot"));
	WidgetTree->RootWidget = Root;
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("HomePanel"));
	Panel->SetBrushColor(FLinearColor(0.05f, 0.05f, 0.06f, 0.94f));
	Body = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("HomeBody"));

	auto Make = [this](const FName& Name, const FString& Label) -> UButton*
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Text->SetText(FText::FromString(Label));
		Button->AddChild(Text);
		return Button;
	};

	UButton* Upg = Make(TEXT("Upgrade"), TEXT("Upgrade home")); Upg->OnClicked.AddDynamic(this, &UHomeMenuWidget::Upgrade);
	UButton* G = Make(TEXT("Guns"), TEXT("Guns")); G->OnClicked.AddDynamic(this, &UHomeMenuWidget::Guns);
	UButton* A = Make(TEXT("Armor"), TEXT("Armor")); A->OnClicked.AddDynamic(this, &UHomeMenuWidget::Armor);
	UButton* SG = Make(TEXT("ShipGuns"), TEXT("Ship guns")); SG->OnClicked.AddDynamic(this, &UHomeMenuWidget::ShipGuns);
	UButton* S = Make(TEXT("Shields"), TEXT("Shields")); S->OnClicked.AddDynamic(this, &UHomeMenuWidget::Shields);
	UButton* E = Make(TEXT("Engines"), TEXT("Engines")); E->OnClicked.AddDynamic(this, &UHomeMenuWidget::Engines);
	UButton* C = Make(TEXT("Cargo"), TEXT("Cargo")); C->OnClicked.AddDynamic(this, &UHomeMenuWidget::Cargo);
	UButton* D = Make(TEXT("Defenses"), TEXT("Defenses")); D->OnClicked.AddDynamic(this, &UHomeMenuWidget::Defenses);
	UButton* B = Make(TEXT("Business"), TEXT("Business")); B->OnClicked.AddDynamic(this, &UHomeMenuWidget::Business);
	UButton* CloseBtn = Make(TEXT("HomeClose"), TEXT("Close")); CloseBtn->OnClicked.AddDynamic(this, &UHomeMenuWidget::Close);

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

	Place(Panel, FVector2D::ZeroVector, FVector2D(680.f, 520.f));
	Place(Body, FVector2D(0.f, -180.f), FVector2D(620.f, 120.f));
	Place(Upg, FVector2D(0.f, -80.f), FVector2D(180.f, 32.f));
	Place(G, FVector2D(-200.f, -20.f), FVector2D(140.f, 32.f));
	Place(A, FVector2D(0.f, -20.f), FVector2D(140.f, 32.f));
	Place(SG, FVector2D(200.f, -20.f), FVector2D(140.f, 32.f));
	Place(S, FVector2D(-200.f, 30.f), FVector2D(140.f, 32.f));
	Place(E, FVector2D(0.f, 30.f), FVector2D(140.f, 32.f));
	Place(C, FVector2D(200.f, 30.f), FVector2D(140.f, 32.f));
	Place(D, FVector2D(-100.f, 80.f), FVector2D(140.f, 32.f));
	Place(B, FVector2D(100.f, 80.f), FVector2D(140.f, 32.f));
	Place(CloseBtn, FVector2D(0.f, 180.f), FVector2D(160.f, 36.f));
}

void UHomeMenuWidget::RefreshFromController(ASkyburnProtocolPlayerController* PC)
{
	if (!Body || !PC)
	{
		return;
	}
	FString Text = TEXT("Homestead\n");
	if (ASkyburnProtocolPlayerState* PS = PC->GetPlayerState<ASkyburnProtocolPlayerState>())
	{
		Text += FString::Printf(TEXT("Scrip %d   Home tier %d\nGuns %d  Armor %d  Ship guns %d\nShields %d  Engines %d  Cargo %d\nDefenses %d  Business %d"),
			PS->GetCurrency(), static_cast<int32>(PS->GetHomeTier()),
			PS->GetResearchRank(TEXT("guns")), PS->GetResearchRank(TEXT("armor")), PS->GetResearchRank(TEXT("shipWeapons")),
			PS->GetResearchRank(TEXT("shields")), PS->GetResearchRank(TEXT("engines")), PS->GetResearchRank(TEXT("cargo")),
			PS->GetResearchRank(TEXT("defenses")), PS->GetResearchRank(TEXT("business")));
	}
	Body->SetText(FText::FromString(Text));
}

void UHomeMenuWidget::Close() { OnClosed.ExecuteIfBound(); }
void UHomeMenuWidget::Upgrade() { OnUpgrade.ExecuteIfBound(); }
void UHomeMenuWidget::Guns() { OnResearch.ExecuteIfBound(TEXT("guns")); }
void UHomeMenuWidget::Armor() { OnResearch.ExecuteIfBound(TEXT("armor")); }
void UHomeMenuWidget::ShipGuns() { OnResearch.ExecuteIfBound(TEXT("shipWeapons")); }
void UHomeMenuWidget::Shields() { OnResearch.ExecuteIfBound(TEXT("shields")); }
void UHomeMenuWidget::Engines() { OnResearch.ExecuteIfBound(TEXT("engines")); }
void UHomeMenuWidget::Cargo() { OnResearch.ExecuteIfBound(TEXT("cargo")); }
void UHomeMenuWidget::Defenses() { OnResearch.ExecuteIfBound(TEXT("defenses")); }
void UHomeMenuWidget::Business() { OnResearch.ExecuteIfBound(TEXT("business")); }
