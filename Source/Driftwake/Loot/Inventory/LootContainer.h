// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/Interactable.h"
#include "Core/DriftwakeTypes.h"
#include "LootContainer.generated.h"

class UStaticMeshComponent;
class UInventoryComponent;

/** Crates, bags, and drops look neutral. Rarity is revealed only after opening. */
UCLASS()
class DRIFTWAKE_API ALootContainer : public AActor, public IDriftwakeInteractable
{
	GENERATED_BODY()

public:
	ALootContainer();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	virtual void Interact(APawn* InstigatorPawn) override;
	virtual FText GetInteractPrompt() const override;
	virtual bool CanInteract(const APawn* InstigatorPawn) const override;

	UFUNCTION(BlueprintCallable, Category = "Loot")
	void SetContents(const TArray<FDriftwakeItemStack>& InContents);

	UFUNCTION(BlueprintCallable, Category = "Loot")
	bool IsOpened() const { return bOpened; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Loot")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(ReplicatedUsing = OnRep_Opened, BlueprintReadOnly, Category = "Loot")
	bool bOpened = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Loot")
	TArray<FDriftwakeItemStack> Contents;

	UFUNCTION()
	void OnRep_Opened();

	void ApplyNeutralLook();
	void RevealContentsLook();
};
