// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Framework/SkyburnProtocolGameMode.h"
#include "HavenGameMode.generated.h"

/** Spawn planet and the only safe zone. No combat. Casino, cosmetics, quests. */
class APlayerController;

UCLASS()
class SKYBURNPROTOCOL_API AHavenGameMode : public ASkyburnProtocolGameMode
{
	GENERATED_BODY()

public:
	AHavenGameMode();

	static constexpr int32 HavenMaxPlayers = 25;

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// Registry is rebuilt from the authored pad markers in L_Haven_Island.
	UFUNCTION(BlueprintCallable, Category = "Haven|Pads")
	void RefreshPadRegistry();

	UFUNCTION(BlueprintPure, Category = "Haven|Pads")
	bool GetPadLocation(FName PadId, FVector& OutLocation) const;

	UFUNCTION(BlueprintCallable, Category = "Haven|Pads")
	bool RespawnPlayerShipOnPad(APlayerController* Player, FName PadId);

	bool GetSpawnPad(FName RequestedPad, FVector& OutLocation, FName& OutPadId);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Haven|Pads")
	TMap<FName, FVector> PadRegistry;

protected:
	virtual void ConfigurePlanetRules() override;

private:
	void CacheCircularHangarGate();
	void UpdateCircularHangarGate(float DeltaSeconds);

	TWeakObjectPtr<AActor> GateLeafLeft;
	TWeakObjectPtr<AActor> GateLeafRight;
	float GateOpenAlpha = 1.f;
};
