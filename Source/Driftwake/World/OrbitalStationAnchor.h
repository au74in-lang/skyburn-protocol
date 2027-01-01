// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/DriftwakeTypes.h"
#include "OrbitalStationAnchor.generated.h"

class UStaticMeshComponent;

/** Sky anchor above a Homestead plot. Loot/Economy attaches T3/T4 stations here. */
UCLASS()
class DRIFTWAKE_API AOrbitalStationAnchor : public AActor
{
	GENERATED_BODY()

public:
	AOrbitalStationAnchor();

	UFUNCTION(BlueprintCallable, Category = "World|Homestead")
	void Configure(FName InPlotId, EDriftwakeHomeTier InMinTier);

	UFUNCTION(BlueprintCallable, Category = "World|Homestead")
	static AOrbitalStationAnchor* FindForPlot(const UObject* WorldContext, FName PlotId);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World|Homestead")
	FName PlotId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World|Homestead")
	EDriftwakeHomeTier MinHomeTier = EDriftwakeHomeTier::T3;

protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Beacon;
};
