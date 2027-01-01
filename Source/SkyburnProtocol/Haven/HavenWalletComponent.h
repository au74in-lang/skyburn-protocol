// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/SkyburnProtocolTypes.h"
#include "HavenWalletComponent.generated.h"

class ASkyburnProtocolPlayerState;

/** Lightweight scrip wallet for Haven casino play. Daily wager cap resets at 00:00 UTC. */
UCLASS(ClassGroup = (Haven), meta = (BlueprintSpawnableComponent))
class SKYBURNPROTOCOL_API UHavenWalletComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHavenWalletComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	static UHavenWalletComponent* FindOrAdd(ASkyburnProtocolPlayerState* PlayerState);

	UFUNCTION(BlueprintCallable, Category = "Haven")
	int32 GetScrip() const;

	UFUNCTION(BlueprintCallable, Category = "Haven")
	int32 GetDailyWagered() const;

	UFUNCTION(BlueprintCallable, Category = "Haven")
	int32 GetDailyWagerRemaining() const;

	/** Spends scrip and counts it toward the daily wager cap. Amount must be a chip step for that game. */
	bool TryWager(int32 Amount, FText& OutError, ESkyburnProtocolCasinoGame Game, int32 AlreadyOnThisPlay = 0);

	/** Refunds a wager that never locked, and rolls back the daily total. */
	void RefundWager(int32 Amount);

	void CreditWin(int32 Amount);

	FText DescribeCapBlock(int32 Amount) const;

protected:
	void RefreshUtcDay();
	ASkyburnProtocolPlayerState* GetPS() const;

	UPROPERTY(Replicated, VisibleAnywhere, Category = "Haven")
	int32 DailyWagered = 0;

	UPROPERTY(Replicated, VisibleAnywhere, Category = "Haven")
	int32 UtcDayStamp = 0;
};
