// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Framework/DriftwakeGameMode.h"
#include "HavenGameMode.generated.h"

/** Spawn planet and the only safe zone. No combat. Casino, cosmetics, quests. */
UCLASS()
class DRIFTWAKE_API AHavenGameMode : public ADriftwakeGameMode
{
	GENERATED_BODY()

public:
	AHavenGameMode();

protected:
	virtual void ConfigurePlanetRules() override;
};
