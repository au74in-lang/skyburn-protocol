// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/SkyburnProtocolTypes.h"
#include "PlanetMapWidget.generated.h"

class APlayerController;

/** Full-screen map of the current planet only. Star map stays separate. */
UCLASS()
class SKYBURNPROTOCOL_API UPlanetMapWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	void RefreshForCurrentPlanet(APlayerController* PC);

protected:
	struct FMapPoi
	{
		FVector2D World = FVector2D::ZeroVector;
		FString Label;
		FLinearColor Color = FLinearColor::White;
	};

	void RebuildPois();
	void RebuildFootprints();
	FVector2D WorldToMap(const FVector2D& World, const FVector2D& ViewSize) const;
	void DrawLabel(FSlateWindowElementList& OutDrawElements, int32 LayerId, const FGeometry& Geo, const FVector2D& Pos, const FString& Text, const FLinearColor& Color) const;
	void DrawGlyph(FSlateWindowElementList& OutDrawElements, int32 LayerId, const FGeometry& Geo, const FVector2D& Pos, const FString& Glyph, const FLinearColor& Badge) const;

	TWeakObjectPtr<APlayerController> OwnerPC;
	ESkyburnProtocolPlanet Planet = ESkyburnProtocolPlanet::Haven;
	TArray<FMapPoi> Pois;
	struct FMapFootprint
	{
		FVector2D Center = FVector2D::ZeroVector;
		FVector2D Extent = FVector2D::ZeroVector;
		bool bRoad = false;
	};
	TArray<FMapFootprint> Footprints;
	bool bShowLegend = false;
	bool bExpanded = false;
	FVector2D MapToWorld(const FVector2D& Screen, const FVector2D& ViewSize) const;
	int32 FindPoiAt(const FVector2D& Screen, const FVector2D& ViewSize) const;

	FVector2D Pan = FVector2D::ZeroVector;
	float Zoom = 0.035f;
	bool bDragging = false;
	bool bDragMoved = false;
	FVector2D LastMouse = FVector2D::ZeroVector;
	FVector2D HoverMouse = FVector2D::ZeroVector;
	FString HoverLabel;
};
