// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "AbilitySystemInterface.h"
#include "Core/SkyburnProtocolTypes.h"
#include "SkyburnProtocolPlayerState.generated.h"

class USkyburnProtocolAbilitySystemComponent;
class USkyburnProtocolAttributeSet;
class UInventoryComponent;

USTRUCT(BlueprintType)
struct SKYBURNPROTOCOL_API FSkyburnProtocolQuestState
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
class SKYBURNPROTOCOL_API ASkyburnProtocolPlayerState : public APlayerState, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ASkyburnProtocolPlayerState();

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	USkyburnProtocolAbilitySystemComponent* GetSkyburnProtocolASC() const { return AbilitySystem; }
	USkyburnProtocolAttributeSet* GetAttributeSet() const { return AttributeSet; }
	UInventoryComponent* GetInventory() const { return Inventory; }

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	int32 GetCurrency() const { return Currency; }

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	void AddCurrency(int32 Delta);

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	bool SpendCurrency(int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	ESkyburnProtocolShipId GetOwnedShip() const { return OwnedShip; }

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	void SetOwnedShip(ESkyburnProtocolShipId ShipId);

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	ESkyburnProtocolHomeTier GetHomeTier() const { return HomeTier; }

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	void SetHomeTier(ESkyburnProtocolHomeTier Tier);

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	FName GetHomePlotId() const { return HomePlotId; }

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	void SetHomePlotId(FName PlotId);

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	bool IsHomeowner() const { return HomeTier != ESkyburnProtocolHomeTier::None; }

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	int32 GetResearchRank(FName Tree) const;

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	bool TryBuyResearch(FName Tree);

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	bool TryUpgradeHome();

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	bool TryBuyCosmetic(FName CosmeticId);

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	bool OwnsCosmetic(FName CosmeticId) const;

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	void EquipCosmetic(FName CosmeticId);

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	bool HasHelmetEquipped() const;

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
	uint8 GetBodyPresentation() const { return BodyPresentation; }

	UFUNCTION(BlueprintCallable, Category = "Skyburn Protocol")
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

	const TArray<FSkyburnProtocolQuestState>& GetQuests() const { return Quests; }

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	int32 ConsecutiveDeaths = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	float LastDeathWorldTime = -10000.f;

protected:
	void EnsureQuestLog();
	FSkyburnProtocolQuestState* FindQuest(FName QuestId);
	int32 ResearchCostScrip(FName Tree, int32 NextRank) const;
	FName ResearchMaterial(FName Tree, int32 NextRank) const;
	int32 ResearchMaterialCount(FName Tree, int32 NextRank) const;
	int32 HomeUpgradeCost(ESkyburnProtocolHomeTier NextTier) const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Abilities")
	TObjectPtr<USkyburnProtocolAbilitySystemComponent> AbilitySystem;

	UPROPERTY()
	TObjectPtr<USkyburnProtocolAttributeSet> AttributeSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<UInventoryComponent> Inventory;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	int32 Currency = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	ESkyburnProtocolShipId OwnedShip = ESkyburnProtocolShipId::LoanSkiff;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	ESkyburnProtocolHomeTier HomeTier = ESkyburnProtocolHomeTier::None;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	FName HomePlotId = NAME_None;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	int32 GunsRank = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	int32 ArmorRank = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	int32 ShipWeaponsRank = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	int32 ShieldsRank = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	int32 EnginesRank = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	int32 CargoRank = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	int32 DefensesRank = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	int32 BusinessRank = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	TArray<FName> OwnedCosmetics;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	FName EquippedHelmet = TEXT("helmet-stock");

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	FName EquippedSuit = NAME_None;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Skyburn Protocol")
	uint8 BodyPresentation = 1;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Quest")
	TArray<FSkyburnProtocolQuestState> Quests;
};
