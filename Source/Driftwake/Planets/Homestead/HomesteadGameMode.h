// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Framework/DriftwakeGameMode.h"
#include "HomesteadGameMode.generated.h"

/** Housing planet. Plots, research, business income. Can be raided. */
UCLASS()
class DRIFTWAKE_API AHomesteadGameMode : public ADriftwakeGameMode
{
	GENERATED_BODY()

public:
	AHomesteadGameMode();

protected:
	virtual void ConfigurePlanetRules() override;
};
