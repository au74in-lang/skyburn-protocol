// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Haven/HavenTypes.h"
#include "HavenQuestStateComponent.generated.h"

class ASkyburnProtocolPlayerState;

UCLASS(ClassGroup = (Haven), meta = (BlueprintSpawnableComponent))
class SKYBURNPROTOCOL_API UHavenQuestStateComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHavenQuestStateComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	static UHavenQuestStateComponent* FindOrAdd(ASkyburnProtocolPlayerState* PlayerState);

	bool AcceptQuest(FName QuestId, FText& OutMessage);
	bool TrackQuest(FName QuestId, FText& OutMessage);
	bool AbandonQuest(FName QuestId, FText& OutMessage);

	const TArray<FHavenQuestRuntime>& GetRuntime() const { return Runtime; }
	FName GetTrackedQuestId() const;
	const FHavenQuestRuntime* FindRuntime(FName QuestId) const;
	bool IsStoryIntroDone() const;

protected:
	FHavenQuestRuntime* FindRuntimeMutable(FName QuestId);
	void EnsureRuntime();
	ASkyburnProtocolPlayerState* GetPS() const;

	UPROPERTY(Replicated)
	TArray<FHavenQuestRuntime> Runtime;
};
