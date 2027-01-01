// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HavenChipBagComponent.generated.h"

class ASkyburnProtocolPlayerState;

USTRUCT(BlueprintType)
struct FHavenChipStack
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	int32 Denomination = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haven")
	int32 Count = 0;
};

/** Physical casino chips. 1:1 with scrip. Stacks occupy bag slots. */
UCLASS(ClassGroup = (Haven), meta = (BlueprintSpawnableComponent))
class SKYBURNPROTOCOL_API UHavenChipBagComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHavenChipBagComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	static UHavenChipBagComponent* FindOrAdd(ASkyburnProtocolPlayerState* PlayerState);

	UFUNCTION(BlueprintCallable)
	int32 GetChipCount(int32 Denomination) const;
	UFUNCTION(BlueprintCallable)
	int32 GetChipValue() const;
	int32 GetUsedSlots() const;
	int32 GetMaxSlots() const { return MaxSlots; }
	const TArray<FHavenChipStack>& GetStacks() const { return Stacks; }
	TArray<int32> GetOwnedDenominations() const;

	bool BuyChips(int32 Denomination, int32 Count, FText& OutError);
	bool CashChips(int32 Denomination, int32 Count, FText& OutError);
	bool SpendChip(int32 Denomination, FText& OutError);
	bool SpendValue(int32 Amount, FText& OutError);
	void AddChip(int32 Denomination, int32 Count = 1);
	void AddValueAsChips(int32 Amount);

	static FLinearColor ColorForDenom(int32 Denomination);
	static FString NameForDenom(int32 Denomination);

protected:
	FHavenChipStack* FindStack(int32 Denomination);
	const FHavenChipStack* FindStack(int32 Denomination) const;
	ASkyburnProtocolPlayerState* GetPS() const;
	void SyncToPlayerInventory();
	static FName ItemIdForDenom(int32 Denomination);

	UPROPERTY(Replicated)
	TArray<FHavenChipStack> Stacks;

	UPROPERTY(EditAnywhere, Category = "Haven")
	int32 MaxSlots = 12;
};
