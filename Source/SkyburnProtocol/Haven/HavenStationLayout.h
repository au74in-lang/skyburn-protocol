// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Haven/HavenTypes.h"

class SKYBURNPROTOCOL_API FHavenStationLayout
{
public:
	static const TArray<FHavenStationRow>& GetRows();
	static void Reload();

private:
	static void EnsureLoaded();
	static void LoadDefaults();
	static bool LoadCsv();
	static TArray<FHavenStationRow> Rows;
	static bool bLoaded;
};
