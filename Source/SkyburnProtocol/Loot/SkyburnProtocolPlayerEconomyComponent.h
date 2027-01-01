// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Loot/SkyburnProtocolLootTypes.h"
#include "SkyburnProtocolPlayerEconomyComponent.generated.h"

class UInventoryComponent;
class ASkyburnProtocolPlayerState;

/** Session economy state. Lives on the player state so Core contracts stay unchanged. */
UCLASS(ClassGroup = (SkyburnProtocol), meta = (BlueprintSpawnableComponent))
class SKYBURNPROTOCOL_API USkyburnProtocolPlayerEconomyComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USkyburnProtocolPlayerEconomyComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "Economy")
	UInventoryComponent* GetHomesteadStash() const { return HomesteadStash; }

	void RefreshStashCapacity();

	UFUNCTION(BlueprintCallable, Category = "Economy")
	int32 GetResearchRank(ESkyburnProtocolResearchNode Node) const;

	UFUNCTION(BlueprintCallable, Category = "Economy")
	bool TryBuyResearch(ESkyburnProtocolResearchNode Node);

	UFUNCTION(BlueprintCallable, Category = "Economy")
	bool TryUpgradeHome();

	UFUNCTION(BlueprintCallable, Category = "Economy")
	bool TryBuyShip(ESkyburnProtocolShipId ShipId);

	UFUNCTION(BlueprintCallable, Category = "Economy")
	bool TryBuyCosmetic(FName CosmeticId);

	UFUNCTION(BlueprintCallable, Category = "Economy")
	bool TrySellItem(FName ItemId, int32 Quantity);

	UFUNCTION(BlueprintCallable, Category = "Economy")
	bool TryBuyItem(FName ItemId, int32 Quantity);

	UFUNCTION(BlueprintCallable, Category = "Economy")
	bool OwnsCosmetic(FName CosmeticId) const;

	UFUNCTION(BlueprintCallable, Category = "Economy")
	void UnlockSecretCosmeticForItem(FName ItemId);

	static USkyburnProtocolPlayerEconomyComponent* FindOrAdd(ASkyburnProtocolPlayerState* PlayerState);

protected:
	ASkyburnProtocolPlayerState* GetSkyburnProtocolPS() const;
	bool SpendMaterials(FName ItemId, int32 Quantity);

	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category = "Economy")
	TObjectPtr<UInventoryComponent> HomesteadStash;

	UPROPERTY(Replicated, VisibleAnywhere, Category = "Economy")
	TArray<int32> ResearchRanks;

	UPROPERTY(Replicated, VisibleAnywhere, Category = "Economy")
	TArray<FName> OwnedCosmetics;
};
