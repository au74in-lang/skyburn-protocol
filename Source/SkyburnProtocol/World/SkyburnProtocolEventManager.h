// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/SkyburnProtocolTypes.h"
#include "SkyburnProtocolEventManager.generated.h"

USTRUCT(BlueprintType)
struct FSkyburnProtocolWorldEventDef
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event")
	FName EventId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event")
	FText Detail;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event")
	float DurationSeconds = 90.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event")
	float RadiusCm = 20000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event")
	bool bSpawnRaiders = false;
};

/** Server-authoritative world events. Never starts a live event on Haven unless debug asks. */
UCLASS()
class SKYBURNPROTOCOL_API ASkyburnProtocolEventManager : public AActor
{
	GENERATED_BODY()

public:
	ASkyburnProtocolEventManager();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	static ASkyburnProtocolEventManager* Get(const UObject* WorldContext);
	static ASkyburnProtocolEventManager* EnsureInWorld(UWorld* World);

	bool StartEvent(FName EventId, bool bDebugTest);
	void EndEvent();

	UFUNCTION(BlueprintCallable, Category = "Event")
	bool IsEventActive() const { return bEventActive; }

	FName GetActiveEventId() const { return ActiveEventId; }
	FText GetActiveTitle() const { return ActiveTitle; }
	FVector GetAnnouncedLocation() const { return AnnouncedLocation; }
	float GetAnnouncedRadius() const { return AnnouncedRadius; }
	float GetTimeRemaining() const { return TimeRemaining; }
	bool IsDebugTest() const { return bDebugTest; }
	bool IsLocalFight() const { return bLocalFight; }

	UPROPERTY(EditAnywhere, Category = "Event")
	float StartIntervalSeconds = 75.f;

	UPROPERTY(EditAnywhere, Category = "Event")
	TArray<FSkyburnProtocolWorldEventDef> EventDefs;

protected:
	void BuildDefaultDefs();
	const FSkyburnProtocolWorldEventDef* FindDef(FName EventId) const;
	FVector PickLocation(const FSkyburnProtocolWorldEventDef& Def) const;
	void Announce(const FText& Message);
	void SpawnRaidParty();
	void ClearRaidParty();
	ESkyburnProtocolPlanet CurrentPlanet() const;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Event")
	bool bEventActive = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Event")
	FName ActiveEventId = NAME_None;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Event")
	FText ActiveTitle;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Event")
	FVector AnnouncedLocation = FVector::ZeroVector;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Event")
	float AnnouncedRadius = 20000.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Event")
	float TimeRemaining = 0.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Event")
	bool bDebugTest = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Event")
	bool bLocalFight = false;

	float IntervalRemaining = 20.f;
	int32 NextDefIndex = 0;

	UPROPERTY()
	TArray<TWeakObjectPtr<AActor>> SpawnedRaiders;
};
