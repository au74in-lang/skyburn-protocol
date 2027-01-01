// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "AbilitySystemInterface.h"
#include "Core/DriftwakeTypes.h"
#include "DriftwakePlayerState.generated.h"

class UDriftwakeAbilitySystemComponent;
class UDriftwakeAttributeSet;
class UInventoryComponent;

USTRUCT(BlueprintType)
struct DRIFTWAKE_API FDriftwakeQuestState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FName QuestId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	int32 Progress = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	int32 Goal = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	bool bAccepted = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	bool bComplete = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	bool bTurnedIn = false;
};

UCLASS()
class DRIFTWAKE_API ADriftwakePlayerState : public APlayerState, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ADriftwakePlayerState();

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UDriftwakeAbilitySystemComponent* GetDriftwakeASC() const { return AbilitySystem; }
	UDriftwakeAttributeSet* GetAttributeSet() const { return AttributeSet; }
	UInventoryComponent* GetInventory() const { return Inventory; }

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	int32 GetCurrency() const { return Currency; }

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void AddCurrency(int32 Delta);

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	bool SpendCurrency(int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	EDriftwakeShipId GetOwnedShip() const { return OwnedShip; }

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void SetOwnedShip(EDriftwakeShipId ShipId);

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	EDriftwakeHomeTier GetHomeTier() const { return HomeTier; }

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void SetHomeTier(EDriftwakeHomeTier Tier);

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	FName GetHomePlotId() const { return HomePlotId; }

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void SetHomePlotId(FName PlotId);

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	bool IsHomeowner() const { return HomeTier != EDriftwakeHomeTier::None; }

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	int32 GetResearchRank(FName Tree) const;

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	bool TryBuyResearch(FName Tree);

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	bool TryUpgradeHome();

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	bool TryBuyCosmetic(FName CosmeticId);

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	bool OwnsCosmetic(FName CosmeticId) const;

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void EquipCosmetic(FName CosmeticId);

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	bool HasHelmetEquipped() const;

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	uint8 GetBodyPresentation() const { return BodyPresentation; }

	UFUNCTION(BlueprintCallable, Category = "Driftwake")
	void SetBodyPresentation(uint8 Presentation);

	UFUNCTION(BlueprintCallable, Category = "Quest")
	bool AcceptQuest(FName QuestId);

	UFUNCTION(BlueprintCallable, Category = "Quest")
	bool TurnInQuest(FName QuestId);

	void NotifyQuestKill();
	void NotifyQuestItem(FName ItemId, int32 Quantity);
	void NotifyQuestPlotClaimed();
	void NotifyQuestShipBought();
	void NotifyQuestRaidDefended();
	void RefreshArmorFromInventory();

	const TArray<FDriftwakeQuestState>& GetQuests() const { return Quests; }

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	int32 ConsecutiveDeaths = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	float LastDeathWorldTime = -10000.f;

protected:
	void EnsureQuestLog();
	FDriftwakeQuestState* FindQuest(FName QuestId);
	int32 ResearchCostScrip(FName Tree, int32 NextRank) const;
	FName ResearchMaterial(FName Tree, int32 NextRank) const;
	int32 ResearchMaterialCount(FName Tree, int32 NextRank) const;
	int32 HomeUpgradeCost(EDriftwakeHomeTier NextTier) const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Abilities")
	TObjectPtr<UDriftwakeAbilitySystemComponent> AbilitySystem;

	UPROPERTY()
	TObjectPtr<UDriftwakeAttributeSet> AttributeSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<UInventoryComponent> Inventory;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	int32 Currency = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	EDriftwakeShipId OwnedShip = EDriftwakeShipId::LoanSkiff;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	EDriftwakeHomeTier HomeTier = EDriftwakeHomeTier::None;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	FName HomePlotId = NAME_None;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	int32 GunsRank = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	int32 ArmorRank = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	int32 ShipWeaponsRank = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	int32 ShieldsRank = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	int32 EnginesRank = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	int32 CargoRank = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	int32 DefensesRank = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	int32 BusinessRank = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	TArray<FName> OwnedCosmetics;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	FName EquippedHelmet = TEXT("helmet-stock");

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	FName EquippedSuit = NAME_None;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Driftwake")
	uint8 BodyPresentation = 1;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Quest")
	TArray<FDriftwakeQuestState> Quests;
};
