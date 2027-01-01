// Copyright Skyburn Protocol. All Rights Reserved.

#include "Loot/HomesteadPlot.h"
#include "Loot/SkyburnProtocolEconomyCatalog.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "GameFramework/Pawn.h"
#include "World/WorldSiteMarker.h"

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

void AHomesteadPlot::BeginPlay()
{
	Super::BeginPlay();
	if (USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(this))
	{
		if (const FSkyburnProtocolPlotRow* Row = Catalog->FindPlot(PlotId))
		{
			ClaimCost = Row->Price;
		}
	}

	const FName PadId(*FString::Printf(TEXT("PlotPad_%s"), *PlotId.ToString()));
	if (AWorldSiteMarker* Pad = AWorldSiteMarker::FindById(this, PadId))
	{
		SetActorLocation(Pad->GetActorLocation() + FVector(0.f, 0.f, 20.f));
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

	ASkyburnProtocolPlayerController* PC = Cast<ASkyburnProtocolPlayerController>(InstigatorPawn->GetController());
	if (!PC)
	{
		return;
	}

	const FText Title = FText::FromString(TEXT("Claim this plot?"));
	const FText Body = FText::FromString(FString::Printf(
		TEXT("You lose: %d scrip.\nYou gain: a T1 surface home on this plot.\nOwnership is instant."),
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
	if (FVector::Dist(InstigatorPawn->GetActorLocation(), GetActorLocation()) > 480.f)
	{
		return;
	}

	ASkyburnProtocolPlayerState* PS = InstigatorPawn->GetPlayerState<ASkyburnProtocolPlayerState>();
	if (USkyburnProtocolEconomyCatalog* Catalog = USkyburnProtocolEconomyCatalog::Get(this))
	{
		if (const FSkyburnProtocolPlotRow* Row = Catalog->FindPlot(PlotId))
		{
			ClaimCost = Row->Price;
		}
	}
	if (!PS || ClaimCost < 0 || !PS->SpendCurrency(ClaimCost))
	{
		return;
	}

	bOwned = true;
	OwnerName = PS->GetPlayerName();
	PS->SetHomePlotId(PlotId);
	PS->SetHomeTier(GrantedTier);

	if (ASkyburnProtocolPlayerController* PC = Cast<ASkyburnProtocolPlayerController>(InstigatorPawn->GetController()))
	{
		PC->HideConfirmMenu();
	}
}
