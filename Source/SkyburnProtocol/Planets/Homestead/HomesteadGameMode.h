// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Framework/SkyburnProtocolGameMode.h"
#include "HomesteadGameMode.generated.h"

/** Housing planet. Plots, research, business income. Can be raided. */
UCLASS()
class SKYBURNPROTOCOL_API AHomesteadGameMode : public ASkyburnProtocolGameMode
{
	GENERATED_BODY()

public:
	AHomesteadGameMode();

protected:
	virtual void ConfigurePlanetRules() override;
};
