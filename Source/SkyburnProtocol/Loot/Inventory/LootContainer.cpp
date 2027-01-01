// Copyright Skyburn Protocol. All Rights Reserved.

#include "Loot/Inventory/LootContainer.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Loot/Inventory/SkyburnProtocolInventoryConfig.h"
#include "Loot/SkyburnProtocolLootLibrary.h"
#include "Loot/SkyburnProtocolPlayerEconomyComponent.h"
#include "Characters/SkyburnProtocolCharacter.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/DamageEvents.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "TimerManager.h"
#include "SkyburnProtocol.h"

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

void ALootContainer::SetContainerType(ESkyburnProtocolLootContainerType InType)
{
	ContainerType = InType;
	if (InType == ESkyburnProtocolLootContainerType::Locker || InType == ESkyburnProtocolLootContainerType::DisplayCase)
	{
		bCanBeSmashed = true;
	}
	if (InType == ESkyburnProtocolLootContainerType::DeathBag)
	{
		bGenerateIfEmpty = false;
	}
	if (Mesh)
	{
		switch (InType)
		{
		case ESkyburnProtocolLootContainerType::Locker:
			Mesh->SetWorldScale3D(FVector(0.45f, 0.35f, 1.1f));
			break;
		case ESkyburnProtocolLootContainerType::DisplayCase:
			Mesh->SetWorldScale3D(FVector(0.7f, 0.4f, 0.9f));
			break;
		case ESkyburnProtocolLootContainerType::RaiderDrop:
			Mesh->SetWorldScale3D(FVector(0.4f, 0.4f, 0.25f));
			break;
		case ESkyburnProtocolLootContainerType::Vault:
			Mesh->SetWorldScale3D(FVector(0.8f, 0.8f, 0.5f));
			break;
		default:
			break;
		}
	}
	ApplyNeutralLook();
}

void ALootContainer::SetContents(const TArray<FSkyburnProtocolItemStack>& InContents)
{
	if (HasAuthority())
	{
		Contents = InContents;
		bContentsAssigned = true;
	}
}

bool ALootContainer::HasRemainingLoot() const
{
	for (const FSkyburnProtocolItemStack& Stack : Contents)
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
	if (!HasAuthority() || bContentsAssigned || ContainerType == ESkyburnProtocolLootContainerType::DeathBag)
	{
		return;
	}
	if (HasRemainingLoot())
	{
		bContentsAssigned = true;
		return;
	}

	Contents = USkyburnProtocolLootLibrary::RollContainerLoot(this, ContainerType);
	bContentsAssigned = true;
}

void ALootContainer::PrepareLootGrid()
{
	if (!HasAuthority())
	{
		return;
	}
	GenerateLootIfNeeded();
	const int32 Slots = FMath::Max(USkyburnProtocolInventoryConfig::GetSizes().LootSlots, Contents.Num());
	if (Contents.Num() == Slots && Contents.Num() > 0)
	{
		return;
	}
	TArray<FSkyburnProtocolItemStack> Compact;
	for (const FSkyburnProtocolItemStack& Stack : Contents)
	{
		if (Stack.IsValid())
		{
			Compact.Add(Stack);
		}
	}
	Contents.SetNum(Slots);
	for (int32 i = 0; i < Slots; ++i)
	{
		Contents[i] = Compact.IsValidIndex(i) ? Compact[i] : FSkyburnProtocolItemStack();
	}
}

FSkyburnProtocolItemStack ALootContainer::GetLootSlot(int32 Index) const
{
	return Contents.IsValidIndex(Index) ? Contents[Index] : FSkyburnProtocolItemStack();
}

bool ALootContainer::TakeLootSlot(int32 Index, int32 Quantity, FSkyburnProtocolItemStack& OutTaken)
{
	OutTaken = FSkyburnProtocolItemStack();
	if (!HasAuthority() || !Contents.IsValidIndex(Index) || !Contents[Index].IsValid() || Quantity <= 0)
	{
		return false;
	}
	OutTaken = Contents[Index];
	OutTaken.Quantity = FMath::Min(Quantity, Contents[Index].Quantity);
	Contents[Index].Quantity -= OutTaken.Quantity;
	if (Contents[Index].Quantity <= 0)
	{
		Contents[Index] = FSkyburnProtocolItemStack();
	}
	return OutTaken.IsValid();
}

bool ALootContainer::PutLootSlot(int32 Index, const FSkyburnProtocolItemStack& Stack)
{
	if (!HasAuthority() || !Stack.IsValid())
	{
		return false;
	}
	PrepareLootGrid();
	if (!Contents.IsValidIndex(Index))
	{
		return false;
	}
	if (!Contents[Index].IsValid())
	{
		Contents[Index] = Stack;
		return true;
	}
	if (Contents[Index].ItemId == Stack.ItemId && Contents[Index].RaidRarity == Stack.RaidRarity)
	{
		const int32 MaxStack = USkyburnProtocolLootLibrary::GetMaxStack(this, Stack.ItemId);
		const int32 Space = FMath::Max(0, MaxStack - Contents[Index].Quantity);
		if (Space <= 0)
		{
			return false;
		}
		const int32 Moved = FMath::Min(Space, Stack.Quantity);
		Contents[Index].Quantity += Moved;
		return Moved == Stack.Quantity;
	}
	return false;
}

void ALootContainer::Interact(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !InstigatorPawn)
	{
		return;
	}
	if (!USkyburnProtocolLootLibrary::IsWithinInteractRange(this, InstigatorPawn))
	{
		return;
	}

	PrepareLootGrid();
	bOpened = true;
	RevealContentsLook();

	if (ASkyburnProtocolPlayerController* PC = Cast<ASkyburnProtocolPlayerController>(InstigatorPawn->GetController()))
	{
		PC->OpenLootInventory(this);
	}
}

void ALootContainer::TransferToPawn(APawn* InstigatorPawn)
{
	UInventoryComponent* Inventory = USkyburnProtocolLootLibrary::GetPawnInventory(InstigatorPawn);
	if (!Inventory)
	{
		return;
	}

	GenerateLootIfNeeded();

	TArray<FSkyburnProtocolItemStack> Revealed;
	TArray<FSkyburnProtocolItemStack> Leftover;
	for (const FSkyburnProtocolItemStack& Stack : Contents)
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

	if (USkyburnProtocolPlayerEconomyComponent* Economy = USkyburnProtocolPlayerEconomyComponent::FindOrAdd(USkyburnProtocolLootLibrary::GetSkyburnProtocolPlayerState(InstigatorPawn)))
	{
		for (const FSkyburnProtocolItemStack& Stack : Revealed)
		{
			Economy->UnlockSecretCosmeticForItem(Stack.ItemId);
		}
	}
}

void ALootContainer::NotifySecretFinds(APawn* InstigatorPawn, const TArray<FSkyburnProtocolItemStack>& Revealed) const
{
	bool bSecret = false;
	for (const FSkyburnProtocolItemStack& Stack : Revealed)
	{
		if (Stack.RaidRarity == ESkyburnProtocolRaidRarity::Secret)
		{
			bSecret = true;
			break;
		}
	}
	if (!bSecret)
	{
		return;
	}

	if (ASkyburnProtocolPlayerController* PC = InstigatorPawn ? Cast<ASkyburnProtocolPlayerController>(InstigatorPawn->GetController()) : nullptr)
	{
		PC->ShowHitmarker(false);
	}
	UE_LOG(LogSkyburnProtocol, Log, TEXT("Secret find announced only to the opener."));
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
	case ESkyburnProtocolLootContainerType::Locker: return FText::FromString(TEXT("Open locker"));
	case ESkyburnProtocolLootContainerType::DisplayCase: return FText::FromString(TEXT("Open display case"));
	case ESkyburnProtocolLootContainerType::Vault: return FText::FromString(TEXT("Loot vault"));
	case ESkyburnProtocolLootContainerType::RaiderDrop: return FText::FromString(TEXT("Search Skyburn"));
	case ESkyburnProtocolLootContainerType::DeathBag: return FText::FromString(TEXT("Search bag"));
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
		APawn* Pawn = nullptr;
		if (EventInstigator)
		{
			Pawn = EventInstigator->GetPawn();
		}
		if (!Pawn)
		{
			Pawn = Cast<APawn>(DamageCauser);
		}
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
		MID->SetVectorParameterValue(TEXT("Color"), USkyburnProtocolLootLibrary::NeutralContainerColor());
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
