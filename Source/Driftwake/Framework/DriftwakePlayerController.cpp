// Copyright Driftwake. All Rights Reserved.

#include "Framework/DriftwakePlayerController.h"
#include "Input/DriftwakeInputConfig.h"
#include "UI/DriftwakeHUDWidget.h"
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
#include "Characters/DriftwakeCharacter.h"
#include "Ships/DriftwakeShipPawn.h"
#include "Raids/StarMapSubsystem.h"
#include "Loot/HomesteadPlot.h"
#include "Raids/RespawnSubsystem.h"
#include "Framework/DriftwakeGameState.h"
#include "Framework/DriftwakePlayerState.h"
#include "Combat/DriftwakeWeaponCatalog.h"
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
		const bool bInShip = Cast<ADriftwakeShipPawn>(GetPawn()) != nullptr;
		HUDWidget->SetVisibility(bInShip ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
		if (!bInShip)
		{
			HUDWidget->RefreshFromPawn(GetPawn());
		}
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
	if (!CasinoWidget)
	{
		CasinoWidget = CreateWidget<UCasinoWidget>(this, UCasinoWidget::StaticClass());
		if (CasinoWidget)
		{
			CasinoWidget->OnBet.BindUObject(this, &ADriftwakePlayerController::OnCasinoBet);
			CasinoWidget->OnChoice.BindUObject(this, &ADriftwakePlayerController::OnCasinoChoice);
			CasinoWidget->OnClosed.BindUObject(this, &ADriftwakePlayerController::OnCasinoClosed);
		}
	}
	if (!CosmeticsWidget)
	{
		CosmeticsWidget = CreateWidget<UCosmeticsWidget>(this, UCosmeticsWidget::StaticClass());
		if (CosmeticsWidget)
		{
			CosmeticsWidget->OnPicked.BindUObject(this, &ADriftwakePlayerController::OnCosmeticPicked);
			CosmeticsWidget->OnClosed.BindUObject(this, &ADriftwakePlayerController::OnCosmeticsClosed);
		}
	}
	if (!QuestWidget)
	{
		QuestWidget = CreateWidget<UQuestWidget>(this, UQuestWidget::StaticClass());
		if (QuestWidget)
		{
			QuestWidget->OnAccept.BindUObject(this, &ADriftwakePlayerController::OnQuestAccept);
			QuestWidget->OnTurnIn.BindUObject(this, &ADriftwakePlayerController::OnQuestTurnIn);
			QuestWidget->OnClosed.BindUObject(this, &ADriftwakePlayerController::OnQuestClosed);
		}
	}
	if (!PauseMenuWidget)
	{
		PauseMenuWidget = CreateWidget<UPauseMenuWidget>(this, UPauseMenuWidget::StaticClass());
		if (PauseMenuWidget)
		{
			PauseMenuWidget->OnClosed.BindUObject(this, &ADriftwakePlayerController::OnPauseClosed);
			PauseMenuWidget->OnFOV.BindUObject(this, &ADriftwakePlayerController::OnPauseFOV);
			PauseMenuWidget->OnHeadBob.BindUObject(this, &ADriftwakePlayerController::OnPauseHeadBob);
		}
	}
	if (!HomeMenuWidget)
	{
		HomeMenuWidget = CreateWidget<UHomeMenuWidget>(this, UHomeMenuWidget::StaticClass());
		if (HomeMenuWidget)
		{
			HomeMenuWidget->OnClosed.BindUObject(this, &ADriftwakePlayerController::OnHomeClosed);
			HomeMenuWidget->OnUpgrade.BindUObject(this, &ADriftwakePlayerController::OnHomeUpgrade);
			HomeMenuWidget->OnResearch.BindUObject(this, &ADriftwakePlayerController::OnHomeResearch);
		}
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
		EIC->BindAction(InputConfig->Pause, ETriggerEvent::Started, this, &ADriftwakePlayerController::OnPausePressed);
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
	return bInventoryOpen || bPlanetMapOpen || bStarMapOpen || bConfirmOpen || bRespawnOpen
		|| bCasinoOpen || bCosmeticsOpen || bQuestOpen || bPauseOpen || bHomeOpen;
}

void ADriftwakePlayerController::RefreshCursorMode()
{
	SetMenuCursorVisible(IsAnyMenuOpen());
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

void ADriftwakePlayerController::OnInventoryPressed() { ToggleInventory(); }

void ADriftwakePlayerController::OnMapPressed()
{
	if (bStarMapOpen)
	{
		return;
	}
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

void ADriftwakePlayerController::ClientShowConfirmMenu_Implementation(const FText& Title, const FText& Body)
{
	ShowConfirmMenu(Title, Body);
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

void ADriftwakePlayerController::ShowHitmarker(bool bKill, bool bHeadshot)
{
	if (HUDWidget)
	{
		HUDWidget->FlashHitmarker(bKill, bHeadshot);
	}
}

void ADriftwakePlayerController::OnDebugOverlayPressed() { ToggleDebugOverlay(); }

void ADriftwakePlayerController::ToggleDebugOverlay()
{
	EnsureWidgets();
	if (HUDWidget)
	{
		HUDWidget->ToggleDebugOverlay();
	}
}

void ADriftwakePlayerController::OnPausePressed() { TogglePauseMenu(); }

void ADriftwakePlayerController::TogglePauseMenu()
{
	EnsureWidgets();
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

void ADriftwakePlayerController::ShowCasinoMenu(EDriftwakeCasinoGame Game)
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

void ADriftwakePlayerController::ClientShowCasinoMenu_Implementation(EDriftwakeCasinoGame Game)
{
	ShowCasinoMenu(Game);
}

void ADriftwakePlayerController::ShowCosmeticsMenu()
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

void ADriftwakePlayerController::ClientShowCosmeticsMenu_Implementation()
{
	ShowCosmeticsMenu();
}

void ADriftwakePlayerController::ShowQuestMenu(FName NPCId)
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

void ADriftwakePlayerController::ClientShowQuestMenu_Implementation(FName NPCId)
{
	ShowQuestMenu(NPCId);
}

void ADriftwakePlayerController::ShowHomeMenu()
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

void ADriftwakePlayerController::ClientShowHomeMenu_Implementation()
{
	ShowHomeMenu();
}

void ADriftwakePlayerController::ClientCasinoStatus_Implementation(const FText& Status)
{
	if (CasinoWidget)
	{
		CasinoWidget->SetStatus(Status);
	}
}

void ADriftwakePlayerController::OnCasinoBet(int32 Amount)
{
	PendingCasinoBet = (Amount >= 25) ? 25 : 10;
	if (CasinoWidget)
	{
		CasinoWidget->SetStatus(FText::FromString(FString::Printf(TEXT("Bet set to %d scrip. Pick a play."), PendingCasinoBet)));
	}
}

void ADriftwakePlayerController::OnCasinoChoice(FName Choice)
{
	ServerCasinoBet(PendingCasinoGame, PendingCasinoBet, Choice);
}

void ADriftwakePlayerController::OnCasinoClosed()
{
	bCasinoOpen = false;
	bBlackjackLive = false;
	if (CasinoWidget)
	{
		CasinoWidget->RemoveFromParent();
	}
	RefreshCursorMode();
}

void ADriftwakePlayerController::OnCosmeticPicked(FName CosmeticId)
{
	ServerBuyCosmetic(CosmeticId);
	if (CosmeticsWidget)
	{
		CosmeticsWidget->RefreshFromController(this);
	}
}

void ADriftwakePlayerController::OnCosmeticsClosed()
{
	bCosmeticsOpen = false;
	if (CosmeticsWidget)
	{
		CosmeticsWidget->RemoveFromParent();
	}
	RefreshCursorMode();
}

void ADriftwakePlayerController::OnQuestAccept(FName QuestId)
{
	ServerAcceptQuest(QuestId);
}

void ADriftwakePlayerController::OnQuestTurnIn(FName QuestId)
{
	ServerTurnInQuest(QuestId);
}

void ADriftwakePlayerController::OnQuestClosed()
{
	bQuestOpen = false;
	if (QuestWidget)
	{
		QuestWidget->RemoveFromParent();
	}
	RefreshCursorMode();
}

void ADriftwakePlayerController::OnPauseClosed()
{
	bPauseOpen = false;
	if (PauseMenuWidget)
	{
		PauseMenuWidget->RemoveFromParent();
	}
	RefreshCursorMode();
}

void ADriftwakePlayerController::OnPauseFOV(float Delta)
{
	if (ADriftwakeCharacter* Char = Cast<ADriftwakeCharacter>(GetPawn()))
	{
		Char->SetCameraFOV(Char->GetCameraFOV() + Delta);
	}
	if (PauseMenuWidget)
	{
		PauseMenuWidget->RefreshFromController(this);
	}
}

void ADriftwakePlayerController::OnPauseHeadBob()
{
	if (ADriftwakeCharacter* Char = Cast<ADriftwakeCharacter>(GetPawn()))
	{
		const EDriftwakeHeadBob Next = Char->GetHeadBob() == EDriftwakeHeadBob::None
			? EDriftwakeHeadBob::Low
			: (Char->GetHeadBob() == EDriftwakeHeadBob::Low ? EDriftwakeHeadBob::Full : EDriftwakeHeadBob::None);
		Char->SetHeadBob(Next);
	}
	if (PauseMenuWidget)
	{
		PauseMenuWidget->RefreshFromController(this);
	}
}

void ADriftwakePlayerController::OnHomeClosed()
{
	bHomeOpen = false;
	if (HomeMenuWidget)
	{
		HomeMenuWidget->RemoveFromParent();
	}
	RefreshCursorMode();
}

void ADriftwakePlayerController::OnHomeUpgrade()
{
	ServerUpgradeHome();
	if (HomeMenuWidget)
	{
		HomeMenuWidget->RefreshFromController(this);
	}
}

void ADriftwakePlayerController::OnHomeResearch(FName Tree)
{
	ServerBuyResearch(Tree);
	if (HomeMenuWidget)
	{
		HomeMenuWidget->RefreshFromController(this);
	}
}

int32 ADriftwakePlayerController::DrawCard()
{
	return FMath::RandRange(1, 13);
}

int32 ADriftwakePlayerController::HandValue(const TArray<int32>& Cards) const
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

void ADriftwakePlayerController::ResolveBlackjack(bool bStand)
{
	ADriftwakePlayerState* PS = GetPlayerState<ADriftwakePlayerState>();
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

	const FDriftwakeCasinoPayoutRow Pay = FDriftwakeWeaponCatalog::GetCasinoPayouts(EDriftwakeCasinoGame::Blackjack, this);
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

void ADriftwakePlayerController::ServerCasinoBet_Implementation(EDriftwakeCasinoGame Game, int32 Amount, FName Choice)
{
	ADriftwakePlayerState* PS = GetPlayerState<ADriftwakePlayerState>();
	if (!PS)
	{
		return;
	}

	const int32 Bet = (Amount >= 25) ? 25 : 10;
	PendingCasinoBet = Bet;
	PendingCasinoGame = Game;
	const FDriftwakeCasinoPayoutRow Pay = FDriftwakeWeaponCatalog::GetCasinoPayouts(Game, this);

	if (Game == EDriftwakeCasinoGame::Blackjack && (Choice == TEXT("hit") || Choice == TEXT("stand")))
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

	if (Game == EDriftwakeCasinoGame::Roulette)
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

	if (Game == EDriftwakeCasinoGame::Slots)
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

	if (Game == EDriftwakeCasinoGame::Dice)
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

void ADriftwakePlayerController::ServerBuyCosmetic_Implementation(FName CosmeticId)
{
	if (ADriftwakePlayerState* PS = GetPlayerState<ADriftwakePlayerState>())
	{
		if (PS->OwnsCosmetic(CosmeticId))
		{
			PS->EquipCosmetic(CosmeticId);
		}
		else
		{
			PS->TryBuyCosmetic(CosmeticId);
		}
		if (ADriftwakeCharacter* Char = Cast<ADriftwakeCharacter>(GetPawn()))
		{
			Char->RefreshAppearance();
		}
	}
}

void ADriftwakePlayerController::ServerAcceptQuest_Implementation(FName QuestId)
{
	if (ADriftwakePlayerState* PS = GetPlayerState<ADriftwakePlayerState>())
	{
		PS->AcceptQuest(QuestId);
	}
}

void ADriftwakePlayerController::ServerTurnInQuest_Implementation(FName QuestId)
{
	if (ADriftwakePlayerState* PS = GetPlayerState<ADriftwakePlayerState>())
	{
		PS->TurnInQuest(QuestId);
	}
}

void ADriftwakePlayerController::ServerUpgradeHome_Implementation()
{
	if (ADriftwakePlayerState* PS = GetPlayerState<ADriftwakePlayerState>())
	{
		PS->TryUpgradeHome();
	}
}

void ADriftwakePlayerController::ServerBuyResearch_Implementation(FName Tree)
{
	if (ADriftwakePlayerState* PS = GetPlayerState<ADriftwakePlayerState>())
	{
		PS->TryBuyResearch(Tree);
	}
}
