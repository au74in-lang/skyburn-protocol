// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Framework/SkyburnProtocolGameMode.h"
#include "HavenGameMode.generated.h"

/** Spawn planet and the only safe zone. No combat. Casino, cosmetics, quests. */
UCLASS()
class SKYBURNPROTOCOL_API AHavenGameMode : public ASkyburnProtocolGameMode
{
	GENERATED_BODY()

public:
	AHavenGameMode();

protected:
	virtual void ConfigurePlanetRules() override;
};
