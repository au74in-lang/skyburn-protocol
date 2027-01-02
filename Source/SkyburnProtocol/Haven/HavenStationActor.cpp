// Copyright Skyburn Protocol. All Rights Reserved.

#include "Haven/HavenStationActor.h"
#include "Haven/HavenMeshUtil.h"
#include "Haven/HavenPlayerComponent.h"
#include "UI/Haven/HavenContextPromptWidget.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

AHavenStationActor::AHavenStationActor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	PromptWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("PromptWidget"));
	PromptWidget->SetupAttachment(Mesh);
	PromptWidget->SetRelativeLocation(FVector(0.f, 0.f, 90.f));
	PromptWidget->SetWidgetSpace(EWidgetSpace::World);
	PromptWidget->SetWorldScale3D(FVector(0.45f));
	PromptWidget->SetDrawAtDesiredSize(true);
	PromptWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DisplayName = FText::FromString(TEXT("Haven station"));
	PromptAction = FText::FromString(TEXT("Use"));
}

void AHavenStationActor::BeginPlay()
{
	Super::BeginPlay();
	HavenApplyGreyboxMesh(Mesh, TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(0.8f, 0.8f, 1.1f), FLinearColor(0.12f, 0.12f, 0.14f));
	SetupPrompt();
}

void AHavenStationActor::SetupPrompt()
{
	if (!PromptWidget)
	{
		return;
	}
	PromptWidget->SetWidgetClass(UHavenContextPromptWidget::StaticClass());
	PromptWidget->InitWidget();
	PromptInstance = Cast<UHavenContextPromptWidget>(PromptWidget->GetUserWidgetObject());
	if (PromptInstance)
	{
		PromptInstance->SetPrompt(PromptAction);
		PromptInstance->SetPromptAlpha(0.f);
	}
}

void AHavenStationActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	RefreshPromptFade();
}

FVector AHavenStationActor::GetPromptWorldLocation() const
{
	return PromptWidget ? PromptWidget->GetComponentLocation() : GetActorLocation() + FVector(0.f, 0.f, 90.f);
}

float AHavenStationActor::GetPromptAlphaFor(const APawn* Viewer) const
{
	if (!Viewer)
	{
		return 0.f;
	}
	const float Dist = FVector::Dist(Viewer->GetActorLocation(), GetActorLocation());
	if (Dist >= HavenInteract::PromptFadeStartCm)
	{
		return 0.f;
	}
	if (Dist <= HavenInteract::PromptFullCm)
	{
		return 1.f;
	}
	return 1.f - ((Dist - HavenInteract::PromptFullCm) / (HavenInteract::PromptFadeStartCm - HavenInteract::PromptFullCm));
}

void AHavenStationActor::RefreshPromptFade()
{
	APawn* LocalPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	float Alpha = GetPromptAlphaFor(LocalPawn);
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (UHavenPlayerComponent* Haven = PC->FindComponentByClass<UHavenPlayerComponent>())
		{
			if (Haven->IsBlockingUi())
			{
				Alpha = 0.f;
			}
		}
	}
	if (PromptInstance)
	{
		const bool bCasino = StationKind == EHavenStationKind::RouletteTable
			|| StationKind == EHavenStationKind::CasinoTable
			|| StationKind == EHavenStationKind::SlotMachine
			|| StationKind == EHavenStationKind::CasinoDealer;
		if (bCasino)
		{
			PromptInstance->SetVerticalCasinoPrompt();
		}
		else
		{
			PromptInstance->SetPrompt(PromptAction);
		}
		PromptInstance->SetPromptAlpha(Alpha);
	}
	if (PromptWidget)
	{
		PromptWidget->SetVisibility(Alpha > 0.02f);
	}
}

bool AHavenStationActor::CanInteract(const APawn* InstigatorPawn) const
{
	return InstigatorPawn && FVector::Dist(InstigatorPawn->GetActorLocation(), GetActorLocation()) <= HavenInteract::InteractRangeCm + 80.f;
}

FText AHavenStationActor::GetInteractPrompt() const
{
	const bool bCasino = StationKind == EHavenStationKind::RouletteTable
		|| StationKind == EHavenStationKind::CasinoTable
		|| StationKind == EHavenStationKind::SlotMachine
		|| StationKind == EHavenStationKind::CasinoDealer;
	return bCasino ? FText::GetEmpty() : PromptAction;
}

void AHavenStationActor::Interact(APawn* InstigatorPawn)
{
	if (!CanInteract(InstigatorPawn))
	{
		return;
	}
	HandleInteract(InstigatorPawn);
}

void AHavenStationActor::HandleInteract(APawn* InstigatorPawn)
{
	if (UHavenPlayerComponent* HavenPC = UHavenPlayerComponent::FindOrAdd(InstigatorPawn ? Cast<APlayerController>(InstigatorPawn->GetController()) : nullptr))
	{
		HavenPC->OpenStation(this);
	}
}
