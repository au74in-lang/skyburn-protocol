// Copyright Skyburn Protocol. All Rights Reserved.

#include "Haven/HavenQuestStateComponent.h"
#include "Haven/HavenQuestCatalog.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Net/UnrealNetwork.h"

UHavenQuestStateComponent::UHavenQuestStateComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UHavenQuestStateComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UHavenQuestStateComponent, Runtime);
}

UHavenQuestStateComponent* UHavenQuestStateComponent::FindOrAdd(ASkyburnProtocolPlayerState* PlayerState)
{
	if (!PlayerState)
	{
		return nullptr;
	}
	if (UHavenQuestStateComponent* Existing = PlayerState->FindComponentByClass<UHavenQuestStateComponent>())
	{
		Existing->EnsureRuntime();
		return Existing;
	}
	UHavenQuestStateComponent* Created = NewObject<UHavenQuestStateComponent>(PlayerState, TEXT("HavenQuests"));
	Created->RegisterComponent();
	PlayerState->AddInstanceComponent(Created);
	Created->EnsureRuntime();
	return Created;
}

ASkyburnProtocolPlayerState* UHavenQuestStateComponent::GetPS() const
{
	return Cast<ASkyburnProtocolPlayerState>(GetOwner());
}

void UHavenQuestStateComponent::EnsureRuntime()
{
	for (const FHavenQuestDef& Def : FHavenQuestCatalog::GetQuests())
	{
		if (!FindRuntime(Def.QuestId))
		{
			FHavenQuestRuntime Row;
			Row.QuestId = Def.QuestId;
			Runtime.Add(Row);
		}
	}
}

const FHavenQuestRuntime* UHavenQuestStateComponent::FindRuntime(FName QuestId) const
{
	return Runtime.FindByPredicate([QuestId](const FHavenQuestRuntime& Row) { return Row.QuestId == QuestId; });
}

FHavenQuestRuntime* UHavenQuestStateComponent::FindRuntimeMutable(FName QuestId)
{
	return Runtime.FindByPredicate([QuestId](const FHavenQuestRuntime& Row) { return Row.QuestId == QuestId; });
}

FName UHavenQuestStateComponent::GetTrackedQuestId() const
{
	for (const FHavenQuestRuntime& Row : Runtime)
	{
		if (Row.bTracked && Row.bAccepted && !Row.bAbandoned)
		{
			return Row.QuestId;
		}
	}
	return NAME_None;
}

bool UHavenQuestStateComponent::IsStoryIntroDone() const
{
	const FHavenQuestRuntime* ArmUp = FindRuntime(TEXT("arm-up"));
	return ArmUp && ArmUp->bAccepted;
}

bool UHavenQuestStateComponent::AcceptQuest(FName QuestId, FText& OutMessage)
{
	EnsureRuntime();
	const FHavenQuestDef* Def = FHavenQuestCatalog::Find(QuestId);
	FHavenQuestRuntime* Row = FindRuntimeMutable(QuestId);
	if (!Def || !Row)
	{
		OutMessage = FText::FromString(TEXT("Unknown quest."));
		return false;
	}
	if (Row->bAccepted && !Row->bAbandoned)
	{
		OutMessage = FText::FromString(TEXT("Already accepted."));
		return false;
	}

	if (Def->Kind == EHavenQuestKind::Daily)
	{
		if (!IsStoryIntroDone())
		{
			OutMessage = FText::FromString(TEXT("Daily slips unlock after Arm up."));
			return false;
		}
		for (const FHavenQuestRuntime& Other : Runtime)
		{
			const FHavenQuestDef* OtherDef = FHavenQuestCatalog::Find(Other.QuestId);
			if (OtherDef && OtherDef->Kind == EHavenQuestKind::Daily && Other.bAccepted && !Other.bAbandoned && Other.QuestId != QuestId)
			{
				OutMessage = FText::FromString(TEXT("One daily at a time. Abandon the current daily first."));
				return false;
			}
		}
	}
	if (Def->Kind == EHavenQuestKind::Weekly)
	{
		for (const FHavenQuestRuntime& Other : Runtime)
		{
			const FHavenQuestDef* OtherDef = FHavenQuestCatalog::Find(Other.QuestId);
			if (OtherDef && OtherDef->Kind == EHavenQuestKind::Weekly && Other.bAccepted && !Other.bAbandoned && Other.QuestId != QuestId)
			{
				OutMessage = FText::FromString(TEXT("One weekly at a time. Abandon the current weekly first."));
				return false;
			}
		}
	}

	Row->bAccepted = true;
	Row->bAbandoned = false;
	Row->bTracked = true;
	for (FHavenQuestRuntime& Other : Runtime)
	{
		if (Other.QuestId != QuestId)
		{
			Other.bTracked = false;
		}
	}
	OutMessage = FText::FromString(FString::Printf(TEXT("Accepted: %s"), *Def->Title));
	return true;
}

bool UHavenQuestStateComponent::TrackQuest(FName QuestId, FText& OutMessage)
{
	EnsureRuntime();
	FHavenQuestRuntime* Row = FindRuntimeMutable(QuestId);
	if (!Row || !Row->bAccepted || Row->bAbandoned)
	{
		OutMessage = FText::FromString(TEXT("Accept the quest before tracking it."));
		return false;
	}
	for (FHavenQuestRuntime& Other : Runtime)
	{
		Other.bTracked = Other.QuestId == QuestId;
	}
	const FHavenQuestDef* Def = FHavenQuestCatalog::Find(QuestId);
	OutMessage = FText::FromString(FString::Printf(TEXT("Tracking: %s"), Def ? *Def->Title : *QuestId.ToString()));
	return true;
}

bool UHavenQuestStateComponent::AbandonQuest(FName QuestId, FText& OutMessage)
{
	EnsureRuntime();
	FHavenQuestRuntime* Row = FindRuntimeMutable(QuestId);
	if (!Row || !Row->bAccepted || Row->bAbandoned)
	{
		OutMessage = FText::FromString(TEXT("That quest is not active."));
		return false;
	}
	Row->bAbandoned = true;
	Row->bAccepted = false;
	Row->bTracked = false;
	Row->Progress = 0;
	const FHavenQuestDef* Def = FHavenQuestCatalog::Find(QuestId);
	OutMessage = FText::FromString(FString::Printf(TEXT("Abandoned: %s"), Def ? *Def->Title : *QuestId.ToString()));
	return true;
}
