// Copyright Driftwake. All Rights Reserved.

#include "Loot/Inventory/LootContainer.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Characters/DriftwakeCharacter.h"
#include "Framework/DriftwakePlayerState.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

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
}

void ALootContainer::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALootContainer, bOpened);
	DOREPLIFETIME(ALootContainer, Contents);
}

void ALootContainer::SetContents(const TArray<FDriftwakeItemStack>& InContents)
{
	if (HasAuthority())
	{
		Contents = InContents;
	}
}

void ALootContainer::Interact(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !InstigatorPawn || bOpened)
	{
		return;
	}

	UInventoryComponent* Inventory = nullptr;
	if (const ADriftwakeCharacter* Character = Cast<ADriftwakeCharacter>(InstigatorPawn))
	{
		Inventory = Character->GetInventory();
	}
	if (!Inventory)
	{
		if (const ADriftwakePlayerState* PS = InstigatorPawn->GetPlayerState<ADriftwakePlayerState>())
		{
			Inventory = PS->GetInventory();
		}
	}
	if (!Inventory)
	{
		return;
	}

	bOpened = true;
	for (const FDriftwakeItemStack& Stack : Contents)
	{
		Inventory->AddItem(Stack);
	}
	Contents.Reset();
	RevealContentsLook();
}

FText ALootContainer::GetInteractPrompt() const
{
	return bOpened ? FText::FromString(TEXT("Empty")) : FText::FromString(TEXT("Open"));
}

bool ALootContainer::CanInteract(const APawn* InstigatorPawn) const
{
	return InstigatorPawn != nullptr && !bOpened;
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
		MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.35f, 0.34f, 0.32f));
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
		MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.2f, 0.2f, 0.22f));
	}
}
