// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Haven/HavenTypes.h"

class SKYBURNPROTOCOL_API FHavenQuestCatalog
{
public:
	static const TArray<FHavenQuestDef>& GetQuests();
	static const FHavenQuestDef* Find(FName QuestId);
	static void Reload();

private:
	static void EnsureLoaded();
	static void LoadDefaults();
	static bool LoadJson();
	static TArray<FHavenQuestDef> Quests;
	static bool bLoaded;
};
