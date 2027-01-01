// Copyright Driftwake. All Rights Reserved.

#include "Framework/DriftwakePlayerController.h"
#include "Input/DriftwakeInputConfig.h"
#include "UI/DriftwakeHUDWidget.h"
#include "Raids/UI/StarMapWidget.h"
#include "UI/InventoryWidget.h"
#include "UI/PlanetMapWidget.h"
#include "UI/ConfirmMenuWidget.h"
#include "Raids/UI/AtmosphereExitWidget.h"
#include "Raids/UI/RespawnWidget.h"
#include "Characters/DriftwakeCharacter.h"
#include "Ships/DriftwakeShipPawn.h"
#include "Raids/StarMapSubsystem.h"
#include "Loot/HomesteadPlot.h"
#include "Raids/RespawnSubsystem.h"
#include "Framework/DriftwakeGameState.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Blueprint/UserWidget.h"
#include "Engine/LocalPlayer.h"
#include "Kismet/GameplayStatics.h"

ADriftwakePlayerController::ADriftwakePlayerController()
{
	bShowMouseCursor = false;
	bEnableClickEvents = false;
	bEnableMouseOverEvents = false;
}

void ADriftwakePlayerController::BeginPlay()
{
	Super::BeginPlay();

	InputConfig = NewObject<UDriftwakeInputConfig>(this, TEXT("InputConfig"));
	InputConfig->EnsureReady(this);

	if (IsLocalController())
	{
		EnsureWidgets();
		RefreshCursorMode();
	}
}

void ADriftwakePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	BindControllerInput();
}

void ADriftwakePlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	if (Cast<ADriftwakeShipPawn>(InPawn))
	{
		ApplyShipMapping();
	}
	else
	{
		ApplyOnFootMapping();
	}
}

void ADriftwakePlayerController::AcknowledgePossession(APawn* P)
{
	Super::AcknowledgePossession(P);
	if (Cast<ADriftwakeShipPawn>(P))
	{
		ApplyShipMapping();
	}
	else
	{
		ApplyOnFootMapping();
	}
}

void ADriftwakePlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	if (HUDWidget)
	{
		HUDWidget->RefreshFromPawn(GetPawn());
	}
}

void ADriftwakePlayerController::EnsureWidgets()
{
	if (!HUDWidget)
	{
		HUDWidget = CreateWidget<UDriftwakeHUDWidget>(this, UDriftwakeHUDWidget::StaticClass());
		if (HUDWidget)
		{
			HUDWidget->AddToViewport(0);
		}
	}
	if (!StarMapWidget)
	{
		StarMapWidget = CreateWidget<UStarMapWidget>(this, UStarMapWidget::StaticClass());
	}
	if (!InventoryWidget)
	{
		InventoryWidget = CreateWidget<UInventoryWidget>(this, UInventoryWidget::StaticClass());
	}
	if (!PlanetMapWidget)
	{
		PlanetMapWidget = CreateWidget<UPlanetMapWidget>(this, UPlanetMapWidget::StaticClass());
	}
	if (!ConfirmMenuWidget)
	{
		ConfirmMenuWidget = CreateWidget<UConfirmMenuWidget>(this, UConfirmMenuWidget::StaticClass());
		if (ConfirmMenuWidget)
		{
			ConfirmMenuWidget->OnConfirm.BindUObject(this, &ADriftwakePlayerController::OnConfirmMenuAccepted);
			ConfirmMenuWidget->OnCancel.BindUObject(this, &ADriftwakePlayerController::OnConfirmMenuCancelled);
		}
	}
	if (!AtmosphereWidget)
	{
		AtmosphereWidget = CreateWidget<UAtmosphereExitWidget>(this, UAtmosphereExitWidget::StaticClass());
		if (AtmosphereWidget)
		{
			AtmosphereWidget->AddToViewport(20);
			AtmosphereWidget->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	if (!RespawnWidget)
	{
		RespawnWidget = CreateWidget<URespawnWidget>(this, URespawnWidget::StaticClass());
	}
}

void ADriftwakePlayerController::BindControllerInput()
{
	if (!InputConfig)
	{
		InputConfig = NewObject<UDriftwakeInputConfig>(this, TEXT("InputConfig"));
		InputConfig->EnsureReady(this);
	}

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent))
	{
		EIC->BindAction(InputConfig->Inventory, ETriggerEvent::Started, this, &ADriftwakePlayerController::OnInventoryPressed);
		EIC->BindAction(InputConfig->Map, ETriggerEvent::Started, this, &ADriftwakePlayerController::OnMapPressed);
		EIC->BindAction(InputConfig->DebugOverlay, ETriggerEvent::Started, this, &ADriftwakePlayerController::OnDebugOverlayPressed);
	}
}

void ADriftwakePlayerController::ApplyOnFootMapping()
{
	if (!IsLocalController() || !InputConfig)
	{
		return;
	}
	if (ULocalPlayer* LP = GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Sub = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			Sub->ClearAllMappings();
			Sub->AddMappingContext(InputConfig->OnFootContext, 0);
		}
	}
}

void ADriftwakePlayerController::ApplyShipMapping()
{
	if (!IsLocalController() || !InputConfig)
	{
		return;
	}
	if (ULocalPlayer* LP = GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Sub = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			Sub->ClearAllMappings();
			Sub->AddMappingContext(InputConfig->ShipContext, 0);
		}
	}
}

bool ADriftwakePlayerController::IsAnyMenuOpen() const
{
	return bInventoryOpen || bPlanetMapOpen || bStarMapOpen || bConfirmOpen || bRespawnOpen;
}

void ADriftwakePlayerController::RefreshCursorMode()
{
	const bool bMenu = IsAnyMenuOpen();
	SetMenuCursorVisible(bMenu);
}

void ADriftwakePlayerController::SetMenuCursorVisible(bool bVisible)
{
	bShowMouseCursor = bVisible;
	if (bVisible)
	{
		FInputModeGameAndUI Mode;
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		Mode.SetHideCursorDuringCapture(false);
		SetInputMode(Mode);
	}
	else
	{
		FInputModeGameOnly Mode;
		SetInputMode(Mode);
	}
}

void ADriftwakePlayerController::OnInventoryPressed()
{
	ToggleInventory();
}

void ADriftwakePlayerController::OnMapPressed()
{
	if (bStarMapOpen)
	{
		return;
	}

	const ADriftwakeGameState* GS = GetWorld() ? GetWorld()->GetGameState<ADriftwakeGameState>() : nullptr;
	if (!GS)
	{
		return;
	}

	// Detailed district / hex map is only viewable while on that planet.
	TogglePlanetMap();
}

void ADriftwakePlayerController::ToggleInventory()
{
	EnsureWidgets();
	bInventoryOpen = !bInventoryOpen;
	if (InventoryWidget)
	{
		if (bInventoryOpen)
		{
			InventoryWidget->AddToViewport(10);
			InventoryWidget->RefreshFromController(this);
		}
		else
		{
			InventoryWidget->RemoveFromParent();
		}
	}
	RefreshCursorMode();
}

void ADriftwakePlayerController::TogglePlanetMap()
{
	EnsureWidgets();
	bPlanetMapOpen = !bPlanetMapOpen;
	if (PlanetMapWidget)
	{
		if (bPlanetMapOpen)
		{
			PlanetMapWidget->AddToViewport(10);
			PlanetMapWidget->RefreshForCurrentPlanet(this);
		}
		else
		{
			PlanetMapWidget->RemoveFromParent();
		}
	}
	RefreshCursorMode();
}

void ADriftwakePlayerController::ShowStarMap()
{
	EnsureWidgets();
	bStarMapOpen = true;
	bPlanetMapOpen = false;
	if (PlanetMapWidget)
	{
		PlanetMapWidget->RemoveFromParent();
	}
	if (StarMapWidget)
	{
		StarMapWidget->AddToViewport(30);
		StarMapWidget->ResetView();
	}
	RefreshCursorMode();
}

void ADriftwakePlayerController::HideStarMap()
{
	bStarMapOpen = false;
	if (StarMapWidget)
	{
		StarMapWidget->RemoveFromParent();
	}
	RefreshCursorMode();
}

void ADriftwakePlayerController::ShowConfirmMenu(const FText& Title, const FText& Body)
{
	EnsureWidgets();
	bConfirmOpen = true;
	if (ConfirmMenuWidget)
	{
		ConfirmMenuWidget->AddToViewport(25);
		ConfirmMenuWidget->Setup(Title, Body);
	}
	RefreshCursorMode();
}

void ADriftwakePlayerController::HideConfirmMenu()
{
	bConfirmOpen = false;
	if (ConfirmMenuWidget)
	{
		ConfirmMenuWidget->RemoveFromParent();
	}
	RefreshCursorMode();
}

void ADriftwakePlayerController::ShowRespawnMenu(float SecondsRemaining, bool bCanChooseHome)
{
	EnsureWidgets();
	bRespawnOpen = true;
	if (RespawnWidget)
	{
		RespawnWidget->AddToViewport(40);
		RespawnWidget->Setup(SecondsRemaining, bCanChooseHome);
	}
	RefreshCursorMode();
}

void ADriftwakePlayerController::HideRespawnMenu()
{
	bRespawnOpen = false;
	if (RespawnWidget)
	{
		RespawnWidget->RemoveFromParent();
	}
	RefreshCursorMode();
}

void ADriftwakePlayerController::SetAtmosphereHoldProgress(float Progress, bool bVisible)
{
	EnsureWidgets();
	if (AtmosphereWidget)
	{
		AtmosphereWidget->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		AtmosphereWidget->SetProgress(Progress);
	}
}

void ADriftwakePlayerController::ShowHitmarker(bool bKill)
{
	if (HUDWidget)
	{
		HUDWidget->FlashHitmarker(bKill);
	}
}

void ADriftwakePlayerController::OnDebugOverlayPressed()
{
	ToggleDebugOverlay();
}

void ADriftwakePlayerController::ToggleDebugOverlay()
{
	EnsureWidgets();
	if (HUDWidget)
	{
		HUDWidget->ToggleDebugOverlay();
	}
}

void ADriftwakePlayerController::SetPendingHomesteadPlot(FName PlotId)
{
	PendingHomesteadPlotId = PlotId;
}

void ADriftwakePlayerController::OnConfirmMenuAccepted()
{
	if (!PendingHomesteadPlotId.IsNone())
	{
		ServerConfirmHomesteadPlot(PendingHomesteadPlotId);
		PendingHomesteadPlotId = NAME_None;
	}
	HideConfirmMenu();
}

void ADriftwakePlayerController::OnConfirmMenuCancelled()
{
	PendingHomesteadPlotId = NAME_None;
	HideConfirmMenu();
}

void ADriftwakePlayerController::ServerConfirmHomesteadPlot_Implementation(FName PlotId)
{
	TArray<AActor*> Plots;
	UGameplayStatics::GetAllActorsOfClass(this, AHomesteadPlot::StaticClass(), Plots);
	for (AActor* Actor : Plots)
	{
		if (AHomesteadPlot* Plot = Cast<AHomesteadPlot>(Actor))
		{
			if (Plot->GetPlotId() == PlotId)
			{
				Plot->ConfirmClaim(GetPawn());
				break;
			}
		}
	}
}

void ADriftwakePlayerController::ServerChooseRespawn_Implementation(EDriftwakeRespawnChoice Choice)
{
	if (URespawnSubsystem* Respawn = GetWorld()->GetSubsystem<URespawnSubsystem>())
	{
		Respawn->ConfirmRespawn(this, Choice);
	}
}

void ADriftwakePlayerController::ServerTravelToPlanet_Implementation(EDriftwakePlanet Planet)
{
	if (UStarMapSubsystem* StarMap = GetGameInstance()->GetSubsystem<UStarMapSubsystem>())
	{
		StarMap->TravelToPlanet(Planet);
	}
}

void ADriftwakePlayerController::ServerRequestAtmosphereExit_Implementation()
{
	if (UStarMapSubsystem* StarMap = GetGameInstance()->GetSubsystem<UStarMapSubsystem>())
	{
		StarMap->BeginAtmosphereExit(this);
	}
}
