// Copyright Skyburn Protocol. All Rights Reserved.

#include "Haven/HavenQuestCatalog.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

TArray<FHavenQuestDef> FHavenQuestCatalog::Quests;
bool FHavenQuestCatalog::bLoaded = false;

static FHavenQuestDef MakeQuest(const TCHAR* Id, const TCHAR* Title, EHavenQuestKind Kind, int32 Order, const TCHAR* Giver, int32 Goal, int32 Reward, const TCHAR* Summary)
{
	FHavenQuestDef Def;
	Def.QuestId = FName(Id);
	Def.Title = Title;
	Def.Kind = Kind;
	Def.Order = Order;
	Def.Giver = Giver;
	Def.Goal = Goal;
	Def.RewardScrip = Reward;
	Def.Summary = Summary;
	return Def;
}

void FHavenQuestCatalog::LoadDefaults()
{
	Quests.Reset();
	Quests.Add(MakeQuest(TEXT("leave-skiff"), TEXT("Leave on the Loan Skiff"), EHavenQuestKind::Story, 1, TEXT("Mira Quill"), 1, 15, TEXT("Walk to the east hangars, board the Loan Skiff, and lift.")));
	Quests.Add(MakeQuest(TEXT("arm-up"), TEXT("Arm up"), EHavenQuestKind::Story, 2, TEXT("Mira Quill"), 1, 40, TEXT("Extract a weapon and an armor kit from Ashwake.")));
	Quests.Add(MakeQuest(TEXT("wafers"), TEXT("Two nav wafers"), EHavenQuestKind::Story, 3, TEXT("Mira Quill"), 2, 70, TEXT("Extract two nav wafers from a raid.")));
	Quests.Add(MakeQuest(TEXT("raiders"), TEXT("Clear four Skyburns"), EHavenQuestKind::Story, 4, TEXT("Mira Quill"), 4, 85, TEXT("Clear four Skyburns on Ashwake. No fighting on Haven.")));
	Quests.Add(MakeQuest(TEXT("plates"), TEXT("Three hull plates"), EHavenQuestKind::Story, 5, TEXT("Mira Quill"), 3, 65, TEXT("Extract three hull plates.")));
	Quests.Add(MakeQuest(TEXT("bank-hold"), TEXT("Bank the hold"), EHavenQuestKind::Story, 6, TEXT("Orrin Bell"), 1, 30, TEXT("Stow cargo, fly to Homestead, and deposit at the stash. Haven does not bank cargo.")));
	Quests.Add(MakeQuest(TEXT("plot"), TEXT("Claim a plot"), EHavenQuestKind::Story, 7, TEXT("Orrin Bell"), 1, 55, TEXT("Claim a Homestead plot.")));
	Quests.Add(MakeQuest(TEXT("ship"), TEXT("Buy a real ship"), EHavenQuestKind::Story, 8, TEXT("Orrin Bell"), 1, 40, TEXT("Buy a ship at the Homestead ship shop.")));
	Quests.Add(MakeQuest(TEXT("relic"), TEXT("A drift relic"), EHavenQuestKind::Story, 9, TEXT("Orrin Bell"), 1, 120, TEXT("Extract one drift relic.")));
	Quests.Add(MakeQuest(TEXT("homestead"), TEXT("Hold the homestead"), EHavenQuestKind::Story, 10, TEXT("Orrin Bell"), 1, 95, TEXT("Own a plot and drive off a raid.")));

	Quests.Add(MakeQuest(TEXT("daily-ashwake"), TEXT("Ashwake run"), EHavenQuestKind::Daily, 1, TEXT("Relay"), 1, 35, TEXT("Extract from Ashwake once. Resets 00:00 UTC.")));
	Quests.Add(MakeQuest(TEXT("daily-wafers"), TEXT("Wafer haul"), EHavenQuestKind::Daily, 2, TEXT("Relay"), 2, 40, TEXT("Extract 2 nav wafers.")));
	Quests.Add(MakeQuest(TEXT("daily-skyburns"), TEXT("Skyburn sweep"), EHavenQuestKind::Daily, 3, TEXT("Relay"), 4, 45, TEXT("4 Skyburn kills on Ashwake.")));
	Quests.Add(MakeQuest(TEXT("daily-landing"), TEXT("Clean landing"), EHavenQuestKind::Daily, 4, TEXT("Relay"), 1, 20, TEXT("Land on a Haven hangar pad after an extract.")));

	Quests.Add(MakeQuest(TEXT("weekly-watch"), TEXT("Homestead watch"), EHavenQuestKind::Weekly, 1, TEXT("Orrin Bell"), 1, 90, TEXT("Drive off one raid on your plot. Resets Monday 00:00 UTC.")));
	Quests.Add(MakeQuest(TEXT("weekly-relic"), TEXT("Relic week"), EHavenQuestKind::Weekly, 2, TEXT("Orrin Bell"), 1, 110, TEXT("Extract 1 drift relic.")));
	Quests.Add(MakeQuest(TEXT("weekly-cargo"), TEXT("Cargo week"), EHavenQuestKind::Weekly, 3, TEXT("Orrin Bell"), 8, 70, TEXT("Deposit 8 extracted items at Homestead stash.")));
	Quests.Add(MakeQuest(TEXT("weekly-hull"), TEXT("Hull week"), EHavenQuestKind::Weekly, 4, TEXT("Orrin Bell"), 6, 65, TEXT("Extract 6 hull plating.")));
}

bool FHavenQuestCatalog::LoadJson()
{
	const FString Path = FPaths::ProjectContentDir() / TEXT("Data/HavenQuests.json");
	FString JsonText;
	if (!FFileHelper::LoadFileToString(JsonText, *Path))
	{
		return false;
	}

	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		return false;
	}

	const TArray<TSharedPtr<FJsonValue>>* Array = nullptr;
	if (!Root->TryGetArrayField(TEXT("quests"), Array) || !Array)
	{
		return false;
	}

	TArray<FHavenQuestDef> Loaded;
	for (const TSharedPtr<FJsonValue>& Value : *Array)
	{
		const TSharedPtr<FJsonObject> Obj = Value.IsValid() ? Value->AsObject() : nullptr;
		if (!Obj.IsValid())
		{
			continue;
		}
		FHavenQuestDef Def;
		Def.QuestId = FName(*Obj->GetStringField(TEXT("id")));
		Def.Title = Obj->GetStringField(TEXT("title"));
		const FString Kind = Obj->GetStringField(TEXT("kind"));
		Def.Kind = Kind.Equals(TEXT("daily"), ESearchCase::IgnoreCase) ? EHavenQuestKind::Daily
			: Kind.Equals(TEXT("weekly"), ESearchCase::IgnoreCase) ? EHavenQuestKind::Weekly
			: EHavenQuestKind::Story;
		Def.Order = Obj->HasField(TEXT("order")) ? static_cast<int32>(Obj->GetNumberField(TEXT("order"))) : 0;
		Def.Giver = Obj->HasField(TEXT("giver")) ? Obj->GetStringField(TEXT("giver")) : FString();
		Def.Goal = Obj->HasField(TEXT("goal")) ? static_cast<int32>(Obj->GetNumberField(TEXT("goal"))) : 1;
		Def.RewardScrip = Obj->HasField(TEXT("reward")) ? static_cast<int32>(Obj->GetNumberField(TEXT("reward"))) : 0;
		Def.Summary = Obj->HasField(TEXT("summary")) ? Obj->GetStringField(TEXT("summary")) : FString();
		if (!Def.QuestId.IsNone())
		{
			Loaded.Add(Def);
		}
	}

	if (Loaded.Num() == 0)
	{
		return false;
	}
	Quests = MoveTemp(Loaded);
	return true;
}

void FHavenQuestCatalog::EnsureLoaded()
{
	if (bLoaded)
	{
		return;
	}
	bLoaded = true;
	if (!LoadJson())
	{
		LoadDefaults();
	}
}

const TArray<FHavenQuestDef>& FHavenQuestCatalog::GetQuests()
{
	EnsureLoaded();
	return Quests;
}

const FHavenQuestDef* FHavenQuestCatalog::Find(FName QuestId)
{
	EnsureLoaded();
	return Quests.FindByPredicate([QuestId](const FHavenQuestDef& Def) { return Def.QuestId == QuestId; });
}

void FHavenQuestCatalog::Reload()
{
	bLoaded = false;
	EnsureLoaded();
}
