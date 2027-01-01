// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "VFX/SkyburnProtocolLookTypes.h"
#include "SkyburnProtocolLookSubsystem.generated.h"

/**
 * Applies SkyburnProtocol planet grade and quality CVars after the world starts.
 * Missing LUT assets are skipped. Greybox Play still works.
 */
UCLASS()
class SKYBURNPROTOCOL_API USkyburnProtocolLookSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol|Look")
	void RefreshLook();

protected:
	void HandleRefresh();

	FTimerHandle RefreshHandle;
	ESkyburnProtocolPlanet AppliedPlanet = ESkyburnProtocolPlanet::Haven;
	bool bAppliedOnce = false;
};
