// Copyright Skyburn Protocol. All Rights Reserved.

#include "Framework/SkyburnProtocolPlayerController.h"
#include "Loot/Inventory/InventoryComponent.h"
#include "Input/SkyburnProtocolInputConfig.h"
#include "UI/SkyburnProtocolHUDWidget.h"
#include "Raids/UI/StarMapWidget.h"
#include "UI/InventoryWidget.h"
#include "UI/PlanetMapWidget.h"
#include "UI/ConfirmMenuWidget.h"
#include "UI/CasinoWidget.h"
#include "UI/CosmeticsWidget.h"
#include "UI/QuestWidget.h"
#include "UI/PauseMenuWidget.h"
#include "UI/HomeMenuWidget.h"
#include "Raids/UI/AtmosphereExitWidget.h"
#include "Raids/UI/RespawnWidget.h"
#include "Characters/SkyburnProtocolCharacter.h"
#include "Ships/SkyburnProtocolShipPawn.h"
#include "Raids/StarMapSubsystem.h"
#include "Loot/HomesteadPlot.h"
#include "Raids/RespawnSubsystem.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Combat/SkyburnProtocolWeaponCatalog.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Blueprint/UserWidget.h"
#include "Engine/LocalPlayer.h"
#include "Kismet/GameplayStatics.h"
#include "Framework/SkyburnProtocolGameInstance.h"
#include "Engine/Engine.h"
#include "Haven/HavenPlayerComponent.h"
#include "Blueprint/WidgetBlueprintLibrary.h"

ASkyburnProtocolPlayerController::ASkyburnProtocolPlayerController()
{
	bShowMouseCursor = false;
	bEnableClickEvents = false;
	bEnableMouseOverEvents = false;
}

void ASkyburnProtocolPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (PlayerCameraManager)
	{
		// On-foot third-person pitch is kept tight so the view never reaches the sky or the feet.
		PlayerCameraManager->ViewPitchMin = -30.f;
		PlayerCameraManager->ViewPitchMax = 25.f;
	}

	InputConfig = NewObject<USkyburnProtocolInputConfig>(this, TEXT("InputConfig"));
	InputConfig->EnsureReady(this);

	if (IsLocalController())
	{
		EnsureWidgets();
		if (USkyburnProtocolGameInstance* GI = GetGameInstance<USkyburnProtocolGameInstance>())
		{
			if (GI->bDeathOverlayTravel && RespawnWidget)
			{
				DeathOverlayState = 2;
				DeathOverlayOpacity = 1.f;
				DeathPreviousPawn = nullptr;
				DeathRespawnPawn = nullptr;
				DeathRespawnFrames = 0;
				RespawnWidget->ShowRespawning();
				RespawnWidget->SetOverlayOpacity(1.f);
				RespawnWidget->SetVisibility(ESlateVisibility::Visible);
				RespawnWidget->AddToViewport(10000);
				UE_LOG(LogTemp, Log, TEXT("DEATHOVERLAY continued after travel"));
			}
		}
		RefreshCursorMode();
	}
}

void ASkyburnProtocolPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	BindControllerInput();
}

void ASkyburnProtocolPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	if (InPawn)
	{
		SetControlRotation(InPawn->GetActorRotation());
	}
	if (Cast<ASkyburnProtocolShipPawn>(InPawn))
	{
		ApplyShipMapping();
	}
	else
	{
		ApplyOnFootMapping();
	}
}

void ASkyburnProtocolPlayerController::AcknowledgePossession(APawn* P)
{
	Super::AcknowledgePossession(P);
	if (Cast<ASkyburnProtocolShipPawn>(P))
	{
		ApplyShipMapping();
	}
	else
	{
		ApplyOnFootMapping();
	}
}

void ASkyburnProtocolPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	UpdateDeathOverlay(DeltaTime);
	if (PlayerCameraManager)
	{
		if (const ASkyburnProtocolCharacter* PitchChar = Cast<ASkyburnProtocolCharacter>(GetPawn()))
		{
			// Unarmed: -30 (down) .. +25 (up). Aiming with a gun: -45 .. +40. Free look clamps itself to +/-15 around its start pitch.
			const bool bAimingGun = PitchChar->IsADS() && PitchChar->IsGunDrawn();
			PlayerCameraManager->ViewPitchMin = bAimingGun ? -45.f : -30.f;
			PlayerCameraManager->ViewPitchMax = bAimingGun ? 40.f : 25.f;
		}
		else
		{
			PlayerCameraManager->ViewPitchMin = -60.f;
			PlayerCameraManager->ViewPitchMax = 60.f;
		}
	}
	if (bPauseOpen)
	{
		if (bInventoryOpen && InventoryWidget) { InventoryWidget->SetVisibility(ESlateVisibility::Collapsed); }
		if (bPlanetMapOpen && PlanetMapWidget) { PlanetMapWidget->SetVisibility(ESlateVisibility::Collapsed); }
		if (bStarMapOpen && StarMapWidget) { StarMapWidget->SetVisibility(ESlateVisibility::Collapsed); }
	}
	if (HUDWidget)
	{
		const bool bInShip = Cast<ASkyburnProtocolShipPawn>(GetPawn()) != nullptr;
		HUDWidget->SetVisibility(bInShip ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
		if (!bInShip)
		{
			HUDWidget->RefreshFromPawn(GetPawn());
		}
	}
	if (bHasWorldPing)
	{
		if (const APawn* WaypointPawn = GetPawn())
		{
			if (FVector::Dist(WaypointPawn->GetActorLocation(), WorldPing) <= 500.f)
			{
				ClearWaypoint();
			}
		}
	}
}

void ASkyburnProtocolPlayerController::EnsureWidgets()
{
	if (!HUDWidget)
	{
		HUDWidget = CreateWidget<USkyburnProtocolHUDWidget>(this, USkyburnProtocolHUDWidget::StaticClass());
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
			ConfirmMenuWidget->OnConfirm.BindUObject(this, &ASkyburnProtocolPlayerController::OnConfirmMenuAccepted);
			ConfirmMenuWidget->OnCancel.BindUObject(this, &ASkyburnProtocolPlayerController::OnConfirmMenuCancelled);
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
	if (!CasinoWidget)
	{
		CasinoWidget = CreateWidget<UCasinoWidget>(this, UCasinoWidget::StaticClass());
		if (CasinoWidget)
		{
			CasinoWidget->OnBet.BindUObject(this, &ASkyburnProtocolPlayerController::OnCasinoBet);
			CasinoWidget->OnChoice.BindUObject(this, &ASkyburnProtocolPlayerController::OnCasinoChoice);
			CasinoWidget->OnClosed.BindUObject(this, &ASkyburnProtocolPlayerController::OnCasinoClosed);
		}
	}
	if (!CosmeticsWidget)
	{
		CosmeticsWidget = CreateWidget<UCosmeticsWidget>(this, UCosmeticsWidget::StaticClass());
		if (CosmeticsWidget)
		{
			CosmeticsWidget->OnPicked.BindUObject(this, &ASkyburnProtocolPlayerController::OnCosmeticPicked);
			CosmeticsWidget->OnClosed.BindUObject(this, &ASkyburnProtocolPlayerController::OnCosmeticsClosed);
		}
	}
	if (!QuestWidget)
	{
		QuestWidget = CreateWidget<UQuestWidget>(this, UQuestWidget::StaticClass());
		if (QuestWidget)
		{
			QuestWidget->OnAccept.BindUObject(this, &ASkyburnProtocolPlayerController::OnQuestAccept);
			QuestWidget->OnTurnIn.BindUObject(this, &ASkyburnProtocolPlayerController::OnQuestTurnIn);
			QuestWidget->OnClosed.BindUObject(this, &ASkyburnProtocolPlayerController::OnQuestClosed);
		}
	}
	if (!PauseMenuWidget)
	{
		PauseMenuWidget = CreateWidget<UPauseMenuWidget>(this, UPauseMenuWidget::StaticClass());
		if (PauseMenuWidget)
		{
			PauseMenuWidget->OnClosed.BindUObject(this, &ASkyburnProtocolPlayerController::OnPauseClosed);
			PauseMenuWidget->OnFOV.BindUObject(this, &ASkyburnProtocolPlayerController::OnPauseFOV);
			PauseMenuWidget->OnHeadBob.BindUObject(this, &ASkyburnProtocolPlayerController::OnPauseHeadBob);
			PauseMenuWidget->OnCameraPreset.BindUObject(this, &ASkyburnProtocolPlayerController::OnPauseCameraPreset);
		}
	}
	if (!HomeMenuWidget)
	{
		HomeMenuWidget = CreateWidget<UHomeMenuWidget>(this, UHomeMenuWidget::StaticClass());
		if (HomeMenuWidget)
		{
			HomeMenuWidget->OnClosed.BindUObject(this, &ASkyburnProtocolPlayerController::OnHomeClosed);
			HomeMenuWidget->OnUpgrade.BindUObject(this, &ASkyburnProtocolPlayerController::OnHomeUpgrade);
			HomeMenuWidget->OnResearch.BindUObject(this, &ASkyburnProtocolPlayerController::OnHomeResearch);
		}
	}
}

void ASkyburnProtocolPlayerController::BindControllerInput()
{
	if (!InputConfig)
	{
		InputConfig = NewObject<USkyburnProtocolInputConfig>(this, TEXT("InputConfig"));
		InputConfig->EnsureReady(this);
	}

	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent))
	{
		EIC->BindAction(InputConfig->Inventory, ETriggerEvent::Started, this, &ASkyburnProtocolPlayerController::OnInventoryPressed);
		EIC->BindAction(InputConfig->Map, ETriggerEvent::Started, this, &ASkyburnProtocolPlayerController::OnMapPressed);
		EIC->BindAction(InputConfig->DebugOverlay, ETriggerEvent::Started, this, &ASkyburnProtocolPlayerController::OnDebugOverlayPressed);
		EIC->BindAction(InputConfig->Pause, ETriggerEvent::Started, this, &ASkyburnProtocolPlayerController::OnPausePressed);
	}

	if (InputComponent)
	{
		InputComponent->BindKey(EKeys::LeftBracket, IE_Pressed, this, &ASkyburnProtocolPlayerController::DecreaseMouseSensitivity);
		InputComponent->BindKey(EKeys::RightBracket, IE_Pressed, this, &ASkyburnProtocolPlayerController::IncreaseMouseSensitivity);
		InputComponent->BindKey(EKeys::I, IE_Pressed, this, &ASkyburnProtocolPlayerController::OnInventoryPressed);
	}
}

float ASkyburnProtocolPlayerController::GetMouseSensitivity() const
{
	if (const USkyburnProtocolGameInstance* GI = GetGameInstance<USkyburnProtocolGameInstance>())
	{
		return FMath::Clamp(GI->MouseSensitivity, 0.05f, 2.f);
	}
	return 0.15f;
}

void ASkyburnProtocolPlayerController::AdjustMouseSensitivity(float Step)
{
	USkyburnProtocolGameInstance* GI = GetGameInstance<USkyburnProtocolGameInstance>();
	if (!GI)
	{
		return;
	}
	GI->MouseSensitivity = FMath::Clamp(GI->MouseSensitivity + Step, 0.05f, 2.f);
	GI->SaveConfig();
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(0x51A7, 1.4f, FColor(230, 230, 220), FString::Printf(TEXT("Sensitivity %.2f"), GI->MouseSensitivity));
	}
}

void ASkyburnProtocolPlayerController::DecreaseMouseSensitivity()
{
	AdjustMouseSensitivity(-0.02f);
}

void ASkyburnProtocolPlayerController::IncreaseMouseSensitivity()
{
	AdjustMouseSensitivity(0.02f);
}

void ASkyburnProtocolPlayerController::ApplyOnFootMapping()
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

void ASkyburnProtocolPlayerController::ApplyShipMapping()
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

bool ASkyburnProtocolPlayerController::IsAnyMenuOpen() const
{
	const UHavenPlayerComponent* Haven = FindComponentByClass<UHavenPlayerComponent>();
	return bInventoryOpen || bPlanetMapOpen || bStarMapOpen || bConfirmOpen || bRespawnOpen
		|| bCasinoOpen || bCosmeticsOpen || bQuestOpen || bPauseOpen || bHomeOpen
		|| (Haven && Haven->IsBlockingUi());
}

void ASkyburnProtocolPlayerController::RefreshCursorMode()
{
	SetMenuCursorVisible(IsAnyMenuOpen());
}

void ASkyburnProtocolPlayerController::SetMenuCursorVisible(bool bVisible)
{
	bShowMouseCursor = bVisible;
	if (bPlanetMapOpen && PlanetMapWidget)
	{
		FInputModeUIOnly Mode;
		Mode.SetWidgetToFocus(PlanetMapWidget->TakeWidget());
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(Mode);
		SetIgnoreLookInput(true);
		SetIgnoreMoveInput(true);
		return;
	}
	if (bVisible)
	{
		FInputModeGameAndUI Mode;
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		Mode.SetHideCursorDuringCapture(false);
		SetInputMode(Mode);
		if (bInventoryOpen)
		{
			SetIgnoreLookInput(true);
			SetIgnoreMoveInput(true);
		}
	}
	else
	{
		FInputModeGameOnly Mode;
		SetInputMode(Mode);
		ResetIgnoreLookInput();
		ResetIgnoreMoveInput();
	}
}

void ASkyburnProtocolPlayerController::PlaceOrTogglePing(const FVector& WorldLocation)
{
	if (bHasWorldPing && FVector::DistSquared(WorldPing, WorldLocation) < FMath::Square(400.f))
	{
		ClearWaypoint();
		return;
	}
	SetWaypoint(WorldLocation, TEXT("Pin"), NAME_None);
}

void ASkyburnProtocolPlayerController::SetWaypoint(const FVector& WorldLocation, const FString& Name, FName PoiId)
{
	bHasWorldPing = true;
	WorldPing = WorldLocation;
	WaypointName = Name;
	WaypointPoiId = PoiId;
	WaypointToast = FString::Printf(TEXT("Waypoint set: %s"), *Name);
}

void ASkyburnProtocolPlayerController::ClearWaypoint()
{
	bHasWorldPing = false;
	WorldPing = FVector::ZeroVector;
	WaypointName.Reset();
	WaypointPoiId = NAME_None;
}

void ASkyburnProtocolPlayerController::TogglePoiWaypoint(const FVector& WorldLocation, const FString& Name, FName PoiId)
{
	if (bHasWorldPing && WaypointPoiId == PoiId && !PoiId.IsNone())
	{
		ClearWaypoint();
		WaypointToast = TEXT("Waypoint cleared");
		return;
	}
	SetWaypoint(WorldLocation, Name, PoiId);
}

FString ASkyburnProtocolPlayerController::ConsumeWaypointToast()
{
	const FString Toast = WaypointToast;
	WaypointToast.Reset();
	return Toast;
}

void ASkyburnProtocolPlayerController::OnInventoryPressed() { ToggleInventory(); }

void ASkyburnProtocolPlayerController::OnMapPressed()
{
	// Log every map toggle so an unexpected open at spawn can be traced.
	UE_LOG(LogTemp, Log, TEXT("PLANETMAP key pressed, open=%d"), bPlanetMapOpen ? 1 : 0);
	if (bStarMapOpen)
	{
		return;
	}
	if (Cast<ASkyburnProtocolShipPawn>(GetPawn()))
	{
		return;
	}
	TogglePlanetMap(TEXT("M"));
}

void ASkyburnProtocolPlayerController::ToggleInventory()
{
	if (bInventoryOpen)
	{
		CloseInventory();
		return;
	}
	ActiveLootContainer.Reset();
	RevealedLoot.Reset();
	bStashColumnOpen = false;
	OpenInventory();
}

void ASkyburnProtocolPlayerController::TogglePlanetMap(const TCHAR* Source)
{
	EnsureWidgets();
	const bool bOpening = !bPlanetMapOpen;
	if (bOpening && FCString::Strcmp(Source, TEXT("M")) != 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("PLANETMAP open blocked source=%s"), Source);
		return;
	}
	bPlanetMapOpen = !bPlanetMapOpen;
	if (bPlanetMapOpen)
	{
		UE_LOG(LogTemp, Log, TEXT("PLANETMAP open source=%s"), Source);
	}
	else
	{
		UE_LOG(LogTemp, Log, TEXT("PLANETMAP close source=%s"), Source);
	}
	if (PlanetMapWidget)
	{
		if (bPlanetMapOpen)
		{
			PlanetMapWidget->SetVisibility(ESlateVisibility::Visible);
			PlanetMapWidget->AddToViewport(40);
			PlanetMapWidget->RefreshForCurrentPlanet(this);
			PlanetMapWidget->SetKeyboardFocus();
		}
		else
		{
			PlanetMapWidget->RemoveFromParent();
		}
	}
	RefreshCursorMode();
}

void ASkyburnProtocolPlayerController::ShowStarMap()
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

void ASkyburnProtocolPlayerController::HideStarMap()
{
	bStarMapOpen = false;
	if (StarMapWidget)
	{
		StarMapWidget->RemoveFromParent();
	}
	RefreshCursorMode();
}

void ASkyburnProtocolPlayerController::ShowConfirmMenu(const FText& Title, const FText& Body)
{
	if (!IsLocalController())
	{
		ClientShowConfirmMenu(Title, Body);
		return;
	}
	EnsureWidgets();
	bConfirmOpen = true;
	if (ConfirmMenuWidget)
	{
		ConfirmMenuWidget->AddToViewport(25);
		ConfirmMenuWidget->Setup(Title, Body);
	}
	RefreshCursorMode();
}

void ASkyburnProtocolPlayerController::ClientShowConfirmMenu_Implementation(const FText& Title, const FText& Body)
{
	ShowConfirmMenu(Title, Body);
}

void ASkyburnProtocolPlayerController::HideConfirmMenu()
{
	bConfirmOpen = false;
	if (ConfirmMenuWidget)
	{
		ConfirmMenuWidget->RemoveFromParent();
	}
	RefreshCursorMode();
}

void ASkyburnProtocolPlayerController::PrepareDeathOverlay()
{
	if (IsNetMode(NM_DedicatedServer) || !IsLocalController())
	{
		return;
	}
	EnsureWidgets();
	if (!RespawnWidget)
	{
		return;
	}

	if (DeathOverlayState != 1)
	{
		if (bInventoryOpen) { CloseInventory(); }
		if (bPlanetMapOpen) { TogglePlanetMap(TEXT("Escape")); }
		if (bStarMapOpen) { HideStarMap(); }
		if (bCasinoOpen) { OnCasinoClosed(); }
		if (bCosmeticsOpen) { OnCosmeticsClosed(); }
		if (bQuestOpen) { OnQuestClosed(); }
		if (bHomeOpen) { OnHomeClosed(); }
		if (bConfirmOpen) { HideConfirmMenu(); }
		if (bPauseOpen) { TogglePauseMenu(); }
		if (UHavenPlayerComponent* Haven = FindComponentByClass<UHavenPlayerComponent>())
		{
			if (Haven->IsBlockingUi()) { Haven->CloseOpenUi(); }
		}
		if (ASkyburnProtocolShipPawn* Ship = Cast<ASkyburnProtocolShipPawn>(GetPawn()))
		{
			Ship->CloseTablet();
		}

		TArray<UUserWidget*> Existing;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, Existing, URespawnWidget::StaticClass(), false);
		for (UUserWidget* Widget : Existing)
		{
			if (Widget && Widget != RespawnWidget && Widget->GetOwningPlayer() == this)
			{
				Widget->RemoveFromParent();
			}
		}

		if (DeathOverlayState == 0)
		{
			DeathOverlayOpacity = 0.f;
		}
		DeathOverlayState = 1;
		DeathPreviousPawn = GetPawn();
		DeathRespawnPawn = nullptr;
		DeathRespawnFrames = 0;
		RespawnWidget->SetOverlayOpacity(DeathOverlayOpacity);
		UE_LOG(LogTemp, Log, TEXT("DEATHOVERLAY start"));
	}

	bRespawnOpen = true;
	if (!RespawnWidget->IsInViewport())
	{
		RespawnWidget->AddToViewport(10000);
	}
	RespawnWidget->SetVisibility(ESlateVisibility::Visible);
}

void ASkyburnProtocolPlayerController::ShowRespawnMenu(float SecondsRemaining, bool bCanChooseHome)
{
	if (IsNetMode(NM_DedicatedServer) || !IsLocalController())
	{
		return;
	}
	if (DeathOverlayState == 0 || DeathOverlayState == 4)
	{
		PrepareDeathOverlay();
		RefreshCursorMode();
	}
	if (RespawnWidget && DeathOverlayState == 1)
	{
		if (!RespawnWidget->IsInViewport())
		{
			RespawnWidget->AddToViewport(10000);
		}
		RespawnWidget->Setup(SecondsRemaining, bCanChooseHome);
	}
}

void ASkyburnProtocolPlayerController::HideRespawnMenu()
{
	// Keep the overlay fully dark until a living pawn is possessed.
	if (DeathOverlayState != 0 && DeathOverlayState != 4)
	{
		if (DeathOverlayState != 3)
		{
			DeathOverlayState = 2;
		}
		DeathRespawnFrames = 0;
		DeathRespawnPawn = nullptr;
		if (RespawnWidget)
		{
			RespawnWidget->ShowRespawning();
		}
	}
	RefreshCursorMode();
}

void ASkyburnProtocolPlayerController::DeathRespawnTravel()
{
	if (USkyburnProtocolGameInstance* GI = GetGameInstance<USkyburnProtocolGameInstance>())
	{
		if (IsLocalController())
		{
			GI->bDeathOverlayTravel = true;
		}
	}
	DeathOverlayState = 3;
	DeathOverlayOpacity = 1.f;
	bRespawnOpen = true;
	if (RespawnWidget && IsLocalController())
	{
		if (!RespawnWidget->IsInViewport()) { RespawnWidget->AddToViewport(10000); }
		RespawnWidget->SetOverlayOpacity(1.f);
		RespawnWidget->ShowRespawning();
	}
}

void ASkyburnProtocolPlayerController::UpdateDeathOverlay(float DeltaTime)
{
	if (DeathOverlayState == 0 || !IsLocalController())
	{
		return;
	}
	EnsureWidgets();
	if (!RespawnWidget) { return; }

	if (!RespawnWidget->IsInViewport())
	{
		RespawnWidget->AddToViewport(10000);
	}

	if (DeathOverlayState == 4)
	{
		DeathOverlayOpacity = FMath::Max(0.f, DeathOverlayOpacity - DeltaTime / 0.4f);
		RespawnWidget->SetOverlayOpacity(DeathOverlayOpacity);
		if (DeathOverlayOpacity <= 0.f)
		{
			RespawnWidget->RemoveFromParent();
			DeathOverlayState = 0;
			UE_LOG(LogTemp, Log, TEXT("DEATHOVERLAY finished"));
		}
		return;
	}

	DeathOverlayOpacity = FMath::Min(1.f, DeathOverlayOpacity + DeltaTime / 0.25f);
	RespawnWidget->SetOverlayOpacity(DeathOverlayOpacity);

	if (DeathOverlayState == 2 && DeathOverlayOpacity >= 1.f)
	{
		ASkyburnProtocolCharacter* Living = Cast<ASkyburnProtocolCharacter>(GetPawn());
		if (Living && !Living->IsDead() && Living != DeathPreviousPawn.Get() && Living->GetController() == this)
		{
			if (DeathRespawnPawn.Get() != Living)
			{
				DeathRespawnPawn = Living;
				DeathRespawnFrames = 0;
				SetViewTarget(Living);
			}
			++DeathRespawnFrames;
			if (DeathRespawnFrames >= 3)
			{
				DeathOverlayState = 4;
				bRespawnOpen = false;
				RespawnWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
				if (USkyburnProtocolGameInstance* GI = GetGameInstance<USkyburnProtocolGameInstance>())
				{
					GI->bDeathOverlayTravel = false;
				}
				RefreshCursorMode();
				UE_LOG(LogTemp, Log, TEXT("DEATHOVERLAY fade out pawn=%s"), *Living->GetName());
			}
		}
		else
		{
			DeathRespawnFrames = 0;
		}
	}
}

void ASkyburnProtocolPlayerController::SetAtmosphereHoldProgress(float Progress, bool bVisible)
{
	EnsureWidgets();
	if (AtmosphereWidget)
	{
		AtmosphereWidget->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		AtmosphereWidget->SetProgress(Progress);
	}
}

void ASkyburnProtocolPlayerController::ShowHitmarker(bool bKill, bool bHeadshot)
{
	if (HUDWidget)
	{
		HUDWidget->FlashHitmarker(bKill, bHeadshot);
	}
}

void ASkyburnProtocolPlayerController::OnDebugOverlayPressed() { ToggleDebugOverlay(); }

void ASkyburnProtocolPlayerController::ToggleDebugOverlay()
{
	EnsureWidgets();
	if (HUDWidget)
	{
		HUDWidget->ToggleDebugOverlay();
	}
}

void ASkyburnProtocolPlayerController::ClosePanelsAndShowPause()
{
	if (UHavenPlayerComponent* Haven = FindComponentByClass<UHavenPlayerComponent>())
	{
		if (Haven->TryHandleEscape())
		{
			return;
		}
	}
	EnsureWidgets();
	if (bInventoryOpen)
	{
		CloseInventory();
	}
	if (bPlanetMapOpen)
	{
		TogglePlanetMap(TEXT("Escape"));
	}
	if (bStarMapOpen)
	{
		HideStarMap();
	}
	if (bCasinoOpen) { OnCasinoClosed(); }
	if (bCosmeticsOpen) { OnCosmeticsClosed(); }
	if (bQuestOpen) { OnQuestClosed(); }
	if (bHomeOpen) { OnHomeClosed(); }
	if (bConfirmOpen) { HideConfirmMenu(); }
	if (ASkyburnProtocolShipPawn* Ship = Cast<ASkyburnProtocolShipPawn>(GetPawn()))
	{
		Ship->CloseTablet();
	}
	if (!bPauseOpen)
	{
		TogglePauseMenu();
	}
	UE_LOG(LogTemp, Log, TEXT("MENUS pause only inventory=%d map=%d pause=%d"), bInventoryOpen ? 1 : 0, bPlanetMapOpen ? 1 : 0, bPauseOpen ? 1 : 0);
}

void ASkyburnProtocolPlayerController::OnPausePressed()
{
	if (DeathOverlayState != 0 && DeathOverlayState != 4)
	{
		return;
	}
	if (bPauseOpen)
	{
		TogglePauseMenu();
		return;
	}
	// Menus never stack: Esc closes whatever panel is open and shows only the pause menu.
	ClosePanelsAndShowPause();
}

void ASkyburnProtocolPlayerController::SkyburnGiveVest(int32 Tier)
{
	if (ASkyburnProtocolCharacter* DebugCharacter = Cast<ASkyburnProtocolCharacter>(GetPawn()))
	{
		if (DebugCharacter->GetInventory())
		{
			DebugCharacter->GetInventory()->GrantVest(FMath::Clamp(Tier, 1, 4));
			UE_LOG(LogTemp, Log, TEXT("DEBUG SkyburnGiveVest %d"), Tier);
		}
	}
}

void ASkyburnProtocolPlayerController::SkyburnGiveRig(int32 Slots)
{
	if (ASkyburnProtocolCharacter* DebugCharacter = Cast<ASkyburnProtocolCharacter>(GetPawn()))
	{
		if (DebugCharacter->GetInventory())
		{
			DebugCharacter->GetInventory()->GrantRig(FMath::Clamp(Slots, 1, 4));
			UE_LOG(LogTemp, Log, TEXT("DEBUG SkyburnGiveRig %d"), Slots);
		}
	}
}

void ASkyburnProtocolPlayerController::SkyburnGivePlates(int32 Count)
{
	if (ASkyburnProtocolCharacter* DebugCharacter = Cast<ASkyburnProtocolCharacter>(GetPawn()))
	{
		if (UInventoryComponent* Inv = DebugCharacter->GetInventory())
		{
			FSkyburnProtocolItemStack Stack;
			Stack.ItemId = TEXT("plate");
			Stack.Quantity = FMath::Clamp(Count, 1, 20);
			Inv->AddItem(Stack);
			UE_LOG(LogTemp, Log, TEXT("DEBUG SkyburnGivePlates %d"), Count);
		}
	}
}

void ASkyburnProtocolPlayerController::TogglePauseMenu()
{
	EnsureWidgets();
	if (!bPauseOpen && bInventoryOpen)
	{
		CloseInventory();
	}
	bPauseOpen = !bPauseOpen;
	if (PauseMenuWidget)
	{
		if (bPauseOpen)
		{
			PauseMenuWidget->AddToViewport(50);
			PauseMenuWidget->RefreshFromController(this);
		}
		else
		{
			PauseMenuWidget->RemoveFromParent();
		}
	}
	RefreshCursorMode();
}

void ASkyburnProtocolPlayerController::SetPendingHomesteadPlot(FName PlotId)
{
	PendingHomesteadPlotId = PlotId;
}

void ASkyburnProtocolPlayerController::OnConfirmMenuAccepted()
{
	if (!PendingHomesteadPlotId.IsNone())
	{
		ServerConfirmHomesteadPlot(PendingHomesteadPlotId);
		PendingHomesteadPlotId = NAME_None;
	}
	HideConfirmMenu();
}

void ASkyburnProtocolPlayerController::OnConfirmMenuCancelled()
{
	PendingHomesteadPlotId = NAME_None;
	HideConfirmMenu();
}

void ASkyburnProtocolPlayerController::ServerConfirmHomesteadPlot_Implementation(FName PlotId)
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

void ASkyburnProtocolPlayerController::ServerChooseRespawn_Implementation(ESkyburnProtocolRespawnChoice Choice)
{
	if (URespawnSubsystem* Respawn = GetWorld()->GetSubsystem<URespawnSubsystem>())
	{
		Respawn->ConfirmRespawn(this, Choice);
	}
}

void ASkyburnProtocolPlayerController::ServerTravelToPlanet_Implementation(ESkyburnProtocolPlanet Planet)
{
	if (UStarMapSubsystem* StarMap = GetGameInstance()->GetSubsystem<UStarMapSubsystem>())
	{
		StarMap->TravelToPlanet(Planet);
	}
}

void ASkyburnProtocolPlayerController::ServerRequestAtmosphereExit_Implementation()
{
	if (UStarMapSubsystem* StarMap = GetGameInstance()->GetSubsystem<UStarMapSubsystem>())
	{
		StarMap->BeginAtmosphereExit(this);
	}
}

void ASkyburnProtocolPlayerController::ShowCasinoMenu(ESkyburnProtocolCasinoGame Game)
{
	if (!IsLocalController())
	{
		ClientShowCasinoMenu(Game);
		return;
	}
	EnsureWidgets();
	PendingCasinoGame = Game;
	bCasinoOpen = true;
	bBlackjackLive = false;
	if (CasinoWidget)
	{
		CasinoWidget->AddToViewport(25);
		CasinoWidget->Setup(this, Game);
	}
	RefreshCursorMode();
}

void ASkyburnProtocolPlayerController::ClientShowCasinoMenu_Implementation(ESkyburnProtocolCasinoGame Game)
{
	ShowCasinoMenu(Game);
}

void ASkyburnProtocolPlayerController::ShowCosmeticsMenu()
{
	if (!IsLocalController())
	{
		ClientShowCosmeticsMenu();
		return;
	}
	EnsureWidgets();
	bCosmeticsOpen = true;
	if (CosmeticsWidget)
	{
		CosmeticsWidget->AddToViewport(25);
		CosmeticsWidget->RefreshFromController(this);
	}
	RefreshCursorMode();
}

void ASkyburnProtocolPlayerController::ClientShowCosmeticsMenu_Implementation()
{
	ShowCosmeticsMenu();
}

void ASkyburnProtocolPlayerController::ShowQuestMenu(FName NPCId)
{
	if (!IsLocalController())
	{
		ClientShowQuestMenu(NPCId);
		return;
	}
	EnsureWidgets();
	bQuestOpen = true;
	if (QuestWidget)
	{
		QuestWidget->AddToViewport(25);
		QuestWidget->Setup(this, NPCId);
	}
	RefreshCursorMode();
}

void ASkyburnProtocolPlayerController::ClientShowQuestMenu_Implementation(FName NPCId)
{
	ShowQuestMenu(NPCId);
}

void ASkyburnProtocolPlayerController::ShowHomeMenu()
{
	if (!IsLocalController())
	{
		ClientShowHomeMenu();
		return;
	}
	EnsureWidgets();
	bHomeOpen = true;
	if (HomeMenuWidget)
	{
		HomeMenuWidget->AddToViewport(25);
		HomeMenuWidget->RefreshFromController(this);
	}
	RefreshCursorMode();
}

void ASkyburnProtocolPlayerController::ClientShowHomeMenu_Implementation()
{
	ShowHomeMenu();
}

void ASkyburnProtocolPlayerController::ClientCasinoStatus_Implementation(const FText& Status)
{
	if (CasinoWidget)
	{
		CasinoWidget->SetStatus(Status);
	}
}

void ASkyburnProtocolPlayerController::OnCasinoBet(int32 Amount)
{
	PendingCasinoBet = (Amount >= 25) ? 25 : 10;
	if (CasinoWidget)
	{
		CasinoWidget->SetStatus(FText::FromString(FString::Printf(TEXT("Bet set to %d scrip. Pick a play."), PendingCasinoBet)));
	}
}

void ASkyburnProtocolPlayerController::OnCasinoChoice(FName Choice)
{
	ServerCasinoBet(PendingCasinoGame, PendingCasinoBet, Choice);
}

void ASkyburnProtocolPlayerController::OnCasinoClosed()
{
	bCasinoOpen = false;
	bBlackjackLive = false;
	if (CasinoWidget)
	{
		CasinoWidget->RemoveFromParent();
	}
	RefreshCursorMode();
}

void ASkyburnProtocolPlayerController::OnCosmeticPicked(FName CosmeticId)
{
	ServerBuyCosmetic(CosmeticId);
	if (CosmeticsWidget)
	{
		CosmeticsWidget->RefreshFromController(this);
	}
}

void ASkyburnProtocolPlayerController::OnCosmeticsClosed()
{
	bCosmeticsOpen = false;
	if (CosmeticsWidget)
	{
		CosmeticsWidget->RemoveFromParent();
	}
	RefreshCursorMode();
}

void ASkyburnProtocolPlayerController::OnQuestAccept(FName QuestId)
{
	ServerAcceptQuest(QuestId);
}

void ASkyburnProtocolPlayerController::OnQuestTurnIn(FName QuestId)
{
	ServerTurnInQuest(QuestId);
}

void ASkyburnProtocolPlayerController::OnQuestClosed()
{
	bQuestOpen = false;
	if (QuestWidget)
	{
		QuestWidget->RemoveFromParent();
	}
	RefreshCursorMode();
}

void ASkyburnProtocolPlayerController::OnPauseClosed()
{
	bPauseOpen = false;
	if (PauseMenuWidget)
	{
		PauseMenuWidget->RemoveFromParent();
	}
	RefreshCursorMode();
}

void ASkyburnProtocolPlayerController::OnPauseFOV(float Delta)
{
	if (ASkyburnProtocolCharacter* Char = Cast<ASkyburnProtocolCharacter>(GetPawn()))
	{
		Char->SetCameraFOV(Char->GetCameraFOV() + Delta);
	}
	if (PauseMenuWidget)
	{
		PauseMenuWidget->RefreshFromController(this);
	}
}

void ASkyburnProtocolPlayerController::OnPauseCameraPreset()
{
	if (ASkyburnProtocolCharacter* Char = Cast<ASkyburnProtocolCharacter>(GetPawn()))
	{
		Char->ToggleCameraPreset();
	}
	if (PauseMenuWidget)
	{
		PauseMenuWidget->RefreshFromController(this);
	}
}

void ASkyburnProtocolPlayerController::OnPauseHeadBob()
{
	if (ASkyburnProtocolCharacter* Char = Cast<ASkyburnProtocolCharacter>(GetPawn()))
	{
		const ESkyburnProtocolHeadBob Next = Char->GetHeadBob() == ESkyburnProtocolHeadBob::None
			? ESkyburnProtocolHeadBob::Low
			: (Char->GetHeadBob() == ESkyburnProtocolHeadBob::Low ? ESkyburnProtocolHeadBob::Full : ESkyburnProtocolHeadBob::None);
		Char->SetHeadBob(Next);
	}
	if (PauseMenuWidget)
	{
		PauseMenuWidget->RefreshFromController(this);
	}
}

void ASkyburnProtocolPlayerController::OnHomeClosed()
{
	bHomeOpen = false;
	if (HomeMenuWidget)
	{
		HomeMenuWidget->RemoveFromParent();
	}
	RefreshCursorMode();
}

void ASkyburnProtocolPlayerController::OnHomeUpgrade()
{
	ServerUpgradeHome();
	if (HomeMenuWidget)
	{
		HomeMenuWidget->RefreshFromController(this);
	}
}

void ASkyburnProtocolPlayerController::OnHomeResearch(FName Tree)
{
	ServerBuyResearch(Tree);
	if (HomeMenuWidget)
	{
		HomeMenuWidget->RefreshFromController(this);
	}
}

int32 ASkyburnProtocolPlayerController::DrawCard()
{
	return FMath::RandRange(1, 13);
}

int32 ASkyburnProtocolPlayerController::HandValue(const TArray<int32>& Cards) const
{
	int32 Total = 0;
	int32 Aces = 0;
	for (const int32 Card : Cards)
	{
		if (Card == 1)
		{
			++Aces;
			Total += 11;
		}
		else
		{
			Total += FMath::Min(Card, 10);
		}
	}
	while (Total > 21 && Aces > 0)
	{
		Total -= 10;
		--Aces;
	}
	return Total;
}

void ASkyburnProtocolPlayerController::ResolveBlackjack(bool bStand)
{
	ASkyburnProtocolPlayerState* PS = GetPlayerState<ASkyburnProtocolPlayerState>();
	if (!PS)
	{
		return;
	}

	if (!bStand && HandValue(BlackjackPlayer) < 21)
	{
		BlackjackPlayer.Add(DrawCard());
		if (HandValue(BlackjackPlayer) < 21)
		{
			ClientCasinoStatus(FText::FromString(FString::Printf(TEXT("You %d. Hit or stand."), HandValue(BlackjackPlayer))));
			return;
		}
	}

	while (HandValue(BlackjackDealer) < 17)
	{
		BlackjackDealer.Add(DrawCard());
	}

	const FSkyburnProtocolCasinoPayoutRow Pay = FSkyburnProtocolWeaponCatalog::GetCasinoPayouts(ESkyburnProtocolCasinoGame::Blackjack, this);
	const int32 PlayerValue = HandValue(BlackjackPlayer);
	const int32 DealerValue = HandValue(BlackjackDealer);
	bBlackjackLive = false;

	if (PlayerValue > 21)
	{
		ClientCasinoStatus(FText::FromString(FString::Printf(TEXT("Bust %d. Dealer %d."), PlayerValue, DealerValue)));
		return;
	}
	if (DealerValue > 21 || PlayerValue > DealerValue)
	{
		const bool bNatural = PlayerValue == 21 && BlackjackPlayer.Num() == 2;
		const int32 Won = FMath::RoundToInt(PendingCasinoBet * (bNatural ? Pay.SecondaryPayout : Pay.PrimaryPayout));
		PS->AddCurrency(Won);
		ClientCasinoStatus(FText::FromString(FString::Printf(TEXT("Win %d. You %d dealer %d."), Won, PlayerValue, DealerValue)));
	}
	else if (PlayerValue == DealerValue)
	{
		PS->AddCurrency(PendingCasinoBet);
		ClientCasinoStatus(FText::FromString(TEXT("Push. Bet returned.")));
	}
	else
	{
		ClientCasinoStatus(FText::FromString(FString::Printf(TEXT("Dealer %d beats %d."), DealerValue, PlayerValue)));
	}
}

void ASkyburnProtocolPlayerController::ServerCasinoBet_Implementation(ESkyburnProtocolCasinoGame Game, int32 Amount, FName Choice)
{
	ASkyburnProtocolPlayerState* PS = GetPlayerState<ASkyburnProtocolPlayerState>();
	if (!PS)
	{
		return;
	}

	const int32 Bet = (Amount >= 25) ? 25 : 10;
	PendingCasinoBet = Bet;
	PendingCasinoGame = Game;
	const FSkyburnProtocolCasinoPayoutRow Pay = FSkyburnProtocolWeaponCatalog::GetCasinoPayouts(Game, this);

	if (Game == ESkyburnProtocolCasinoGame::Blackjack && (Choice == TEXT("hit") || Choice == TEXT("stand")))
	{
		if (bBlackjackLive)
		{
			ResolveBlackjack(Choice == TEXT("stand"));
		}
		return;
	}

	if (!PS->SpendCurrency(Bet))
	{
		ClientCasinoStatus(FText::FromString(TEXT("Not enough scrip.")));
		return;
	}

	if (Game == ESkyburnProtocolCasinoGame::Roulette)
	{
		const int32 Pocket = FMath::RandRange(0, 36);
		const bool bGreen = Pocket == 0;
		const bool bBlack = !bGreen && Pocket % 2 == 0;
		const bool bRed = !bGreen && !bBlack;
		if ((Choice == TEXT("red") && bRed) || (Choice == TEXT("black") && bBlack))
		{
			PS->AddCurrency(FMath::RoundToInt(Bet * Pay.PrimaryPayout));
			ClientCasinoStatus(FText::FromString(TEXT("Color hits. Paid 2x.")));
		}
		else if (Choice == TEXT("green") && bGreen)
		{
			PS->AddCurrency(FMath::RoundToInt(Bet * Pay.SecondaryPayout));
			ClientCasinoStatus(FText::FromString(TEXT("Green. Paid 14x.")));
		}
		else
		{
			ClientCasinoStatus(FText::FromString(TEXT("No win.")));
		}
		return;
	}

	if (Game == ESkyburnProtocolCasinoGame::Slots)
	{
		const int32 A = FMath::RandRange(0, 4);
		const int32 B = FMath::RandRange(0, 4);
		const int32 C = FMath::RandRange(0, 4);
		if (A == B && B == C)
		{
			const float Mult = (A == 3) ? Pay.SecondaryPayout : Pay.PrimaryPayout;
			PS->AddCurrency(FMath::RoundToInt(Bet * Mult));
			ClientCasinoStatus(FText::FromString(TEXT("Three of a kind.")));
		}
		else if (A == B || B == C || A == C)
		{
			PS->AddCurrency(FMath::RoundToInt(Bet * Pay.TertiaryPayout));
			ClientCasinoStatus(FText::FromString(TEXT("Two matching.")));
		}
		else
		{
			ClientCasinoStatus(FText::FromString(TEXT("No match.")));
		}
		return;
	}

	if (Game == ESkyburnProtocolCasinoGame::Dice)
	{
		const int32 Total = FMath::RandRange(1, 6) + FMath::RandRange(1, 6);
		const bool bSevenBet = Choice == TEXT("seven");
		if (bSevenBet && Bet != 25)
		{
			PS->AddCurrency(Bet);
			ClientCasinoStatus(FText::FromString(TEXT("Seven costs 25.")));
			return;
		}
		if ((Choice == TEXT("low") && Total <= 6) || (Choice == TEXT("high") && Total >= 8))
		{
			PS->AddCurrency(FMath::RoundToInt(Bet * Pay.PrimaryPayout));
			ClientCasinoStatus(FText::FromString(FString::Printf(TEXT("Rolled %d. Paid 2x."), Total)));
		}
		else if (bSevenBet && Total == 7)
		{
			PS->AddCurrency(FMath::RoundToInt(Bet * Pay.SecondaryPayout));
			ClientCasinoStatus(FText::FromString(TEXT("Seven. Paid 4x.")));
		}
		else
		{
			ClientCasinoStatus(FText::FromString(FString::Printf(TEXT("Rolled %d."), Total)));
		}
		return;
	}

	BlackjackPlayer.Reset();
	BlackjackDealer.Reset();
	BlackjackPlayer.Add(DrawCard());
	BlackjackPlayer.Add(DrawCard());
	BlackjackDealer.Add(DrawCard());
	BlackjackDealer.Add(DrawCard());
	bBlackjackLive = true;
	if (HandValue(BlackjackPlayer) == 21)
	{
		ResolveBlackjack(true);
	}
	else
	{
		ClientCasinoStatus(FText::FromString(FString::Printf(TEXT("You %d. Hit or stand."), HandValue(BlackjackPlayer))));
	}
}

void ASkyburnProtocolPlayerController::ServerBuyCosmetic_Implementation(FName CosmeticId)
{
	if (ASkyburnProtocolPlayerState* PS = GetPlayerState<ASkyburnProtocolPlayerState>())
	{
		if (PS->OwnsCosmetic(CosmeticId))
		{
			PS->EquipCosmetic(CosmeticId);
		}
		else
		{
			PS->TryBuyCosmetic(CosmeticId);
		}
		if (ASkyburnProtocolCharacter* Char = Cast<ASkyburnProtocolCharacter>(GetPawn()))
		{
			Char->RefreshAppearance();
		}
	}
}

void ASkyburnProtocolPlayerController::ServerAcceptQuest_Implementation(FName QuestId)
{
	if (ASkyburnProtocolPlayerState* PS = GetPlayerState<ASkyburnProtocolPlayerState>())
	{
		PS->AcceptQuest(QuestId);
	}
}

void ASkyburnProtocolPlayerController::ServerTurnInQuest_Implementation(FName QuestId)
{
	if (ASkyburnProtocolPlayerState* PS = GetPlayerState<ASkyburnProtocolPlayerState>())
	{
		PS->TurnInQuest(QuestId);
	}
}

void ASkyburnProtocolPlayerController::ServerUpgradeHome_Implementation()
{
	if (ASkyburnProtocolPlayerState* PS = GetPlayerState<ASkyburnProtocolPlayerState>())
	{
		PS->TryUpgradeHome();
	}
}

void ASkyburnProtocolPlayerController::ServerBuyResearch_Implementation(FName Tree)
{
	if (ASkyburnProtocolPlayerState* PS = GetPlayerState<ASkyburnProtocolPlayerState>())
	{
		PS->TryBuyResearch(Tree);
	}
}
#include "Camera/PlayerCameraManager.h"
