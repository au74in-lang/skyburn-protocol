// Copyright Skyburn Protocol. All Rights Reserved.

#include "Planets/Homestead/HomesteadGameMode.h"

AHomesteadGameMode::AHomesteadGameMode()
{
	Planet = ESkyburnProtocolPlanet::Homestead;
	bCombatEnabled = true;
	bSafeZone = false;
}

void AHomesteadGameMode::ConfigurePlanetRules()
{
	Planet = ESkyburnProtocolPlanet::Homestead;
	bCombatEnabled = true;
	bSafeZone = false;
}
