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
#include "World/SkyburnProtocolEventManager.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"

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
	RebuildFootprints();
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
	if (Footprints.Num() == 0)
	{
		RebuildFootprints();
	}
}

void UPlanetMapWidget::RebuildFootprints()
{
	Footprints.Reset();
	UWorld* World = OwnerPC.IsValid() ? OwnerPC->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}
	for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
	{
		AStaticMeshActor* Actor = *It;
		if (!Actor || !Actor->GetStaticMeshComponent())
		{
			continue;
		}
		const FBox Bounds = Actor->GetComponentsBoundingBox(true);
		const FVector Size = Bounds.GetSize();
		if (Size.X > 14000.f || Size.Y > 14000.f || Size.Z < 8.f || Size.X < 180.f || Size.Y < 180.f)
		{
			continue;
		}
		if (Footprints.Num() >= 36)
		{
			break;
		}
		FMapFootprint Print;
		Print.Center = FVector2D(Bounds.GetCenter().X, Bounds.GetCenter().Y);
		Print.Extent = FVector2D(Size.X * 0.5f, Size.Y * 0.5f);
		Print.bRoad = Size.Z < 40.f && (Size.X > 800.f || Size.Y > 800.f);
		Footprints.Add(Print);
	}
}

void UPlanetMapWidget::DrawGlyph(FSlateWindowElementList& OutDrawElements, int32 LayerId, const FGeometry& Geo, const FVector2D& Pos, const FString& Glyph, const FLinearColor& Badge) const
{
	if (Badge.A > 0.f)
	{
		FSlateDrawElement::MakeBox(
			OutDrawElements,
			LayerId,
			Geo.ToPaintGeometry(FVector2f(18.f, 18.f), FSlateLayoutTransform(FVector2f(Pos - FVector2D(9.f, 9.f)))),
			FCoreStyle::Get().GetBrush("WhiteBrush"),
			ESlateDrawEffect::None,
			Badge);
	}
	FSlateDrawElement::MakeText(
		OutDrawElements,
		LayerId + 1,
		Geo.ToPaintGeometry(FVector2f(18.f, 16.f), FSlateLayoutTransform(FVector2f(Pos - FVector2D(6.f, 8.f)))),
		Glyph,
		FCoreStyle::GetDefaultFontStyle("Bold", 11),
		ESlateDrawEffect::None,
		FLinearColor(0.05f, 0.05f, 0.06f, 1.f));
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
		Add(FVector2D(2380.f, -3600.f), TEXT("Gear shop"), FLinearColor(0.78f, 0.7f, 0.4f));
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
		Add(Marker(TEXT("Ashwake_Docks"), FVector(0.f, -8200.f, 0.f)), TEXT("Ship pad"), FLinearColor(0.7f, 0.74f, 0.78f));
		Add(Marker(TEXT("Ashwake_Town"), FVector(1800.f, -400.f, 0.f)), TEXT("Security"), FLinearColor(0.25f, 0.5f, 0.95f));
		Add(FVector2D(2200.f, -900.f), TEXT("Med bay"), FLinearColor(0.9f, 0.25f, 0.25f));
		Add(FVector2D(900.f, 400.f), TEXT("Armory"), FLinearColor(0.2f, 0.2f, 0.22f));
		Add(FVector2D(400.f, -1200.f), TEXT("Loot hall"), FLinearColor(0.55f, 0.55f, 0.52f));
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
		FLinearColor(0.16f, 0.42f, 0.50f, 1.f));

	const float LandHalf = Planet == ESkyburnProtocolPlanet::Ashwake ? 16000.f : (Planet == ESkyburnProtocolPlanet::Homestead ? 12000.f : 7000.f);
	const FVector2D LandMin = WorldToMap(FVector2D(-LandHalf, LandHalf), View);
	const FVector2D LandMax = WorldToMap(FVector2D(LandHalf, -LandHalf), View);
	FSlateDrawElement::MakeBox(
		OutDrawElements,
		LayerId + 1,
		AllottedGeometry.ToPaintGeometry(FVector2f(LandMax.X - LandMin.X, LandMax.Y - LandMin.Y), FSlateLayoutTransform(FVector2f(LandMin))),
		FCoreStyle::Get().GetBrush("WhiteBrush"),
		ESlateDrawEffect::None,
		FLinearColor(0.91f, 0.87f, 0.74f, 1.f));

	for (const FMapFootprint& Print : Footprints)
	{
		const FVector2D A = WorldToMap(Print.Center - Print.Extent, View);
		const FVector2D B = WorldToMap(Print.Center + Print.Extent, View);
		const FVector2D Min(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y));
		const FVector2D Size(FMath::Abs(B.X - A.X), FMath::Abs(B.Y - A.Y));
		if (Size.X < 2.f || Size.Y < 2.f)
		{
			continue;
		}
		FSlateDrawElement::MakeBox(
			OutDrawElements,
			LayerId + 2,
			AllottedGeometry.ToPaintGeometry(FVector2f(Size.X + 3.f, Size.Y + 3.f), FSlateLayoutTransform(FVector2f(Min + FVector2D(2.f, 2.f)))),
			FCoreStyle::Get().GetBrush("WhiteBrush"),
			ESlateDrawEffect::None,
			FLinearColor(0.55f, 0.52f, 0.46f, 0.28f));
		FSlateDrawElement::MakeBox(
			OutDrawElements,
			LayerId + 2,
			AllottedGeometry.ToPaintGeometry(FVector2f(Size.X, Size.Y), FSlateLayoutTransform(FVector2f(Min))),
			FCoreStyle::Get().GetBrush("WhiteBrush"),
			ESlateDrawEffect::None,
			Print.bRoad ? FLinearColor(0.62f, 0.63f, 0.65f, 1.f) : FLinearColor(0.78f, 0.79f, 0.80f, 1.f));
	}

	struct FDistrictLabel
	{
		FVector2D World;
		const TCHAR* Name;
	};
	TArray<FDistrictLabel> Districts;
	if (Planet == ESkyburnProtocolPlanet::Haven)
	{
		Districts.Add({ FVector2D(1800.f, -2200.f), TEXT("PLAZA") });
		Districts.Add({ FVector2D(2400.f, -2200.f), TEXT("HANGAR") });
		Districts.Add({ FVector2D(2800.f, -600.f), TEXT("NEON WAKE") });
		Districts.Add({ FVector2D(0.f, -2500.f), TEXT("DOCK ROW") });
		Districts.Add({ FVector2D(2200.f, -3600.f), TEXT("GEAR ROW") });
	}
	else if (Planet == ESkyburnProtocolPlanet::Ashwake)
	{
		Districts.Add({ FVector2D(1800.f, -400.f), TEXT("TOWN") });
		Districts.Add({ FVector2D(0.f, -8200.f), TEXT("DOCKS") });
		Districts.Add({ FVector2D(200.f, 8600.f), TEXT("RIDGE") });
		Districts.Add({ FVector2D(-400.f, -2000.f), TEXT("ALLEYS") });
	}
	else
	{
		TArray<SkyburnProtocolWorld::FHomesteadPlotLayout> PlotDistricts;
		SkyburnProtocolWorld::GetHomesteadPlots(PlotDistricts);
		for (const SkyburnProtocolWorld::FHomesteadPlotLayout& Plot : PlotDistricts)
		{
			Districts.Add({ FVector2D(Plot.Location.X, Plot.Location.Y), Plot.DisplayName });
		}
	}

	const float DistrictAlpha = Zoom < 0.045f ? 0.22f : (Zoom < 0.09f ? 0.48f : 0.78f);
	for (const FDistrictLabel& District : Districts)
	{
		DrawLabel(OutDrawElements, LayerId + 3, AllottedGeometry, WorldToMap(District.World, View), District.Name, FLinearColor(0.28f, 0.27f, 0.24f, DistrictAlpha));
	}

	if (Zoom >= 0.09f)
	{
		if (Planet == ESkyburnProtocolPlanet::Homestead)
		{
			TArray<SkyburnProtocolWorld::FHomesteadPlotLayout> Plots;
			SkyburnProtocolWorld::GetHomesteadPlots(Plots);
			for (const SkyburnProtocolWorld::FHomesteadPlotLayout& Plot : Plots)
			{
				DrawLabel(OutDrawElements, LayerId + 3, AllottedGeometry, WorldToMap(FVector2D(Plot.Location.X, Plot.Location.Y), View) + FVector2D(0.f, 16.f), Plot.PlotId, FLinearColor(0.25f, 0.28f, 0.24f, 0.7f));
			}
		}
		else
		{
			const float Cell = Planet == ESkyburnProtocolPlanet::Ashwake ? 4000.f : 2000.f;
			for (int32 Col = 0; Col < 6; ++Col)
			{
				for (int32 Row = 0; Row < 6; ++Row)
				{
					const FVector2D CellCenter((-2.5f + Col) * Cell + 1200.f, (-2.5f + Row) * Cell - 2200.f);
					const FString GridId = FString::Printf(TEXT("Grid %c%d"), TCHAR('A' + Col), Row + 1);
					DrawLabel(OutDrawElements, LayerId + 3, AllottedGeometry, WorldToMap(CellCenter, View), GridId, FLinearColor(0.3f, 0.3f, 0.28f, 0.45f));
				}
			}
		}
	}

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

	const ASkyburnProtocolPlayerController* MapPC = Cast<ASkyburnProtocolPlayerController>(OwnerPC.Get());
	for (const FMapPoi& Poi : Pois)
	{
		const FVector2D Screen = WorldToMap(Poi.World, View);
		const bool bSelected = MapPC && MapPC->HasWorldPing() && MapPC->GetWaypointName() == Poi.Label;
		FString Glyph = TEXT("•");
		FLinearColor Badge(0.12f, 0.12f, 0.13f, 0.92f);
		if (Poi.Label.Contains(TEXT("Hangar")) || Poi.Label.Contains(TEXT("Ship pad"))) { Glyph = TEXT("▲"); Badge = FLinearColor(0.22f, 0.52f, 0.95f, 1.f); }
		else if (Poi.Label.Contains(TEXT("Neon")) || Poi.Label.Contains(TEXT("Casino"))) { Glyph = TEXT("◆"); Badge = FLinearColor(0.95f, 0.78f, 0.22f, 1.f); }
		else if (Poi.Label.Contains(TEXT("Cosmetic"))) { Glyph = TEXT("▣"); Badge = FLinearColor(0.92f, 0.9f, 0.84f, 1.f); }
		else if (Poi.Label.Contains(TEXT("Gear")) || Poi.Label.Contains(TEXT("Vendor"))) { Glyph = TEXT("$"); Badge = FLinearColor(0.35f, 0.75f, 0.4f, 1.f); }
		else if (Poi.Label.Contains(TEXT("Mira")) || Poi.Label.Contains(TEXT("Orrin"))) { Glyph = TEXT("!"); Badge = FLinearColor(0.95f, 0.82f, 0.25f, 1.f); }
		else if (Poi.Label.Contains(TEXT("house")) || Poi.Label.Contains(TEXT("Plot")) || Poi.Label.Contains(TEXT("plot"))) { Glyph = TEXT("⌂"); Badge = FLinearColor(0.86f, 0.78f, 0.55f, 1.f); }
		else if (Poi.Label.Contains(TEXT("Security"))) { Glyph = TEXT("S"); Badge = FLinearColor(0.2f, 0.45f, 0.95f, 1.f); }
		else if (Poi.Label.Contains(TEXT("Med"))) { Glyph = TEXT("+"); Badge = FLinearColor(0.92f, 0.28f, 0.28f, 1.f); }
		else if (Poi.Label.Contains(TEXT("vault")) || Poi.Label.Contains(TEXT("Vault"))) { Glyph = TEXT("▥"); Badge = FLinearColor(0.85f, 0.7f, 0.28f, 1.f); }
		else if (Poi.Label.Contains(TEXT("Armory"))) { Glyph = TEXT("G"); Badge = FLinearColor(0.25f, 0.25f, 0.28f, 1.f); }
		else if (Poi.Label.Contains(TEXT("Extract"))) { Glyph = TEXT("⚑"); Badge = FLinearColor(0.3f, 0.8f, 0.55f, 1.f); }
		else if (Poi.Label.Contains(TEXT("Loot"))) { Glyph = TEXT("□"); Badge = FLinearColor(0.7f, 0.7f, 0.68f, 1.f); }
		if (bSelected)
		{
			Badge = FLinearColor(0.35f, 0.9f, 1.f, 1.f);
		}
		DrawGlyph(OutDrawElements, LayerId + 4, AllottedGeometry, Screen, Glyph, Badge);
		if (Zoom >= 0.12f)
		{
			DrawLabel(OutDrawElements, LayerId + 5, AllottedGeometry, Screen + FVector2D(12.f, -8.f), Poi.Label, FLinearColor(0.08f, 0.08f, 0.09f, 0.9f));
		}
	}

	if (const ASkyburnProtocolEventManager* Events = ASkyburnProtocolEventManager::Get(OwnerPC.Get()))
	{
		if (Events->IsEventActive() && Events->IsLocalFight())
		{
			const FVector2D Center = WorldToMap(FVector2D(Events->GetAnnouncedLocation().X, Events->GetAnnouncedLocation().Y), View);
			const float RadiusPx = Events->GetAnnouncedRadius() * Zoom;
			TArray<FVector2D> Ring;
			for (int32 i = 0; i <= 28; ++i)
			{
				const float Angle = (2.f * PI * i) / 28.f;
				Ring.Add(Center + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * RadiusPx);
			}
			const float Pulse = 0.45f + 0.35f * FMath::Sin(OwnerPC.IsValid() && OwnerPC->GetWorld() ? OwnerPC->GetWorld()->GetTimeSeconds() * 4.f : 0.f);
			FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 3, AllottedGeometry.ToPaintGeometry(), Ring, ESlateDrawEffect::None, FLinearColor(0.95f, 0.78f, 0.2f, Pulse), true, 2.f);
			DrawGlyph(OutDrawElements, LayerId + 4, AllottedGeometry, Center, TEXT("!"), FLinearColor(0.95f, 0.78f, 0.2f, 1.f));
			if (FVector2D::Distance(HoverMouse, Center) < 18.f)
			{
				DrawLabel(OutDrawElements, LayerId + 4, AllottedGeometry, Center + FVector2D(10.f, -18.f),
					FString::Printf(TEXT("%s  %.0fs"), *Events->GetActiveTitle().ToString(), Events->GetTimeRemaining()),
					FLinearColor(1.f, 0.7f, 0.4f));
			}
		}
	}

	if (MapPC && MapPC->HasWorldPing())
	{
		const FVector Ping = MapPC->GetWorldPing();
		const FVector2D Screen = WorldToMap(FVector2D(Ping.X, Ping.Y), View);
		FSlateDrawElement::MakeBox(
			OutDrawElements,
			LayerId + 4,
			AllottedGeometry.ToPaintGeometry(FVector2f(12.f, 12.f), FSlateLayoutTransform(FVector2f(Screen - FVector2D(6.f, 6.f)))),
			FCoreStyle::Get().GetBrush("WhiteBrush"),
			ESlateDrawEffect::None,
			FLinearColor(0.3f, 0.9f, 1.f));
	}

	if (!HoverLabel.IsEmpty())
	{
		DrawLabel(OutDrawElements, LayerId + 5, AllottedGeometry, HoverMouse + FVector2D(12.f, 12.f), HoverLabel, FLinearColor::White);
	}

	if (OwnerPC.IsValid() && OwnerPC->GetPawn())
	{
		const APawn* Pawn = OwnerPC->GetPawn();
		const FVector Loc = Pawn->GetActorLocation();
		const FVector2D Screen = WorldToMap(FVector2D(Loc.X, Loc.Y), View);
		const float Yaw = OwnerPC->GetControlRotation().Yaw;
		const FVector2D Forward(FMath::Cos(FMath::DegreesToRadians(Yaw)), -FMath::Sin(FMath::DegreesToRadians(Yaw)));
		const FVector2D Side(-Forward.Y, Forward.X);
		// Solid high-contrast player arrow: soft dark halo, dark outline, white fill, pointing along facing.
		const float ArrowScale = 1.6f;
		const FVector2D Tip = Screen + Forward * 13.f * ArrowScale;
		const FVector2D Left = Screen - Forward * 9.f * ArrowScale + Side * 8.f * ArrowScale;
		const FVector2D Right = Screen - Forward * 9.f * ArrowScale - Side * 8.f * ArrowScale;
		const FVector2D Notch = Screen - Forward * 4.f * ArrowScale;
		const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("WhiteBrush");
		const FSlateResourceHandle Handle = WhiteBrush->GetRenderingResource();
		const FColor HaloColor(0, 0, 0, 70);
		const FColor OutlineColor(8, 8, 10, 255);
		const FColor FillColor(255, 255, 255, 255);
		auto MakeArrowVerts = [&](float Grow, const FColor& Color, TArray<FSlateVertex>& Verts, TArray<SlateIndex>& Indices)
		{
			const FVector2D Center = (Tip + Left + Right) / 3.f;
			auto GrowPt = [&](const FVector2D& P) { const FVector2D D = P - Center; return Center + D * (1.f + Grow / FMath::Max(1.f, D.Size())) ; };
			const FVector2D Pts[4] = { GrowPt(Tip), GrowPt(Left), GrowPt(Notch), GrowPt(Right) };
			const int32 Base = Verts.Num();
			const FSlateRenderTransform& RT = AllottedGeometry.GetAccumulatedRenderTransform();
			for (int32 k = 0; k < 4; ++k)
			{
				Verts.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(RT, FVector2f(Pts[k]), FVector2f(0.5f, 0.5f), Color));
			}
			const SlateIndex Tris[6] = { 0, 1, 2, 0, 2, 3 };
			for (int32 k = 0; k < 6; ++k)
			{
				Indices.Add(static_cast<SlateIndex>(Base + Tris[k]));
			}
		};
		TArray<FSlateVertex> Verts;
		TArray<SlateIndex> Indices;
		MakeArrowVerts(9.f, HaloColor, Verts, Indices);
		MakeArrowVerts(3.5f, OutlineColor, Verts, Indices);
		MakeArrowVerts(0.f, FillColor, Verts, Indices);
		FSlateDrawElement::MakeCustomVerts(OutDrawElements, LayerId + 6, Handle, Verts, Indices, nullptr, 0, 0);
	}

	const TCHAR* PlanetName = TEXT("Haven");
	if (Planet == ESkyburnProtocolPlanet::Homestead) PlanetName = TEXT("Homestead");
	if (Planet == ESkyburnProtocolPlanet::Ashwake) PlanetName = TEXT("Ashwake");
	FString HeaderSmall = TEXT("PLANET");
	FString HeaderBig = PlanetName;
	if (Zoom >= 0.09f)
	{
		HeaderSmall = PlanetName;
		HeaderSmall.ToUpperInline();
		float Best = TNumericLimits<float>::Max();
		if (Planet == ESkyburnProtocolPlanet::Haven)
		{
			const FDistrictLabel HavenDistricts[] = {
				{ FVector2D(1800.f, -2200.f), TEXT("Plaza") },
				{ FVector2D(2400.f, -2200.f), TEXT("Hangar") },
				{ FVector2D(2800.f, -600.f), TEXT("Neon Wake") },
				{ FVector2D(0.f, -2500.f), TEXT("Dock Row") },
				{ FVector2D(2200.f, -3600.f), TEXT("Gear Row") }
			};
			for (const FDistrictLabel& District : HavenDistricts)
			{
				const float Dist = FVector2D::Distance(Pan, District.World);
				if (Dist < Best) { Best = Dist; HeaderBig = District.Name; }
			}
		}
		else if (Planet == ESkyburnProtocolPlanet::Ashwake)
		{
			const FDistrictLabel AshDistricts[] = {
				{ FVector2D(1800.f, -400.f), TEXT("Town") },
				{ FVector2D(0.f, -8200.f), TEXT("Docks") },
				{ FVector2D(200.f, 8600.f), TEXT("Ridge") },
				{ FVector2D(-400.f, -2000.f), TEXT("Alleys") }
			};
			for (const FDistrictLabel& District : AshDistricts)
			{
				const float Dist = FVector2D::Distance(Pan, District.World);
				if (Dist < Best) { Best = Dist; HeaderBig = District.Name; }
			}
		}
		else
		{
			TArray<SkyburnProtocolWorld::FHomesteadPlotLayout> Plots;
			SkyburnProtocolWorld::GetHomesteadPlots(Plots);
			for (const SkyburnProtocolWorld::FHomesteadPlotLayout& Plot : Plots)
			{
				const float Dist = FVector2D::Distance(Pan, FVector2D(Plot.Location.X, Plot.Location.Y));
				if (Dist < Best) { Best = Dist; HeaderBig = Plot.DisplayName; }
			}
		}
	}
	DrawLabel(OutDrawElements, LayerId + 7, AllottedGeometry, FVector2D(28.f, 22.f), HeaderSmall, FLinearColor(1.f, 1.f, 1.f, 0.8f));
	FSlateDrawElement::MakeText(
		OutDrawElements,
		LayerId + 7,
		AllottedGeometry.ToPaintGeometry(FVector2f(360.f, 36.f), FSlateLayoutTransform(FVector2f(28.f, 40.f))),
		HeaderBig,
		FCoreStyle::GetDefaultFontStyle("BoldItalic", 28),
		ESlateDrawEffect::None,
		FLinearColor::White);
	DrawLabel(OutDrawElements, LayerId + 7, AllottedGeometry, FVector2D(View.X - 120.f, 24.f), bExpanded ? TEXT("EXPAND -") : TEXT("EXPAND +"), FLinearColor::White);
	if (bShowLegend)
	{
		DrawLabel(OutDrawElements, LayerId + 7, AllottedGeometry, FVector2D(View.X - 220.f, 52.f), TEXT("Hangar  Casino  Shop  Quest"), FLinearColor::White);
	}
	FSlateDrawElement::MakeBox(
		OutDrawElements,
		LayerId + 7,
		AllottedGeometry.ToPaintGeometry(FVector2f(View.X, 42.f), FSlateLayoutTransform(FVector2f(0.f, View.Y - 42.f))),
		FCoreStyle::Get().GetBrush("WhiteBrush"),
		ESlateDrawEffect::None,
		FLinearColor(0.04f, 0.05f, 0.06f, 0.94f));
	DrawLabel(OutDrawElements, LayerId + 8, AllottedGeometry, FVector2D(28.f, View.Y - 30.f), TEXT("[ESC] BACK    [MMB] ADD MARKER    [Wheel] SCALE    [LMB] SET WAYPOINT"), FLinearColor(0.92f, 0.92f, 0.9f));
	DrawLabel(OutDrawElements, LayerId + 5, AllottedGeometry, FVector2D(28.f, View.Y - 92.f), TEXT("Legend"), FLinearColor::White);
	DrawLabel(OutDrawElements, LayerId + 5, AllottedGeometry, FVector2D(28.f, View.Y - 70.f), TEXT("White arrow: you    Marks: places on this planet only"), FLinearColor(0.8f, 0.8f, 0.76f));
	DrawLabel(OutDrawElements, LayerId + 5, AllottedGeometry, FVector2D(28.f, View.Y - 48.f), TEXT("North is world +Y. Other planets stay on the star map."), FLinearColor(0.8f, 0.8f, 0.76f));
	return LayerId + 6;
}

FVector2D UPlanetMapWidget::MapToWorld(const FVector2D& Screen, const FVector2D& ViewSize) const
{
	return FVector2D(
		Pan.X + (Screen.X - ViewSize.X * 0.5f) / Zoom,
		Pan.Y - (Screen.Y - ViewSize.Y * 0.5f) / Zoom);
}

int32 UPlanetMapWidget::FindPoiAt(const FVector2D& Screen, const FVector2D& ViewSize) const
{
	int32 Best = INDEX_NONE;
	float BestDist = 16.f;
	for (int32 i = 0; i < Pois.Num(); ++i)
	{
		const float Dist = FVector2D::Distance(Screen, WorldToMap(Pois[i].World, ViewSize));
		if (Dist < BestDist)
		{
			BestDist = Dist;
			Best = i;
		}
	}
	return Best;
}

// The map uses UI-only input, so M and Escape never reach the player controller. Close it here.
static FReply SkyburnProtocolMapCloseKey(UPlanetMapWidget* Widget, APlayerController* PC, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (Key == EKeys::M || Key == EKeys::Escape)
	{
		if (ASkyburnProtocolPlayerController* MapPC = Cast<ASkyburnProtocolPlayerController>(PC))
		{
			if (MapPC->IsPlanetMapOpen())
			{
				if (Key == EKeys::Escape)
				{
					MapPC->ClosePanelsAndShowPause();
				}
				else
				{
					MapPC->TogglePlanetMap(*Key.ToString());
				}
			}
		}
		UE_LOG(LogTemp, Log, TEXT("PLANETMAP close key=%s"), *Key.ToString());
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

FReply UPlanetMapWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FReply Reply = SkyburnProtocolMapCloseKey(this, OwnerPC.Get(), InKeyEvent);
	return Reply.IsEventHandled() ? Reply : Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

FReply UPlanetMapWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FReply Reply = SkyburnProtocolMapCloseKey(this, OwnerPC.Get(), InKeyEvent);
	return Reply.IsEventHandled() ? Reply : Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

FReply UPlanetMapWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	const FVector2D Local = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	const FVector2D View = InGeometry.GetLocalSize();
	ASkyburnProtocolPlayerController* MapPC = Cast<ASkyburnProtocolPlayerController>(OwnerPC.Get());

	if (InMouseEvent.GetEffectingButton() == EKeys::MiddleMouseButton)
	{
		if (MapPC)
		{
			const FVector2D World = MapToWorld(Local, View);
			MapPC->PlaceOrTogglePing(FVector(World.X, World.Y, 80.f));
		}
		return FReply::Handled();
	}

	// Left and right both drag to pan and click to select a POI. Only middle mouse places a pin.
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton || InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		if (Local.X > View.X - 140.f && Local.Y < 48.f)
		{
			bExpanded = !bExpanded;
			Zoom = FMath::Clamp(Zoom * (bExpanded ? 0.7f : 1.4f), 0.004f, 0.25f);
			return FReply::Handled();
		}
		if (Local.X > View.X - 140.f && Local.Y < 80.f)
		{
			bShowLegend = !bShowLegend;
			return FReply::Handled();
		}
		bDragging = true;
		bDragMoved = false;
		LastMouse = InMouseEvent.GetScreenSpacePosition();
		return FReply::Handled().CaptureMouse(TakeWidget());
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UPlanetMapWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bDragging && (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton || InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton))
	{
		bDragging = false;
		if (!bDragMoved)
		{
			const FVector2D Local = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
			const int32 PoiIndex = FindPoiAt(Local, InGeometry.GetLocalSize());
			if (Pois.IsValidIndex(PoiIndex))
			{
				if (ASkyburnProtocolPlayerController* MapPC = Cast<ASkyburnProtocolPlayerController>(OwnerPC.Get()))
				{
					const FMapPoi& Poi = Pois[PoiIndex];
					MapPC->TogglePoiWaypoint(FVector(Poi.World.X, Poi.World.Y, 80.f), Poi.Label, FName(*Poi.Label));
				}
			}
		}
		return FReply::Handled().ReleaseMouseCapture();
	}
	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}

FReply UPlanetMapWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	HoverMouse = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	const int32 HoverIndex = FindPoiAt(HoverMouse, InGeometry.GetLocalSize());
	HoverLabel = Pois.IsValidIndex(HoverIndex) ? Pois[HoverIndex].Label : FString();

	if (bDragging)
	{
		const FVector2D Now = InMouseEvent.GetScreenSpacePosition();
		const FVector2D Delta = Now - LastMouse;
		if (Delta.SizeSquared() > 9.f)
		{
			bDragMoved = true;
		}
		LastMouse = Now;
		Pan.X -= Delta.X / Zoom;
		Pan.Y += Delta.Y / Zoom;
		return FReply::Handled();
	}
	return FReply::Handled();
}

FReply UPlanetMapWidget::NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Zoom = FMath::Clamp(Zoom * (InMouseEvent.GetWheelDelta() > 0.f ? 1.12f : 0.89f), 0.004f, 0.25f);
	return FReply::Handled();
}
