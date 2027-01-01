// Copyright Driftwake. All Rights Reserved.

#include "Loot/HomesteadPlot.h"
#include "Framework/DriftwakePlayerController.h"
#include "Framework/DriftwakePlayerState.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "GameFramework/Pawn.h"

AHomesteadPlot::AHomesteadPlot()
{
	bReplicates = true;

	Bounds = CreateDefaultSubobject<UBoxComponent>(TEXT("Bounds"));
	Bounds->InitBoxExtent(FVector(400.f, 400.f, 40.f));
	Bounds->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	SetRootComponent(Bounds);

	Marker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Marker"));
	Marker->SetupAttachment(Bounds);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Marker->SetStaticMesh(CubeMesh.Object);
		Marker->SetRelativeScale3D(FVector(8.f, 8.f, 0.15f));
	}
}

void AHomesteadPlot::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHomesteadPlot, PlotId);
	DOREPLIFETIME(AHomesteadPlot, bOwned);
	DOREPLIFETIME(AHomesteadPlot, OwnerName);
}

void AHomesteadPlot::Interact(APawn* InstigatorPawn)
{
	BeginClaim(InstigatorPawn);
}

FText AHomesteadPlot::GetInteractPrompt() const
{
	return bOwned ? FText::FromString(TEXT("Owned plot")) : FText::FromString(TEXT("Claim plot"));
}

void AHomesteadPlot::BeginClaim(APawn* InstigatorPawn)
{
	if (!InstigatorPawn || bOwned)
	{
		return;
	}

	ADriftwakePlayerController* PC = Cast<ADriftwakePlayerController>(InstigatorPawn->GetController());
	if (!PC)
	{
		return;
	}

	const FText Title = FText::FromString(TEXT("Claim this plot?"));
	const FText Body = FText::FromString(FString::Printf(
		TEXT("You lose: %d Haven chips.\nYou gain: a T1 surface home on this plot.\nOwnership is instant."),
		ClaimCost));
	PC->SetPendingHomesteadPlot(PlotId);
	PC->ShowConfirmMenu(Title, Body);
}

void AHomesteadPlot::ConfirmClaim(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !InstigatorPawn || bOwned)
	{
		return;
	}

	ADriftwakePlayerState* PS = InstigatorPawn->GetPlayerState<ADriftwakePlayerState>();
	if (!PS || !PS->SpendCurrency(ClaimCost))
	{
		return;
	}

	bOwned = true;
	OwnerName = PS->GetPlayerName();
	PS->SetHomePlotId(PlotId);
	PS->SetHomeTier(GrantedTier);

	if (ADriftwakePlayerController* PC = Cast<ADriftwakePlayerController>(InstigatorPawn->GetController()))
	{
		PC->HideConfirmMenu();
	}
}
