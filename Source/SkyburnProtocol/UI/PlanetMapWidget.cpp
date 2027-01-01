// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/PlanetMapWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "GameFramework/PlayerController.h"
#include "Core/SkyburnProtocolTypes.h"

void UPlanetMapWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("MapRoot"));
	WidgetTree->RootWidget = Root;
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("MapPanel"));
	Panel->SetBrushColor(FLinearColor(0.05f, 0.05f, 0.06f, 0.9f));
	Body = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("MapBody"));
	Panel->AddChild(Body);

	if (UCanvasPanelSlot* NewSlot = Root->AddChildToCanvas(Panel))
	{
		NewSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		NewSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		NewSlot->SetSize(FVector2D(640.f, 480.f));
	}
}

void UPlanetMapWidget::RefreshForCurrentPlanet(APlayerController* PC)
{
	if (!Body)
	{
		return;
	}

	FString Text = TEXT("PLANET MAP\n");
	if (PC && PC->GetWorld())
	{
		if (const ASkyburnProtocolGameState* GS = PC->GetWorld()->GetGameState<ASkyburnProtocolGameState>())
		{
			switch (GS->GetCurrentPlanet())
			{
			case ESkyburnProtocolPlanet::Homestead:
				Text += TEXT("Homestead districts\n[Hex grid placeholder]\nPlots, homes, research.");
				break;
			case ESkyburnProtocolPlanet::Ashwake:
				Text += TEXT("Ashwake districts\n[Hex grid placeholder]\nLoot routes, vaults, extract lanes.");
				break;
			case ESkyburnProtocolPlanet::Haven:
			default:
				Text += TEXT("Haven districts\n[Hex grid placeholder]\nCasino, cosmetics, quest hall.");
				break;
			}
		}
	}
	Body->SetText(FText::FromString(Text));
}
