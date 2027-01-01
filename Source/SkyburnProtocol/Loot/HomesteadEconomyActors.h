// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/Actor.h"
#include "Core/Interactable.h"
#include "Loot/SkyburnProtocolLootTypes.h"
#include "HomesteadEconomyActors.generated.h"

class UStaticMeshComponent;
class UInventoryComponent;

UCLASS()
class SKYBURNPROTOCOL_API AHomesteadStashActor : public AActor, public ISkyburnProtocolInteractable
{
	GENERATED_BODY()

public:
	AHomesteadStashActor();
	virtual void Interact(APawn* InstigatorPawn) override;
	virtual FText GetInteractPrompt() const override;
	virtual bool CanInteract(const APawn* InstigatorPawn) const override;

protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Mesh;
};

UCLASS()
class SKYBURNPROTOCOL_API AHomesteadVendorActor : public AActor, public ISkyburnProtocolInteractable
{
	GENERATED_BODY()

public:
	AHomesteadVendorActor();
	virtual void Interact(APawn* InstigatorPawn) override;
	virtual FText GetInteractPrompt() const override;

protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Mesh;
};

UCLASS()
class SKYBURNPROTOCOL_API AHomesteadShipShopActor : public AActor, public ISkyburnProtocolInteractable
{
	GENERATED_BODY()

public:
	AHomesteadShipShopActor();
	virtual void Interact(APawn* InstigatorPawn) override;
	virtual FText GetInteractPrompt() const override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	ESkyburnProtocolShipId ShipForSale = ESkyburnProtocolShipId::Needlewake;

protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Mesh;
};

UCLASS()
class SKYBURNPROTOCOL_API AHomesteadHomeUpgradeActor : public AActor, public ISkyburnProtocolInteractable
{
	GENERATED_BODY()

public:
	AHomesteadHomeUpgradeActor();
	virtual void Interact(APawn* InstigatorPawn) override;
	virtual FText GetInteractPrompt() const override;

protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Mesh;
};

UCLASS()
class SKYBURNPROTOCOL_API AHomesteadResearchActor : public AActor, public ISkyburnProtocolInteractable
{
	GENERATED_BODY()

public:
	AHomesteadResearchActor();
	virtual void Interact(APawn* InstigatorPawn) override;
	virtual FText GetInteractPrompt() const override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Research")
	ESkyburnProtocolResearchNode Node = ESkyburnProtocolResearchNode::Guns;

protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Mesh;
};

UCLASS()
class SKYBURNPROTOCOL_API AHomesteadBusinessActor : public AActor, public ISkyburnProtocolInteractable
{
	GENERATED_BODY()

public:
	AHomesteadBusinessActor();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	virtual void Interact(APawn* InstigatorPawn) override;
	virtual FText GetInteractPrompt() const override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Business")
	ESkyburnProtocolBusinessKind Kind = ESkyburnProtocolBusinessKind::Shipping;

protected:
	void Accrue(float DeltaSeconds);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Business")
	bool bBuilt = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Business")
	int32 Rank = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Business")
	float PendingIncome = 0.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Business")
	FString OwnerName;

	float UnbankedFraction = 0.f;
};

UCLASS()
class SKYBURNPROTOCOL_API AHavenCosmeticVendorActor : public AActor, public ISkyburnProtocolInteractable
{
	GENERATED_BODY()

public:
	AHavenCosmeticVendorActor();
	virtual void Interact(APawn* InstigatorPawn) override;
	virtual FText GetInteractPrompt() const override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cosmetic")
	FName CosmeticId = TEXT("helmet-dusk");

protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Mesh;
};

UCLASS()
class SKYBURNPROTOCOL_API AHavenGearVendorActor : public AActor, public ISkyburnProtocolInteractable
{
	GENERATED_BODY()

public:
	AHavenGearVendorActor();
	virtual void Interact(APawn* InstigatorPawn) override;
	virtual FText GetInteractPrompt() const override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FName ItemId = TEXT("armor-1");

protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Mesh;
};

/** T3/T4 orbital station. Loot/Economy attaches this to World's AOrbitalStationAnchor. */
UCLASS()
class SKYBURNPROTOCOL_API AHomesteadOrbitalStationActor : public AActor
{
	GENERATED_BODY()

public:
	AHomesteadOrbitalStationActor();

	void AttachToAnchor(AActor* Anchor, ESkyburnProtocolHomeTier Tier);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Homestead")
	FName PlotId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Homestead")
	ESkyburnProtocolHomeTier StationTier = ESkyburnProtocolHomeTier::T3;

protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Mesh;
};

UCLASS()
class SKYBURNPROTOCOL_API AShipCargoAccessActor : public AActor, public ISkyburnProtocolInteractable
{
	GENERATED_BODY()

public:
	AShipCargoAccessActor();
	virtual void Interact(APawn* InstigatorPawn) override;
	virtual FText GetInteractPrompt() const override;
	virtual bool CanInteract(const APawn* InstigatorPawn) const override;

	void BindToCargo(UInventoryComponent* InCargo);

protected:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY()
	TObjectPtr<UInventoryComponent> Cargo;
};
