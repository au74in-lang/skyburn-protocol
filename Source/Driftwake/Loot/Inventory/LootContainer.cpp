// Copyright Driftwake. All Rights Reserved.

#include "Loot/Inventory/LootContainer.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Loot/DriftwakeLootLibrary.h"
#include "Loot/DriftwakePlayerEconomyComponent.h"
#include "Characters/DriftwakeCharacter.h"
#include "Framework/DriftwakePlayerState.h"
#include "Framework/DriftwakePlayerController.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "TimerManager.h"
#include "Driftwake.h"

ALootContainer::ALootContainer()
{
	bReplicates = true;
	SetReplicateMovement(false);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
		Mesh->SetWorldScale3D(FVector(0.6f, 0.6f, 0.45f));
	}
}

void ALootContainer::BeginPlay()
{
	Super::BeginPlay();
	ApplyNeutralLook();

	if (HasAuthority() && bGenerateIfEmpty)
	{
		// Spawners call SetContents after SpawnActor. Wait one tick so assigned loot wins.
		FTimerHandle Handle;
		GetWorldTimerManager().SetTimer(Handle, this, &ALootContainer::GenerateLootIfNeeded, 0.05f, false);
	}
}

void ALootContainer::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALootContainer, bOpened);
	DOREPLIFETIME(ALootContainer, ContainerType);
}

void ALootContainer::SetContainerType(EDriftwakeLootContainerType InType)
{
	ContainerType = InType;
	if (InType == EDriftwakeLootContainerType::Locker || InType == EDriftwakeLootContainerType::DisplayCase)
	{
		bCanBeSmashed = true;
	}
	if (InType == EDriftwakeLootContainerType::DeathBag)
	{
		bGenerateIfEmpty = false;
	}
	if (Mesh)
	{
		switch (InType)
		{
		case EDriftwakeLootContainerType::Locker:
			Mesh->SetWorldScale3D(FVector(0.45f, 0.35f, 1.1f));
			break;
		case EDriftwakeLootContainerType::DisplayCase:
			Mesh->SetWorldScale3D(FVector(0.7f, 0.4f, 0.9f));
			break;
		case EDriftwakeLootContainerType::RaiderDrop:
			Mesh->SetWorldScale3D(FVector(0.4f, 0.4f, 0.25f));
			break;
		case EDriftwakeLootContainerType::Vault:
			Mesh->SetWorldScale3D(FVector(0.8f, 0.8f, 0.5f));
			break;
		default:
			break;
		}
	}
	ApplyNeutralLook();
}

void ALootContainer::SetContents(const TArray<FDriftwakeItemStack>& InContents)
{
	if (HasAuthority())
	{
		Contents = InContents;
		bContentsAssigned = true;
	}
}

bool ALootContainer::HasRemainingLoot() const
{
	for (const FDriftwakeItemStack& Stack : Contents)
	{
		if (Stack.IsValid())
		{
			return true;
		}
	}
	return false;
}

void ALootContainer::GenerateLootIfNeeded()
{
	if (!HasAuthority() || bContentsAssigned || ContainerType == EDriftwakeLootContainerType::DeathBag)
	{
		return;
	}
	if (HasRemainingLoot())
	{
		bContentsAssigned = true;
		return;
	}

	Contents = UDriftwakeLootLibrary::RollContainerLoot(this, ContainerType);
	bContentsAssigned = true;
}

void ALootContainer::Interact(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !InstigatorPawn)
	{
		return;
	}
	if (!UDriftwakeLootLibrary::IsWithinInteractRange(this, InstigatorPawn))
	{
		return;
	}
	TransferToPawn(InstigatorPawn);
}

void ALootContainer::TransferToPawn(APawn* InstigatorPawn)
{
	UInventoryComponent* Inventory = UDriftwakeLootLibrary::GetPawnInventory(InstigatorPawn);
	if (!Inventory)
	{
		return;
	}

	GenerateLootIfNeeded();

	TArray<FDriftwakeItemStack> Revealed;
	TArray<FDriftwakeItemStack> Leftover;
	for (const FDriftwakeItemStack& Stack : Contents)
	{
		if (!Stack.IsValid())
		{
			continue;
		}
		if (Inventory->AddItem(Stack))
		{
			Revealed.Add(Stack);
		}
		else
		{
			Leftover.Add(Stack);
		}
	}

	Contents = Leftover;
	bOpened = true;
	RevealContentsLook();
	NotifySecretFinds(InstigatorPawn, Revealed);

	if (UDriftwakePlayerEconomyComponent* Economy = UDriftwakePlayerEconomyComponent::FindOrAdd(UDriftwakeLootLibrary::GetDriftwakePlayerState(InstigatorPawn)))
	{
		for (const FDriftwakeItemStack& Stack : Revealed)
		{
			Economy->UnlockSecretCosmeticForItem(Stack.ItemId);
		}
	}
}

void ALootContainer::NotifySecretFinds(APawn* InstigatorPawn, const TArray<FDriftwakeItemStack>& Revealed) const
{
	bool bSecret = false;
	for (const FDriftwakeItemStack& Stack : Revealed)
	{
		if (Stack.RaidRarity == EDriftwakeRaidRarity::Secret)
		{
			bSecret = true;
			break;
		}
	}
	if (!bSecret)
	{
		return;
	}

	if (ADriftwakePlayerController* PC = InstigatorPawn ? Cast<ADriftwakePlayerController>(InstigatorPawn->GetController()) : nullptr)
	{
		PC->ShowHitmarker(false);
	}
	UE_LOG(LogDriftwake, Log, TEXT("Secret find announced only to the opener."));
}

FText ALootContainer::GetInteractPrompt() const
{
	if (bOpened && !HasRemainingLoot())
	{
		return FText::FromString(TEXT("Empty"));
	}
	if (bOpened)
	{
		return FText::FromString(TEXT("Take remaining loot"));
	}
	switch (ContainerType)
	{
	case EDriftwakeLootContainerType::Locker: return FText::FromString(TEXT("Open locker"));
	case EDriftwakeLootContainerType::DisplayCase: return FText::FromString(TEXT("Open display case"));
	case EDriftwakeLootContainerType::Vault: return FText::FromString(TEXT("Loot vault"));
	case EDriftwakeLootContainerType::RaiderDrop: return FText::FromString(TEXT("Search raider"));
	case EDriftwakeLootContainerType::DeathBag: return FText::FromString(TEXT("Search bag"));
	default: return FText::FromString(TEXT("Open"));
	}
}

bool ALootContainer::CanInteract(const APawn* InstigatorPawn) const
{
	if (!InstigatorPawn)
	{
		return false;
	}
	if (!bOpened)
	{
		return true;
	}
	// Remaining loot is server-only. Clients still see Open/Take after first open until emptied on their next interact.
	return true;
}

float ALootContainer::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const float Applied = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (!HasAuthority() || !bCanBeSmashed || bOpened)
	{
		return Applied;
	}

	SmashHealth -= DamageAmount;
	if (SmashHealth <= 0.f)
	{
		APawn* Pawn = EventInstigator ? EventInstigator->GetPawn() : Cast<APawn>(DamageCauser);
		if (Pawn)
		{
			TransferToPawn(Pawn);
		}
		else
		{
			bOpened = true;
			RevealContentsLook();
		}
	}
	return Applied;
}

void ALootContainer::OnRep_Opened()
{
	if (bOpened)
	{
		RevealContentsLook();
	}
	else
	{
		ApplyNeutralLook();
	}
}

void ALootContainer::ApplyNeutralLook()
{
	if (!Mesh)
	{
		return;
	}
	if (UMaterialInstanceDynamic* MID = Mesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), UDriftwakeLootLibrary::NeutralContainerColor());
	}
}

void ALootContainer::RevealContentsLook()
{
	if (!Mesh)
	{
		return;
	}
	if (UMaterialInstanceDynamic* MID = Mesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		// Opened containers darken. They still do not tint by rarity.
		MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.2f, 0.2f, 0.22f));
	}
}
