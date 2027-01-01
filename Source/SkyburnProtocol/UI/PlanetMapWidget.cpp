// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/PlanetMapWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "World/SkyburnProtocolWorldLayout.h"
#include "World/WorldSiteMarker.h"

void UPlanetMapWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		WidgetTree->RootWidget = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("MapRoot"));
	}
}

void UPlanetMapWidget::RefreshForCurrentPlanet(APlayerController* PC)
{
	OwnerPC = PC;
	Planet = ESkyburnProtocolPlanet::Haven;
	if (PC && PC->GetWorld())
	{
		if (const ASkyburnProtocolGameState* GS = PC->GetWorld()->GetGameState<ASkyburnProtocolGameState>())
		{
			Planet = GS->GetCurrentPlanet();
		}
	}
	RebuildPois();
	if (PC && PC->GetPawn())
	{
		const FVector Loc = PC->GetPawn()->GetActorLocation();
		Pan = FVector2D(Loc.X, Loc.Y);
	}
	else
	{
		Pan = FVector2D::ZeroVector;
	}
	Zoom = Planet == ESkyburnProtocolPlanet::Haven ? 0.08f : (Planet == ESkyburnProtocolPlanet::Homestead ? 0.03f : 0.016f);
}

void UPlanetMapWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
}

FVector2D UPlanetMapWidget::WorldToMap(const FVector2D& World, const FVector2D& ViewSize) const
{
	// North is world +Y, drawn toward the top of the map.
	const FVector2D Delta = World - Pan;
	return FVector2D(ViewSize.X * 0.5f + Delta.X * Zoom, ViewSize.Y * 0.5f - Delta.Y * Zoom);
}

void UPlanetMapWidget::RebuildPois()
{
	Pois.Reset();
	auto Add = [this](const FVector2D& World, const FString& Label, const FLinearColor& Color)
	{
		FMapPoi Poi;
		Poi.World = World;
		Poi.Label = Label;
		Poi.Color = Color;
		Pois.Add(Poi);
	};

	UObject* Context = OwnerPC.Get();
	auto Marker = [Context](const TCHAR* Id, const FVector& Fallback)
	{
		const FVector Loc = AWorldSiteMarker::LocationOr(Context, Id, Fallback, 0.f);
		return FVector2D(Loc.X, Loc.Y);
	};

	if (Planet == ESkyburnProtocolPlanet::Haven)
	{
		Add(Marker(TEXT("Haven_Hangar"), FVector(2200.f, -2200.f, 0.f)), TEXT("Hangar"), FLinearColor(0.75f, 0.78f, 0.82f));
		Add(Marker(TEXT("Haven_Casino"), FVector(3400.f, -2200.f, 0.f)), TEXT("Neon Wake"), FLinearColor(0.35f, 0.72f, 0.88f));
		Add(Marker(TEXT("Haven_CosmeticsShop"), FVector(2000.f, -1200.f, 0.f)), TEXT("Cosmetics"), FLinearColor(0.86f, 0.62f, 0.42f));
		Add(Marker(TEXT("Haven_Quest_MiraQuill"), FVector(1800.f, -3000.f, 0.f)), TEXT("Mira Quill"), FLinearColor(0.92f, 0.82f, 0.45f));
		Add(Marker(TEXT("Haven_Quest_OrrinBell"), FVector(2800.f, -3000.f, 0.f)), TEXT("Orrin Bell"), FLinearColor(0.62f, 0.72f, 0.86f));
	}
	else if (Planet == ESkyburnProtocolPlanet::Homestead)
	{
		TArray<SkyburnProtocolWorld::FHomesteadPlotLayout> Plots;
		SkyburnProtocolWorld::GetHomesteadPlots(Plots);
		FName HomeId = NAME_None;
		if (OwnerPC.IsValid())
		{
			if (const ASkyburnProtocolPlayerState* PS = OwnerPC->GetPlayerState<ASkyburnProtocolPlayerState>())
			{
				HomeId = PS->GetHomePlotId();
			}
		}
		for (const SkyburnProtocolWorld::FHomesteadPlotLayout& Plot : Plots)
		{
			const bool bHome = HomeId == FName(Plot.PlotId);
			Add(FVector2D(Plot.Location.X, Plot.Location.Y), bHome ? TEXT("Your house") : FString(Plot.DisplayName), bHome ? FLinearColor(0.95f, 0.82f, 0.35f) : FLinearColor(0.55f, 0.78f, 0.48f));
		}
	}
	else
	{
		Add(Marker(TEXT("Ashwake_Vault_Town"), FVector(1400.f, 0.f, 0.f)), TEXT("Town vault"), FLinearColor(0.86f, 0.7f, 0.32f));
		Add(Marker(TEXT("Ashwake_Vault_Docks"), FVector(-400.f, -8400.f, 0.f)), TEXT("Dock vault"), FLinearColor(0.86f, 0.7f, 0.32f));
		Add(Marker(TEXT("Ashwake_Vault_Ridge"), FVector(200.f, 8600.f, 0.f)), TEXT("Ridge vault"), FLinearColor(0.86f, 0.7f, 0.32f));
		Add(Marker(TEXT("Ashwake_ExtractPad_West"), FVector(-2800.f, -8000.f, 0.f)), TEXT("Extract west"), FLinearColor(0.4f, 0.85f, 0.7f));
		Add(Marker(TEXT("Ashwake_ExtractPad_East"), FVector(2800.f, -8000.f, 0.f)), TEXT("Extract east"), FLinearColor(0.4f, 0.85f, 0.7f));
		Add(Marker(TEXT("Ashwake_Docks"), FVector(0.f, -8200.f, 0.f)), TEXT("Docks"), FLinearColor(0.7f, 0.74f, 0.78f));
	}
}

void UPlanetMapWidget::DrawLabel(FSlateWindowElementList& OutDrawElements, int32 LayerId, const FGeometry& Geo, const FVector2D& Pos, const FString& Text, const FLinearColor& Color) const
{
	FSlateDrawElement::MakeText(
		OutDrawElements,
		LayerId,
		Geo.ToPaintGeometry(FVector2f(220.f, 18.f), FSlateLayoutTransform(FVector2f(Pos))),
		Text,
		FCoreStyle::GetDefaultFontStyle("Regular", 12),
		ESlateDrawEffect::None,
		Color);
}

int32 UPlanetMapWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	LayerId = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	const FVector2D View = AllottedGeometry.GetLocalSize();

	FSlateDrawElement::MakeBox(
		OutDrawElements,
		LayerId,
		AllottedGeometry.ToPaintGeometry(),
		FCoreStyle::Get().GetBrush("WhiteBrush"),
		ESlateDrawEffect::None,
		FLinearColor(0.03f, 0.035f, 0.04f, 0.94f));

	auto Line = [&](const FVector2D& A, const FVector2D& B, const FLinearColor& Color)
	{
		TArray<FVector2D> Points;
		Points.Add(A);
		Points.Add(B);
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 1, AllottedGeometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Color, true, 1.5f);
	};

	if (Planet == ESkyburnProtocolPlanet::Homestead)
	{
		TArray<SkyburnProtocolWorld::FHomesteadPlotLayout> Plots;
		SkyburnProtocolWorld::GetHomesteadPlots(Plots);
		for (const SkyburnProtocolWorld::FHomesteadPlotLayout& Plot : Plots)
		{
			const FVector2D Center(Plot.Location.X, Plot.Location.Y);
			TArray<FVector2D> Hex;
			for (int32 i = 0; i <= 6; ++i)
			{
				const float Angle = FMath::DegreesToRadians(60.f * i - 30.f);
				const FVector2D Corner = Center + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Plot.HexRadiusCm;
				Hex.Add(WorldToMap(Corner, View));
			}
			FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 1, AllottedGeometry.ToPaintGeometry(), Hex, ESlateDrawEffect::None, FLinearColor(0.45f, 0.7f, 0.42f, 0.9f), true, 1.5f);
		}
	}
	else
	{
		const float Half = Planet == ESkyburnProtocolPlanet::Ashwake ? 18000.f : 4200.f;
		const FVector2D Corners[] = {
			WorldToMap(FVector2D(-Half, -Half), View),
			WorldToMap(FVector2D(Half, -Half), View),
			WorldToMap(FVector2D(Half, Half), View),
			WorldToMap(FVector2D(-Half, Half), View),
			WorldToMap(FVector2D(-Half, -Half), View),
		};
		for (int32 i = 0; i < 4; ++i)
		{
			Line(Corners[i], Corners[i + 1], FLinearColor(0.55f, 0.58f, 0.62f, 0.8f));
		}
	}

	for (const FMapPoi& Poi : Pois)
	{
		const FVector2D Screen = WorldToMap(Poi.World, View);
		FSlateDrawElement::MakeBox(
			OutDrawElements,
			LayerId + 2,
			AllottedGeometry.ToPaintGeometry(FVector2f(8.f, 8.f), FSlateLayoutTransform(FVector2f(Screen - FVector2D(4.f, 4.f)))),
			FCoreStyle::Get().GetBrush("WhiteBrush"),
			ESlateDrawEffect::None,
			Poi.Color);
		DrawLabel(OutDrawElements, LayerId + 3, AllottedGeometry, Screen + FVector2D(8.f, -8.f), Poi.Label, Poi.Color);
	}

	if (OwnerPC.IsValid() && OwnerPC->GetPawn())
	{
		const APawn* Pawn = OwnerPC->GetPawn();
		const FVector Loc = Pawn->GetActorLocation();
		const FVector2D Screen = WorldToMap(FVector2D(Loc.X, Loc.Y), View);
		const float Yaw = OwnerPC->GetControlRotation().Yaw;
		const FVector2D Forward(FMath::Cos(FMath::DegreesToRadians(Yaw)), -FMath::Sin(FMath::DegreesToRadians(Yaw)));
		Line(Screen, Screen + Forward * 18.f, FLinearColor(0.98f, 0.86f, 0.35f));
		FSlateDrawElement::MakeBox(
			OutDrawElements,
			LayerId + 4,
			AllottedGeometry.ToPaintGeometry(FVector2f(10.f, 10.f), FSlateLayoutTransform(FVector2f(Screen - FVector2D(5.f, 5.f)))),
			FCoreStyle::Get().GetBrush("WhiteBrush"),
			ESlateDrawEffect::None,
			FLinearColor(0.98f, 0.86f, 0.35f));
	}

	const TCHAR* PlanetName = TEXT("Haven");
	if (Planet == ESkyburnProtocolPlanet::Homestead) PlanetName = TEXT("Homestead");
	if (Planet == ESkyburnProtocolPlanet::Ashwake) PlanetName = TEXT("Ashwake");
	DrawLabel(OutDrawElements, LayerId + 5, AllottedGeometry, FVector2D(28.f, 24.f), FString::Printf(TEXT("%s map"), PlanetName), FLinearColor::White);
	DrawLabel(OutDrawElements, LayerId + 5, AllottedGeometry, FVector2D(28.f, 48.f), TEXT("Drag to pan. Wheel to zoom. M or Esc closes."), FLinearColor(0.75f, 0.75f, 0.72f));
	DrawLabel(OutDrawElements, LayerId + 5, AllottedGeometry, FVector2D(28.f, View.Y - 92.f), TEXT("Legend"), FLinearColor::White);
	DrawLabel(OutDrawElements, LayerId + 5, AllottedGeometry, FVector2D(28.f, View.Y - 70.f), TEXT("Gold arrow: you    Marks: places on this planet only"), FLinearColor(0.8f, 0.8f, 0.76f));
	DrawLabel(OutDrawElements, LayerId + 5, AllottedGeometry, FVector2D(28.f, View.Y - 48.f), TEXT("North is world +Y. Other planets stay on the star map."), FLinearColor(0.8f, 0.8f, 0.76f));
	return LayerId + 6;
}

FReply UPlanetMapWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bDragging = true;
		LastMouse = InMouseEvent.GetScreenSpacePosition();
		return FReply::Handled().CaptureMouse(TakeWidget());
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UPlanetMapWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bDragging && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bDragging = false;
		return FReply::Handled().ReleaseMouseCapture();
	}
	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}

FReply UPlanetMapWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bDragging)
	{
		const FVector2D Now = InMouseEvent.GetScreenSpacePosition();
		const FVector2D Delta = Now - LastMouse;
		LastMouse = Now;
		Pan.X -= Delta.X / Zoom;
		Pan.Y += Delta.Y / Zoom;
		return FReply::Handled();
	}
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

FReply UPlanetMapWidget::NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Zoom = FMath::Clamp(Zoom * (InMouseEvent.GetWheelDelta() > 0.f ? 1.12f : 0.89f), 0.004f, 0.25f);
	return FReply::Handled();
}
