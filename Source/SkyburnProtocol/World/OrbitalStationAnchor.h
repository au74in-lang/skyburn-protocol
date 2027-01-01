// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/SkyburnProtocolTypes.h"
#include "OrbitalStationAnchor.generated.h"

class UStaticMeshComponent;

/** Sky anchor above a Homestead plot. Loot/Economy attaches T3/T4 stations here. */
UCLASS()
class SKYBURNPROTOCOL_API AOrbitalStationAnchor : public AActor
{
	GENERATED_BODY()

public:
	AOrbitalStationAnchor();

	UFUNCTION(BlueprintCallable, Category = "World|Homestead")
	void Configure(FName InPlotId, ESkyburnProtocolHomeTier InMinTier);

	UFUNCTION(BlueprintCallable, Category = "World|Homestead")
	static AOrbitalStationAnchor* FindForPlot(const UObject* WorldContext, FName PlotId);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World|Homestead")
	FName PlotId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World|Homestead")
	ESkyburnProtocolHomeTier MinHomeTier = ESkyburnProtocolHomeTier::T3;

protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Beacon;
};
