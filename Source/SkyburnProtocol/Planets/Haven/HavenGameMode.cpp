// Copyright Skyburn Protocol. All Rights Reserved.

#include "Planets/Haven/HavenGameMode.h"

AHavenGameMode::AHavenGameMode()
{
	Planet = ESkyburnProtocolPlanet::Haven;
	bCombatEnabled = false;
	bSafeZone = true;
}

void AHavenGameMode::ConfigurePlanetRules()
{
	Planet = ESkyburnProtocolPlanet::Haven;
	bCombatEnabled = false;
	bSafeZone = true;
}
