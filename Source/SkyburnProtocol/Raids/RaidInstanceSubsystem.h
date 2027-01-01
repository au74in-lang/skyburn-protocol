// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Core/SkyburnProtocolTypes.h"
#include "RaidInstanceSubsystem.generated.h"

class APlayerController;
class ARaidSessionActor;

/**
 * Each Ashwake trip is a new instance with a fresh loot seed.
 * Dying locks the player out of that instance.
 */
UCLASS()
class SKYBURNPROTOCOL_API URaidInstanceSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	void BeginNewInstance();
	ARaidSessionActor* GetSessionActor() const { return SessionActor.Get(); }

	int32 GetInstanceId() const;
	int32 GetLootSeed() const;
	float GetClockRemaining() const;
	bool IsInstanceClosed() const;

	void LockOutPlayer(APlayerController* Controller);
	bool IsPlayerLockedOut(const APlayerController* Controller) const;

	void MarkExtracted(APlayerController* Controller);
	bool HasExtracted(const APlayerController* Controller) const;
	void MarkExtractReady(APlayerController* Controller);
	bool IsExtractReady(const APlayerController* Controller) const;

	FSkyburnProtocolItemStack RollOneItem(bool bRich) const;
	TArray<FSkyburnProtocolItemStack> RollCrateContents(bool bRich, int32 Count) const;

	void CompleteExtraction(APlayerController* Controller);

protected:
	FString PlayerKey(const APlayerController* Controller) const;
	ESkyburnProtocolRaidRarity RollRarity(FRandomStream& Stream, bool bRich) const;
	FName PickItemForRarity(FRandomStream& Stream, ESkyburnProtocolRaidRarity Rarity, bool bGear) const;

	UPROPERTY()
	TWeakObjectPtr<ARaidSessionActor> SessionActor;

	TSet<FString> LockedOutPlayers;
	TSet<FString> ExtractedPlayers;
	TSet<FString> ExtractReadyPlayers;

	int32 LocalInstanceId = 0;
	int32 LocalLootSeed = 1;
	bool bInstanceStarted = false;
};
