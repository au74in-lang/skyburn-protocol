// Copyright Driftwake. All Rights Reserved.

#include "Planets/Homestead/HomesteadGameMode.h"

AHomesteadGameMode::AHomesteadGameMode()
{
	Planet = EDriftwakePlanet::Homestead;
	bCombatEnabled = true;
	bSafeZone = false;
}

void AHomesteadGameMode::ConfigurePlanetRules()
{
	Planet = EDriftwakePlanet::Homestead;
	bCombatEnabled = true;
	bSafeZone = false;
}
