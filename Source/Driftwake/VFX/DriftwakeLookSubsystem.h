// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "VFX/DriftwakeLookTypes.h"
#include "DriftwakeLookSubsystem.generated.h"

/**
 * Applies Driftwake planet grade and quality CVars after the world starts.
 * Missing LUT assets are skipped. Greybox Play still works.
 */
UCLASS()
class DRIFTWAKE_API UDriftwakeLookSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "Driftwake|Look")
	void RefreshLook();

protected:
	void HandleRefresh();

	FTimerHandle RefreshHandle;
	EDriftwakePlanet AppliedPlanet = EDriftwakePlanet::Haven;
	bool bAppliedOnce = false;
};
