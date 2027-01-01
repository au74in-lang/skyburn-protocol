// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WorldSiteMarker.generated.h"

class UStaticMeshComponent;
class USplineComponent;
class UTextRenderComponent;

UENUM(BlueprintType)
enum class ESkyburnProtocolWorldSiteKind : uint8
{
	Generic,
	LandingPad,
	Hangar,
	Casino,
	CosmeticsShop,
	QuestNpc,
	VaultSite,
	ExtractPad,
	CoverShelf,
	OrbitalAnchor,
	SearchlightRoute,
	PlotPad
};

/** Named world site other teams can find by MarkerId. World owns placement. */
UCLASS()
class SKYBURNPROTOCOL_API AWorldSiteMarker : public AActor
{
	GENERATED_BODY()

public:
	AWorldSiteMarker();

	UFUNCTION(BlueprintCallable, Category = "World")
	void Configure(FName InMarkerId, ESkyburnProtocolWorldSiteKind InKind, const FLinearColor& Color, const FVector& Scale);

	UFUNCTION(BlueprintCallable, Category = "World")
	static AWorldSiteMarker* FindById(const UObject* WorldContext, FName MarkerId);

	UFUNCTION(BlueprintCallable, Category = "World")
	static void FindByKind(const UObject* WorldContext, ESkyburnProtocolWorldSiteKind Kind, TArray<AWorldSiteMarker*>& OutMarkers);

	/** World marker location, or Fallback when that marker is not in the level yet. */
	UFUNCTION(BlueprintCallable, Category = "World")
	static FVector LocationOr(const UObject* WorldContext, FName MarkerId, const FVector& Fallback, float ZOffset = 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World")
	FName MarkerId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World")
	ESkyburnProtocolWorldSiteKind Kind = ESkyburnProtocolWorldSiteKind::Generic;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World")
	FName PlotId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World")
	int32 PlotPrice = 0;

protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Mesh;
};
