// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Loot/DriftwakeLootTypes.h"
#include "DriftwakePlayerEconomyComponent.generated.h"

class UInventoryComponent;
class ADriftwakePlayerState;

/** Session economy state. Lives on the player state so Core contracts stay unchanged. */
UCLASS(ClassGroup = (Driftwake), meta = (BlueprintSpawnableComponent))
class DRIFTWAKE_API UDriftwakePlayerEconomyComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDriftwakePlayerEconomyComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "Economy")
	UInventoryComponent* GetHomesteadStash() const { return HomesteadStash; }

	UFUNCTION(BlueprintCallable, Category = "Economy")
	int32 GetResearchRank(EDriftwakeResearchNode Node) const;

	UFUNCTION(BlueprintCallable, Category = "Economy")
	bool TryBuyResearch(EDriftwakeResearchNode Node);

	UFUNCTION(BlueprintCallable, Category = "Economy")
	bool TryUpgradeHome();

	UFUNCTION(BlueprintCallable, Category = "Economy")
	bool TryBuyShip(EDriftwakeShipId ShipId);

	UFUNCTION(BlueprintCallable, Category = "Economy")
	bool TryBuyCosmetic(FName CosmeticId);

	UFUNCTION(BlueprintCallable, Category = "Economy")
	bool TrySellItem(FName ItemId, int32 Quantity);

	UFUNCTION(BlueprintCallable, Category = "Economy")
	bool OwnsCosmetic(FName CosmeticId) const;

	UFUNCTION(BlueprintCallable, Category = "Economy")
	void UnlockSecretCosmeticForItem(FName ItemId);

	static UDriftwakePlayerEconomyComponent* FindOrAdd(ADriftwakePlayerState* PlayerState);

protected:
	ADriftwakePlayerState* GetDriftwakePS() const;
	bool SpendMaterials(FName ItemId, int32 Quantity);

	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category = "Economy")
	TObjectPtr<UInventoryComponent> HomesteadStash;

	UPROPERTY(Replicated, VisibleAnywhere, Category = "Economy")
	TArray<int32> ResearchRanks;

	UPROPERTY(Replicated, VisibleAnywhere, Category = "Economy")
	TArray<FName> OwnedCosmetics;
};
