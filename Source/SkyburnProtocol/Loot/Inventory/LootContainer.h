// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/Actor.h"
#include "Core/Interactable.h"
#include "Core/SkyburnProtocolTypes.h"
#include "Loot/SkyburnProtocolLootTypes.h"
#include "LootContainer.generated.h"

class UStaticMeshComponent;
class UInventoryComponent;

/** Crates, bags, and drops look neutral. Rarity is revealed only after opening. */
UCLASS()
class SKYBURNPROTOCOL_API ALootContainer : public AActor, public ISkyburnProtocolInteractable
{
	GENERATED_BODY()

public:
	ALootContainer();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	virtual void Interact(APawn* InstigatorPawn) override;
	virtual FText GetInteractPrompt() const override;
	virtual bool CanInteract(const APawn* InstigatorPawn) const override;

	UFUNCTION(BlueprintCallable, Category = "Loot")
	void SetContents(const TArray<FSkyburnProtocolItemStack>& InContents);

	UFUNCTION(BlueprintCallable, Category = "Loot")
	bool IsOpened() const { return bOpened; }

	UFUNCTION(BlueprintCallable, Category = "Loot")
	void SetContainerType(ESkyburnProtocolLootContainerType InType);

	UFUNCTION(BlueprintCallable, Category = "Loot")
	ESkyburnProtocolLootContainerType GetContainerType() const { return ContainerType; }

	UFUNCTION(BlueprintCallable, Category = "Loot")
	bool HasRemainingLoot() const;

	void PrepareLootGrid();
	const TArray<FSkyburnProtocolItemStack>& GetLootGrid() const { return Contents; }
	FSkyburnProtocolItemStack GetLootSlot(int32 Index) const;
	bool TakeLootSlot(int32 Index, int32 Quantity, FSkyburnProtocolItemStack& OutTaken);
	bool PutLootSlot(int32 Index, const FSkyburnProtocolItemStack& Stack);
	int32 GetLootSlotCount() const { return Contents.Num(); }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Loot")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(ReplicatedUsing = OnRep_Opened, BlueprintReadOnly, Category = "Loot")
	bool bOpened = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Loot")
	ESkyburnProtocolLootContainerType ContainerType = ESkyburnProtocolLootContainerType::Crate;

	/** Server-only. Never replicated, so unopened rarity stays hidden. */
	UPROPERTY()
	TArray<FSkyburnProtocolItemStack> Contents;

	UPROPERTY(EditAnywhere, Category = "Loot")
	bool bCanBeSmashed = false;

	UPROPERTY(EditAnywhere, Category = "Loot")
	float SmashHealth = 30.f;

	bool bContentsAssigned = false;
	bool bGenerateIfEmpty = true;

	UFUNCTION()
	void OnRep_Opened();

	void ApplyNeutralLook();
	void RevealContentsLook();
	void GenerateLootIfNeeded();
	void TransferToPawn(APawn* InstigatorPawn);
	void NotifySecretFinds(APawn* InstigatorPawn, const TArray<FSkyburnProtocolItemStack>& Revealed) const;
};
