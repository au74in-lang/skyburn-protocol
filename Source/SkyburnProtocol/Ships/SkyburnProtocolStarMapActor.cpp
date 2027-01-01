// Copyright Skyburn Protocol. All Rights Reserved.

#include "Ships/SkyburnProtocolStarMapActor.h"
#include "Ships/SkyburnProtocolStarMapOverlayWidget.h"
#include "Framework/SkyburnProtocolPlayerController.h"
#include "Framework/SkyburnProtocolGameInstance.h"
#include "Core/SkyburnProtocolDataCatalog.h"
#include "Raids/StarMapSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "Blueprint/UserWidget.h"

ASkyburnProtocolStarMapActor::ASkyburnProtocolStarMapActor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	MapCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("MapCamera"));
	MapCamera->SetupAttachment(Root);
	MapCamera->SetRelativeLocation(OverviewLocation);
	MapCamera->SetRelativeRotation(OverviewRotation);
	MapCamera->SetFieldOfView(70.f);

	auto MakePlanet = [this](const FName& Name, const FVector& Location, float Scale) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Mesh->SetupAttachment(Root);
		Mesh->SetRelativeLocation(Location);
		Mesh->SetRelativeScale3D(FVector(Scale));
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
		Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		Mesh->SetGenerateOverlapEvents(false);
		static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		if (SphereMesh.Succeeded())
		{
			Mesh->SetStaticMesh(SphereMesh.Object);
		}
		return Mesh;
	};

	HavenPlanet = MakePlanet(TEXT("HavenPlanet"), FVector(0.f, -620.f, 40.f), 2.4f);
	HomesteadPlanet = MakePlanet(TEXT("HomesteadPlanet"), FVector(80.f, 0.f, -20.f), 2.8f);
	AshwakePlanet = MakePlanet(TEXT("AshwakePlanet"), FVector(-40.f, 640.f, 60.f), 2.6f);
}

void ASkyburnProtocolStarMapActor::BeginPlay()
{
	Super::BeginPlay();
	BuildPlanets();
}

void ASkyburnProtocolStarMapActor::BuildPlanets()
{
	auto Tint = [](UStaticMeshComponent* Mesh, const FLinearColor& Color)
	{
		if (!Mesh)
		{
			return;
		}
		if (UMaterialInstanceDynamic* MID = Mesh->CreateAndSetMaterialInstanceDynamic(0))
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
			MID->SetVectorParameterValue(TEXT("BaseColorTint"), Color);
		}
	};

	Tint(HavenPlanet, FLinearColor(0.62f, 0.7f, 0.82f));
	Tint(HomesteadPlanet, FLinearColor(0.38f, 0.55f, 0.32f));
	Tint(AshwakePlanet, FLinearColor(0.62f, 0.28f, 0.18f));
}

void ASkyburnProtocolStarMapActor::OpenFor(APlayerController* Controller)
{
	ViewingController = Controller;
	bOpen = true;
	ClearSelection();

	if (Controller)
	{
		Controller->SetViewTargetWithBlend(this, 0.85f);
		Controller->bShowMouseCursor = true;
		Controller->bEnableClickEvents = true;
		Controller->bEnableMouseOverEvents = true;
		FInputModeGameAndUI Mode;
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		Mode.SetHideCursorDuringCapture(false);
		Controller->SetInputMode(Mode);

		if (!Overlay)
		{
			Overlay = CreateWidget<USkyburnProtocolStarMapOverlayWidget>(Controller, USkyburnProtocolStarMapOverlayWidget::StaticClass());
		}
		if (Overlay)
		{
			Overlay->BindStarMap(this);
			Overlay->AddToViewport(35);
			Overlay->ClearSelection();
		}
	}
}

void ASkyburnProtocolStarMapActor::CloseMap()
{
	bOpen = false;
	if (Overlay)
	{
		Overlay->RemoveFromParent();
	}
	if (APlayerController* PC = ViewingController.Get())
	{
		if (APawn* Pawn = PC->GetPawn())
		{
			PC->SetViewTargetWithBlend(Pawn, 0.4f);
		}
	}
}

void ASkyburnProtocolStarMapActor::ClearSelection()
{
	bZoomed = false;
	CameraTargetLocation = OverviewLocation;
	CameraTargetRotation = OverviewRotation;
	if (Overlay)
	{
		Overlay->ClearSelection();
	}
}

void ASkyburnProtocolStarMapActor::SelectPlanet(ESkyburnProtocolPlanet Planet)
{
	SelectedPlanet = Planet;
	bZoomed = true;

	UStaticMeshComponent* Target = HavenPlanet;
	if (Planet == ESkyburnProtocolPlanet::Homestead) Target = HomesteadPlanet;
	if (Planet == ESkyburnProtocolPlanet::Ashwake) Target = AshwakePlanet;

	if (Target)
	{
		const FVector PlanetLoc = Target->GetRelativeLocation();
		CameraTargetLocation = PlanetLoc + FVector(-420.f, 0.f, 80.f);
		CameraTargetRotation = (PlanetLoc - CameraTargetLocation).Rotation();
	}

	if (Overlay)
	{
		Overlay->ShowAvailability(Planet, NameFor(Planet), AvailabilityFor(Planet));
	}
}

void ASkyburnProtocolStarMapActor::ConfirmTravel()
{
	if (!bZoomed)
	{
		return;
	}

	if (ASkyburnProtocolPlayerController* PC = Cast<ASkyburnProtocolPlayerController>(ViewingController.Get()))
	{
		PC->HideStarMap();
		PC->ServerTravelToPlanet(SelectedPlanet);
	}
	else if (UGameInstance* GI = GetGameInstance())
	{
		if (UStarMapSubsystem* StarMap = GI->GetSubsystem<UStarMapSubsystem>())
		{
			StarMap->TravelToPlanet(SelectedPlanet);
		}
	}

	CloseMap();
}

ESkyburnProtocolPlanet ASkyburnProtocolStarMapActor::PlanetFromComponent(const UPrimitiveComponent* Component) const
{
	if (Component == HomesteadPlanet) return ESkyburnProtocolPlanet::Homestead;
	if (Component == AshwakePlanet) return ESkyburnProtocolPlanet::Ashwake;
	return ESkyburnProtocolPlanet::Haven;
}

FText ASkyburnProtocolStarMapActor::NameFor(ESkyburnProtocolPlanet Planet) const
{
	if (USkyburnProtocolGameInstance* GI = GetGameInstance<USkyburnProtocolGameInstance>())
	{
		if (USkyburnProtocolDataCatalog* Catalog = GI->GetCatalog())
		{
			if (const FSkyburnProtocolPlanetInfo* Info = Catalog->FindPlanet(Planet))
			{
				return Info->DisplayName;
			}
		}
	}

	switch (Planet)
	{
	case ESkyburnProtocolPlanet::Homestead: return FText::FromString(TEXT("Homestead"));
	case ESkyburnProtocolPlanet::Ashwake: return FText::FromString(TEXT("Ashwake"));
	default: return FText::FromString(TEXT("Haven"));
	}
}

FText ASkyburnProtocolStarMapActor::AvailabilityFor(ESkyburnProtocolPlanet Planet) const
{
	if (USkyburnProtocolGameInstance* GI = GetGameInstance<USkyburnProtocolGameInstance>())
	{
		if (USkyburnProtocolDataCatalog* Catalog = GI->GetCatalog())
		{
			if (const FSkyburnProtocolPlanetInfo* Info = Catalog->FindPlanet(Planet))
			{
				return Info->Summary;
			}
		}
	}

	switch (Planet)
	{
	case ESkyburnProtocolPlanet::Homestead:
		return FText::FromString(TEXT("Plots, homes, research, and business. Can be raided."));
	case ESkyburnProtocolPlanet::Ashwake:
		return FText::FromString(TEXT("Raid instance. Loot, Skyburns, vaults, extract by ship."));
	default:
		return FText::FromString(TEXT("Safe spawn. Casino, cosmetics, and quests. No combat."));
	}
}

void ASkyburnProtocolStarMapActor::UpdateHoverAndClick()
{
	APlayerController* PC = ViewingController.Get();
	if (!PC || !bOpen)
	{
		return;
	}

	if (PC->WasInputKeyJustPressed(EKeys::Escape))
	{
		ClearSelection();
	}

	FHitResult Hit;
	const bool bHit = PC->GetHitResultUnderCursor(ECC_Visibility, false, Hit);
	bHasHover = false;
	if (bHit)
	{
		if (Hit.GetComponent() == HavenPlanet || Hit.GetComponent() == HomesteadPlanet || Hit.GetComponent() == AshwakePlanet)
		{
			bHasHover = true;
			HoveredPlanet = PlanetFromComponent(Hit.GetComponent());
		}
	}

	if (Overlay)
	{
		Overlay->SetHoverName(bHasHover ? NameFor(HoveredPlanet) : FText::GetEmpty());
	}

	if (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
	{
		if (bHasHover)
		{
			SelectPlanet(HoveredPlanet);
		}
		else if (!Hit.bBlockingHit)
		{
			ClearSelection();
		}
	}
}

void ASkyburnProtocolStarMapActor::UpdateCamera(float DeltaSeconds)
{
	if (!MapCamera)
	{
		return;
	}

	const FVector NewLoc = FMath::VInterpTo(MapCamera->GetRelativeLocation(), CameraTargetLocation, DeltaSeconds, 3.2f);
	const FRotator NewRot = FMath::RInterpTo(MapCamera->GetRelativeRotation(), CameraTargetRotation, DeltaSeconds, 3.2f);
	MapCamera->SetRelativeLocation(NewLoc);
	MapCamera->SetRelativeRotation(NewRot);
}

void ASkyburnProtocolStarMapActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	auto Spin = [DeltaSeconds](UStaticMeshComponent* Mesh, float Speed)
	{
		if (Mesh)
		{
			Mesh->AddRelativeRotation(FRotator(0.f, Speed * DeltaSeconds, 0.f));
		}
	};
	Spin(HavenPlanet, 12.f);
	Spin(HomesteadPlanet, 8.f);
	Spin(AshwakePlanet, 16.f);

	if (bOpen)
	{
		UpdateHoverAndClick();
		UpdateCamera(DeltaSeconds);
	}
}
