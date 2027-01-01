// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/UI/StarMapWidget.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"

void UStarMapWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildLayout();
}

void UStarMapWidget::BuildLayout()
{
	if (!WidgetTree || RootCanvas)
	{
		return;
	}

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("StarRoot"));
	WidgetTree->RootWidget = RootCanvas;

	TitleLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Title"));
	TitleLabel->SetText(FText::FromString(TEXT("STAR MAP")));
	DetailLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Detail"));
	DetailLabel->SetText(FText::FromString(TEXT("Click a planet.")));

	auto MakeOrb = [this](const FName& Name, const FLinearColor& Color) -> UBorder*
	{
		UBorder* Orb = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), Name);
		Orb->SetBrushColor(Color);
		return Orb;
	};

	HavenOrb = MakeOrb(TEXT("HavenOrb"), FLinearColor(0.7f, 0.75f, 0.85f));
	HomesteadOrb = MakeOrb(TEXT("HomesteadOrb"), FLinearColor(0.45f, 0.6f, 0.35f));
	AshwakeOrb = MakeOrb(TEXT("AshwakeOrb"), FLinearColor(0.7f, 0.35f, 0.22f));

	auto MakeButton = [this](const FName& Name, const FString& Label) -> UButton*
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), *FString::Printf(TEXT("%s_Label"), *Name.ToString()));
		Text->SetText(FText::FromString(Label));
		Button->AddChild(Text);
		return Button;
	};

	HavenButton = MakeButton(TEXT("HavenBtn"), TEXT("Haven"));
	HomesteadButton = MakeButton(TEXT("HomesteadBtn"), TEXT("Homestead"));
	AshwakeButton = MakeButton(TEXT("AshwakeBtn"), TEXT("Ashwake"));
	TravelButton = MakeButton(TEXT("TravelBtn"), TEXT("Land"));
	BackButton = MakeButton(TEXT("BackBtn"), TEXT("Back"));

	HavenButton->OnClicked.AddDynamic(this, &UStarMapWidget::OnHavenClicked);
	HomesteadButton->OnClicked.AddDynamic(this, &UStarMapWidget::OnHomesteadClicked);
	AshwakeButton->OnClicked.AddDynamic(this, &UStarMapWidget::OnAshwakeClicked);
	TravelButton->OnClicked.AddDynamic(this, &UStarMapWidget::OnConfirmTravel);
	BackButton->OnClicked.AddDynamic(this, &UStarMapWidget::OnBack);

	auto Place = [this](UWidget* Widget, const FVector2D& Pos, const FVector2D& Size)
	{
		if (UCanvasPanelSlot* NewSlot = RootCanvas->AddChildToCanvas(Widget))
		{
			NewSlot->SetAnchors(FAnchors(0.5f, 0.5f));
			NewSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			NewSlot->SetPosition(Pos);
			NewSlot->SetSize(Size);
		}
	};

	Place(TitleLabel, FVector2D(0.f, -280.f), FVector2D(300.f, 40.f));
	Place(HavenOrb, FVector2D(-220.f, 0.f), FVector2D(70.f, 70.f));
	Place(HomesteadOrb, FVector2D(0.f, 0.f), FVector2D(80.f, 80.f));
	Place(AshwakeOrb, FVector2D(220.f, 0.f), FVector2D(76.f, 76.f));
	Place(HavenButton, FVector2D(-220.f, 70.f), FVector2D(140.f, 36.f));
	Place(HomesteadButton, FVector2D(0.f, 70.f), FVector2D(140.f, 36.f));
	Place(AshwakeButton, FVector2D(220.f, 70.f), FVector2D(140.f, 36.f));
	Place(DetailLabel, FVector2D(0.f, 160.f), FVector2D(520.f, 80.f));
	Place(TravelButton, FVector2D(-80.f, 250.f), FVector2D(140.f, 40.f));
	Place(BackButton, FVector2D(80.f, 250.f), FVector2D(140.f, 40.f));

	TravelButton->SetVisibility(ESlateVisibility::Collapsed);
	BackButton->SetVisibility(ESlateVisibility::Collapsed);
}

void UStarMapWidget::ResetView()
{
	bZoomed = false;
	if (DetailLabel)
	{
		DetailLabel->SetText(FText::FromString(TEXT("Click a planet.")));
	}
	if (TravelButton) TravelButton->SetVisibility(ESlateVisibility::Collapsed);
	if (BackButton) BackButton->SetVisibility(ESlateVisibility::Collapsed);
}

void UStarMapWidget::ShowPlanetDetail(ESkyburnProtocolPlanet Planet)
{
	SelectedPlanet = Planet;
	bZoomed = true;

	FString Detail;
	switch (Planet)
	{
	case ESkyburnProtocolPlanet::Homestead:
		Detail = TEXT("Homestead\nOpen plots, homes, research, business income.\nCan be raided.");
		break;
	case ESkyburnProtocolPlanet::Ashwake:
		Detail = TEXT("Ashwake\nRaid instance. Loot, Skyburns, vaults, extract by ship.");
		break;
	case ESkyburnProtocolPlanet::Haven:
	default:
		Detail = TEXT("Haven\nSafe spawn. Casino, cosmetics, quests. No combat.");
		break;
	}

	if (DetailLabel)
	{
		DetailLabel->SetText(FText::FromString(Detail));
	}
	if (TravelButton) TravelButton->SetVisibility(ESlateVisibility::Visible);
	if (BackButton) BackButton->SetVisibility(ESlateVisibility::Visible);
}

void UStarMapWidget::OnHavenClicked() { ShowPlanetDetail(ESkyburnProtocolPlanet::Haven); }
void UStarMapWidget::OnHomesteadClicked() { ShowPlanetDetail(ESkyburnProtocolPlanet::Homestead); }
void UStarMapWidget::OnAshwakeClicked() { ShowPlanetDetail(ESkyburnProtocolPlanet::Ashwake); }

void UStarMapWidget::OnConfirmTravel()
{
	TravelToSelected();
}

void UStarMapWidget::TravelToSelected()
{
	if (ASkyburnProtocolPlayerController* PC = Cast<ASkyburnProtocolPlayerController>(GetOwningPlayer()))
	{
		PC->HideStarMap();
		PC->ServerTravelToPlanet(SelectedPlanet);
	}
}

void UStarMapWidget::OnBack()
{
	ResetView();
}

void UStarMapWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	OrbitTime += InDeltaTime;

	auto Spin = [](UBorder* Orb, float Time, float Speed)
	{
		if (Orb)
		{
			Orb->SetRenderTransformAngle(Time * Speed);
		}
	};

	if (!bZoomed)
	{
		Spin(HavenOrb, OrbitTime, 18.f);
		Spin(HomesteadOrb, OrbitTime, 12.f);
		Spin(AshwakeOrb, OrbitTime, 22.f);
	}
}
