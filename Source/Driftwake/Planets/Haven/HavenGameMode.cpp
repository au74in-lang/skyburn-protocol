// Copyright Driftwake. All Rights Reserved.

#include "Planets/Haven/HavenGameMode.h"

AHavenGameMode::AHavenGameMode()
{
	Planet = EDriftwakePlanet::Haven;
	bCombatEnabled = false;
	bSafeZone = true;
}

void AHavenGameMode::ConfigurePlanetRules()
{
	Planet = EDriftwakePlanet::Haven;
	bCombatEnabled = false;
	bSafeZone = true;
}
