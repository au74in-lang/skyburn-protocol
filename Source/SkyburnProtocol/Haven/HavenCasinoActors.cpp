// Copyright Skyburn Protocol. All Rights Reserved.

#include "Haven/HavenCasinoActors.h"
#include "Haven/HavenCasinoClick.h"
#include "Haven/HavenCasinoConfig.h"
#include "Haven/HavenCasinoLimits.h"
#include "Haven/HavenChipBagComponent.h"
#include "Haven/HavenMeshUtil.h"
#include "Haven/HavenPlayerComponent.h"
#include "Haven/HavenWalletComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"

AHavenCasinoDealerActor::AHavenCasinoDealerActor()
{
	StationKind = EHavenStationKind::CasinoDealer;
	PromptAction = FText::FromString(TEXT("Talk"));
}

void AHavenCasinoDealerActor::BeginPlay()
{
	Super::BeginPlay();
	HavenApplyGreyboxMesh(Mesh, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), FVector(0.45f, 0.45f, 1.7f), FLinearColor(0.16f, 0.12f, 0.1f));
}

void AHavenCasinoDealerActor::HandleInteract(APawn* InstigatorPawn)
{
	Super::HandleInteract(InstigatorPawn);
}

AHavenCasinoTableActor::AHavenCasinoTableActor()
{
	StationKind = EHavenStationKind::CasinoTable;
	TableText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("TableText"));
	TableText->SetupAttachment(Mesh);
	TableText->SetRelativeLocation(FVector(0.f, 0.f, 60.f));
	TableText->SetHorizontalAlignment(EHTA_Center);
	TableText->SetWorldSize(12.f);
	TableText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AHavenCasinoTableActor::BeginPlay()
{
	Super::BeginPlay();
	if (Game == ESkyburnProtocolCasinoGame::Dice)
	{
		if (UStaticMesh* Real = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/CasinoProps/Meshes/SM_Haven_DiceTable.SM_Haven_DiceTable")))
		{
			Mesh->SetStaticMesh(Real);
			Mesh->SetRelativeScale3D(FVector::OneVector);
		}
		else
		{
			HavenApplyGreyboxMesh(Mesh, TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(1.6f, 1.1f, 0.18f), FLinearColor(0.08f, 0.14f, 0.1f));
		}
		BuildDice();
		StatusLine = TEXT("Pick a chip, then Low, High, or Seven.");
		RefreshDiceText();
	}
	else
	{
		HavenApplyGreyboxMesh(Mesh, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), FVector(1.4f, 1.4f, 0.35f), FLinearColor(0.08f, 0.14f, 0.1f));
	}
}

void AHavenCasinoTableActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHavenCasinoTableActor, StatusLine);
}

void AHavenCasinoTableActor::BuildDice()
{
	if (ClickTargets.Num() > 0)
	{
		return;
	}
	ClickTargets.Add(TEXT("Btn_Low"), HavenEnsureClickBox(this, Mesh, TEXT("Btn_Low"), FVector(-30.f, 40.f, 16.f), FVector(12.f, 8.f, 4.f)));
	ClickTargets.Add(TEXT("Btn_High"), HavenEnsureClickBox(this, Mesh, TEXT("Btn_High"), FVector(0.f, 40.f, 16.f), FVector(12.f, 8.f, 4.f)));
	ClickTargets.Add(TEXT("Btn_Seven"), HavenEnsureClickBox(this, Mesh, TEXT("Btn_Seven"), FVector(30.f, 40.f, 16.f), FVector(12.f, 8.f, 4.f)));
	const TArray<int32>& Denoms = FHavenCasinoConfig::BetDenominationsForGame(ESkyburnProtocolCasinoGame::Dice);
	for (int32 i = 0; i < Denoms.Num(); ++i)
	{
		const FName StackId = *FString::Printf(TEXT("ChipStack_%d"), Denoms[i]);
		ClickTargets.Add(StackId, HavenEnsureChipMesh(this, Mesh, StackId, FVector(70.f, -40.f + i * 16.f, 16.f), HavenChipColor(Denoms[i])));
	}
}

FName AHavenCasinoTableActor::FindHitId(const UPrimitiveComponent* HitComp) const
{
	for (const TPair<FName, TObjectPtr<UPrimitiveComponent>>& Pair : ClickTargets)
	{
		if (Pair.Value == HitComp)
		{
			return Pair.Key;
		}
	}
	return NAME_None;
}

void AHavenCasinoTableActor::HandleInteract(APawn* InstigatorPawn)
{
	if (APlayerController* PC = InstigatorPawn ? Cast<APlayerController>(InstigatorPawn->GetController()) : nullptr)
	{
		if (UHavenPlayerComponent* Haven = UHavenPlayerComponent::FindOrAdd(PC))
		{
			Haven->EngageCasino(this);
		}
	}
}

bool AHavenCasinoTableActor::HandleWorldClick(APawn* Pawn, FName HitId, int32 SelectedChip)
{
	if (!HasAuthority() || !Pawn || Game != ESkyburnProtocolCasinoGame::Dice || RollRemaining >= 0.f)
	{
		return false;
	}
	Occupant = Pawn;
	DicePlayer = Pawn->GetPlayerState<ASkyburnProtocolPlayerState>();
	if (HitId == TEXT("Btn_Low")) PendingChoice = 0;
	else if (HitId == TEXT("Btn_High")) PendingChoice = 1;
	else if (HitId == TEXT("Btn_Seven")) PendingChoice = 2;
	else return HitId.ToString().StartsWith(TEXT("ChipStack_"));

	UHavenWalletComponent* Wallet = UHavenWalletComponent::FindOrAdd(Pawn->GetPlayerState<ASkyburnProtocolPlayerState>());
	FText Error;
	if (!Wallet || !Wallet->TryWager(SelectedChip, Error, ESkyburnProtocolCasinoGame::Dice, 0))
	{
		StatusLine = Error.IsEmpty() ? TEXT("Bet refused.") : Error.ToString();
		RefreshDiceText();
		return false;
	}
	PendingBet = SelectedChip;
	RollRemaining = FHavenCasinoConfig::Get().DiceRollSeconds;
	StatusLine = TEXT("Dice rolling.");
	RefreshDiceText();
	return true;
}

void AHavenCasinoTableActor::FinishRoll()
{
	UHavenWalletComponent* Wallet = UHavenWalletComponent::FindOrAdd(DicePlayer.Get());
	const int32 Total = FMath::RandRange(1, 6) + FMath::RandRange(1, 6);
	const int32 Credit = HavenCasinoLimits::DiceCredit(Total, PendingChoice, PendingBet);
	if (Credit > 0 && Wallet)
	{
		Wallet->CreditWin(Credit);
	}
	StatusLine = FString::Printf(TEXT("Rolled %d. Paid %d."), Total, Credit);
	PendingBet = 0;
	PendingChoice = -1;
	RollRemaining = -1.f;
	DicePlayer.Reset();
	RefreshDiceText();
}

void AHavenCasinoTableActor::Leave(APawn* Pawn)
{
	if (!HasAuthority())
	{
		return;
	}
	if (RollRemaining >= 0.f && (Occupant.Get() == Pawn || DicePlayer.Get() == (Pawn ? Pawn->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr)))
	{
		FinishRoll();
	}
	if (Occupant.Get() == Pawn)
	{
		Occupant.Reset();
	}
}

void AHavenCasinoTableActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority() && RollRemaining >= 0.f)
	{
		RollRemaining -= DeltaSeconds;
		if (RollRemaining <= 0.f)
		{
			FinishRoll();
		}
	}
	RefreshDiceText();
}

void AHavenCasinoTableActor::RefreshDiceText()
{
	if (TableText && Game == ESkyburnProtocolCasinoGame::Dice)
	{
		TableText->SetText(FText::FromString(StatusLine));
	}
}

FVector AHavenCasinoTableActor::GetSeatCameraLocation() const
{
	return GetActorLocation() + FVector(-80.f, 0.f, 100.f);
}

FRotator AHavenCasinoTableActor::GetSeatCameraRotation() const
{
	return (GetActorLocation() - GetSeatCameraLocation()).Rotation();
}

AHavenSlotMachineActor::AHavenSlotMachineActor()
{
	StationKind = EHavenStationKind::SlotMachine;
	DisplayName = FText::FromString(TEXT("Slots"));
	PromptAction = FText::FromString(TEXT("Play"));
	ReelA = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ReelA"));
	ReelB = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ReelB"));
	ReelC = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ReelC"));
	Lever = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Lever"));
	ReelA->SetupAttachment(Mesh);
	ReelB->SetupAttachment(Mesh);
	ReelC->SetupAttachment(Mesh);
	Lever->SetupAttachment(Mesh);
	ScreenText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ScreenText"));
	ScreenText->SetupAttachment(Mesh);
	ScreenText->SetRelativeLocation(FVector(0.f, -30.f, 70.f));
	ScreenText->SetHorizontalAlignment(EHTA_Center);
	ScreenText->SetWorldSize(10.f);
	ScreenText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AHavenSlotMachineActor::BeginPlay()
{
	const UStaticMesh* Existing = Mesh ? Mesh->GetStaticMesh() : nullptr;
	const bool bFreestanding = Existing && Existing->GetPathName().StartsWith(TEXT("/Game/Art/HavenRound/"));
	Super::BeginPlay();
	if (bFreestanding)
	{
		for (UStaticMeshComponent* Part : { ReelA.Get(), ReelB.Get(), ReelC.Get(), Lever.Get() })
		{
			Part->SetVisibility(false);
			Part->SetHiddenInGame(true);
			Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		ScreenText->SetRelativeLocation(FVector(0.f, 35.f, 195.f));
		ScreenText->SetRelativeRotation(FRotator(0.f, 90.f, 0.f));
		ScreenText->SetVerticalAlignment(EVRTA_TextCenter);
		ScreenText->SetWorldSize(8.f);
		BuildMachine();
		ScreenLine = TEXT("Bet 1000");
		RefreshScreen();
		return;
	}
	if (UStaticMesh* Real = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/CasinoProps/Meshes/SM_Haven_SlotMachine.SM_Haven_SlotMachine")))
	{
		Mesh->SetStaticMesh(Real);
		Mesh->SetRelativeScale3D(FVector::OneVector);
	}
	else
	{
		HavenApplyGreyboxMesh(Mesh, TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(0.7f, 0.55f, 1.6f), FLinearColor(0.14f, 0.1f, 0.08f));
	}
	HavenApplyGreyboxMesh(ReelA, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), FVector(0.16f, 0.16f, 0.08f), FLinearColor(0.8f, 0.75f, 0.4f));
	HavenApplyGreyboxMesh(ReelB, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), FVector(0.16f, 0.16f, 0.08f), FLinearColor(0.8f, 0.75f, 0.4f));
	HavenApplyGreyboxMesh(ReelC, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), FVector(0.16f, 0.16f, 0.08f), FLinearColor(0.8f, 0.75f, 0.4f));
	HavenApplyGreyboxMesh(Lever, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), FVector(0.04f, 0.04f, 0.28f), FLinearColor(0.7f, 0.7f, 0.72f));
	ReelA->SetRelativeLocation(FVector(-18.f, -28.f, 40.f));
	ReelB->SetRelativeLocation(FVector(0.f, -28.f, 40.f));
	ReelC->SetRelativeLocation(FVector(18.f, -28.f, 40.f));
	Lever->SetRelativeLocation(FVector(42.f, 0.f, 30.f));
	BuildMachine();
	ScreenLine = TEXT("Bet 1000");
	RefreshScreen();
}

void AHavenSlotMachineActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHavenSlotMachineActor, BetIndex);
	DOREPLIFETIME(AHavenSlotMachineActor, LastPayout);
	DOREPLIFETIME(AHavenSlotMachineActor, ScreenLine);
	DOREPLIFETIME(AHavenSlotMachineActor, ReelSymbolA);
	DOREPLIFETIME(AHavenSlotMachineActor, ReelSymbolB);
	DOREPLIFETIME(AHavenSlotMachineActor, ReelSymbolC);
}

void AHavenSlotMachineActor::BuildMachine()
{
	if (ClickTargets.Num() > 0)
	{
		return;
	}
	if (Mesh && Mesh->GetStaticMesh() && Mesh->GetStaticMesh()->GetPathName().StartsWith(TEXT("/Game/Art/HavenRound/")))
	{
		const TCHAR* Ids[] = { TEXT("Btn_BetMinus"), TEXT("Btn_BetPlus"), TEXT("Btn_Max"), TEXT("Btn_Spin") };
		const float Xs[] = { -30.f, -11.f, 8.f, 28.f };
		for (int32 i = 0; i < 4; ++i)
		{
			UBoxComponent* Box = HavenEnsureClickBox(this, Mesh, Ids[i], FVector(Xs[i], 45.f, 82.f), FVector(9.f, 10.f, 5.f));
			Box->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
			ClickTargets.Add(Ids[i], Box);
		}
		UBoxComponent* LeverBox = HavenEnsureClickBox(this, Mesh, TEXT("Btn_Lever"), FVector(50.5f, 7.7f, 148.f), FVector(10.f, 12.f, 35.f));
		LeverBox->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		ClickTargets.Add(TEXT("Btn_Lever"), LeverBox);
		return;
	}
	ClickTargets.Add(TEXT("Btn_BetMinus"), HavenEnsureClickBox(this, Mesh, TEXT("Btn_BetMinus"), FVector(-24.f, -32.f, 8.f), FVector(8.f, 6.f, 4.f)));
	ClickTargets.Add(TEXT("Btn_BetPlus"), HavenEnsureClickBox(this, Mesh, TEXT("Btn_BetPlus"), FVector(-8.f, -32.f, 8.f), FVector(8.f, 6.f, 4.f)));
	ClickTargets.Add(TEXT("Btn_Max"), HavenEnsureClickBox(this, Mesh, TEXT("Btn_Max"), FVector(8.f, -32.f, 8.f), FVector(8.f, 6.f, 4.f)));
	ClickTargets.Add(TEXT("Btn_Spin"), HavenEnsureClickBox(this, Mesh, TEXT("Btn_Spin"), FVector(24.f, -32.f, 8.f), FVector(8.f, 6.f, 4.f)));
	ClickTargets.Add(TEXT("Btn_Lever"), Lever);
	Lever->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Lever->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

FName AHavenSlotMachineActor::FindHitId(const UPrimitiveComponent* HitComp) const
{
	for (const TPair<FName, TObjectPtr<UPrimitiveComponent>>& Pair : ClickTargets)
	{
		if (Pair.Value == HitComp)
		{
			return Pair.Key;
		}
	}
	return NAME_None;
}

int32 AHavenSlotMachineActor::CurrentBetAmount() const
{
	const TArray<int32>& Denoms = FHavenCasinoConfig::BetDenominationsForGame(ESkyburnProtocolCasinoGame::Slots);
	return Denoms.IsValidIndex(BetIndex) ? Denoms[BetIndex] : 1000;
}

void AHavenSlotMachineActor::StepBet(int32 Direction)
{
	const TArray<int32>& Denoms = FHavenCasinoConfig::BetDenominationsForGame(ESkyburnProtocolCasinoGame::Slots);
	if (Denoms.Num() == 0)
	{
		return;
	}
	BetIndex = FMath::Clamp(BetIndex + Direction, 0, Denoms.Num() - 1);
	ScreenLine = FString::Printf(TEXT("Bet %d"), CurrentBetAmount());
}

void AHavenSlotMachineActor::HandleInteract(APawn* InstigatorPawn)
{
	if (APlayerController* PC = InstigatorPawn ? Cast<APlayerController>(InstigatorPawn->GetController()) : nullptr)
	{
		if (UHavenPlayerComponent* Haven = UHavenPlayerComponent::FindOrAdd(PC))
		{
			Haven->EngageCasino(this);
		}
	}
}

bool AHavenSlotMachineActor::HandleWorldClick(APawn* Pawn, FName HitId)
{
	if (!HasAuthority() || !Pawn || SpinRemaining >= 0.f)
	{
		return false;
	}
	Occupant = Pawn;
	if (HitId == TEXT("Btn_BetMinus")) StepBet(-1);
	else if (HitId == TEXT("Btn_BetPlus")) StepBet(1);
	else if (HitId == TEXT("Btn_Max"))
	{
		BetIndex = FHavenCasinoConfig::BetDenominationsForGame(ESkyburnProtocolCasinoGame::Slots).Num() - 1;
		ScreenLine = FString::Printf(TEXT("Bet %d"), CurrentBetAmount());
	}
	else if (HitId == TEXT("Btn_Spin") || HitId == TEXT("Btn_Lever"))
	{
		StartSpin(Pawn);
	}
	RefreshScreen();
	return true;
}

void AHavenSlotMachineActor::StartSpin(APawn* Pawn)
{
	UHavenWalletComponent* Wallet = UHavenWalletComponent::FindOrAdd(Pawn->GetPlayerState<ASkyburnProtocolPlayerState>());
	FText Error;
	const int32 Bet = CurrentBetAmount();
	if (!Wallet || !Wallet->TryWager(Bet, Error, ESkyburnProtocolCasinoGame::Slots, 0))
	{
		ScreenLine = Error.IsEmpty() ? TEXT("Spin refused.") : Error.ToString();
		return;
	}
	LockedBet = Bet;
	SpinPawn = Pawn;
	SpinPlayer = Pawn->GetPlayerState<ASkyburnProtocolPlayerState>();
	ReelSymbolA = FMath::RandRange(0, 4);
	ReelSymbolB = FMath::RandRange(0, 4);
	ReelSymbolC = FMath::RandRange(0, 4);
	SpinRemaining = FHavenCasinoConfig::Get().SlotsSpinSeconds;
	ScreenLine = TEXT("Spinning");
}

void AHavenSlotMachineActor::FinishSpin()
{
	const int32 Credit = HavenCasinoLimits::SlotsCredit(ReelSymbolA, ReelSymbolB, ReelSymbolC, LockedBet);
	if (UHavenWalletComponent* Wallet = UHavenWalletComponent::FindOrAdd(SpinPlayer.Get()))
	{
		if (Credit > 0)
		{
			Wallet->CreditWin(Credit);
		}
	}
	LastPayout = Credit;
	ScreenLine = FString::Printf(TEXT("Paid %d"), Credit);
	SpinRemaining = -1.f;
	LockedBet = 0;
	SpinPawn.Reset();
	SpinPlayer.Reset();
	RefreshScreen();
}

void AHavenSlotMachineActor::Leave(APawn* Pawn)
{
	if (Occupant.Get() == Pawn)
	{
		Occupant.Reset();
	}
	// Spin keeps running and pays the wallet that started it.
}

void AHavenSlotMachineActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (SpinRemaining >= 0.f)
	{
		if (ReelA) ReelA->AddLocalRotation(FRotator(0.f, 720.f * DeltaSeconds, 0.f));
		if (ReelB) ReelB->AddLocalRotation(FRotator(0.f, 640.f * DeltaSeconds, 0.f));
		if (ReelC) ReelC->AddLocalRotation(FRotator(0.f, 560.f * DeltaSeconds, 0.f));
		if (HasAuthority())
		{
			SpinRemaining -= DeltaSeconds;
			if (SpinRemaining <= 0.f)
			{
				FinishSpin();
			}
		}
	}
	RefreshScreen();
}

void AHavenSlotMachineActor::RefreshScreen()
{
	if (!ScreenText)
	{
		return;
	}
	int32 Chips = 0;
	if (APawn* Pawn = Occupant.Get())
	{
		if (UHavenChipBagComponent* Bag = UHavenChipBagComponent::FindOrAdd(Pawn->GetPlayerState<ASkyburnProtocolPlayerState>()))
		{
			Chips = Bag->GetChipValue();
		}
	}
	ScreenText->SetText(FText::FromString(FString::Printf(TEXT("%s\nBet %d  Payout %d\nChips %d"), *ScreenLine, CurrentBetAmount(), LastPayout, Chips)));
}

FVector AHavenSlotMachineActor::GetSeatCameraLocation() const
{
	if (Mesh && Mesh->GetStaticMesh() && Mesh->GetStaticMesh()->GetPathName().StartsWith(TEXT("/Game/Art/HavenRound/")))
	{
		return GetActorTransform().TransformPosition(FVector(0.f, 205.f, 175.f));
	}
	return GetActorLocation() + FVector(-70.f, 0.f, 80.f);
}

FRotator AHavenSlotMachineActor::GetSeatCameraRotation() const
{
	if (Mesh && Mesh->GetStaticMesh() && Mesh->GetStaticMesh()->GetPathName().StartsWith(TEXT("/Game/Art/HavenRound/")))
	{
		return (GetActorTransform().TransformPosition(FVector(0.f, 25.f, 125.f)) - GetSeatCameraLocation()).Rotation();
	}
	return (GetActorLocation() + FVector(0.f, 0.f, 40.f) - GetSeatCameraLocation()).Rotation();
}

AHavenCosmeticsKioskActor::AHavenCosmeticsKioskActor()
{
	StationKind = EHavenStationKind::CosmeticsKiosk;
	DisplayName = FText::FromString(TEXT("Cosmetics"));
	PromptAction = FText::FromString(TEXT("Browse cosmetics"));
}

void AHavenCosmeticsKioskActor::BeginPlay()
{
	Super::BeginPlay();
	HavenApplyGreyboxMesh(Mesh, TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(0.7f, 0.5f, 1.4f), FLinearColor(0.18f, 0.16f, 0.14f));
}

void AHavenCosmeticsKioskActor::HandleInteract(APawn* InstigatorPawn)
{
	Super::HandleInteract(InstigatorPawn);
}

AHavenQuestTerminalActor::AHavenQuestTerminalActor()
{
	StationKind = EHavenStationKind::QuestTerminal;
	DisplayName = FText::FromString(TEXT("Haven Relay"));
	PromptAction = FText::FromString(TEXT("Use quest terminal"));
}

void AHavenQuestTerminalActor::BeginPlay()
{
	Super::BeginPlay();
	HavenApplyGreyboxMesh(Mesh, TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(0.55f, 0.35f, 1.5f), FLinearColor(0.08f, 0.1f, 0.12f));
}

void AHavenQuestTerminalActor::HandleInteract(APawn* InstigatorPawn)
{
	Super::HandleInteract(InstigatorPawn);
}

AHavenQuestGiverActor::AHavenQuestGiverActor()
{
	StationKind = EHavenStationKind::QuestGiver;
	DisplayName = FText::FromString(TEXT("Sera Holt"));
	PromptAction = FText::FromString(TEXT("Talk to Sera Holt"));
}

void AHavenQuestGiverActor::BeginPlay()
{
	Super::BeginPlay();
	HavenApplyGreyboxMesh(Mesh, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), FVector(0.42f, 0.42f, 1.7f), FLinearColor(0.2f, 0.18f, 0.14f));
	SetActorHiddenInGame(!bEnabledNPC);
	SetActorEnableCollision(bEnabledNPC);
}

void AHavenQuestGiverActor::HandleInteract(APawn* InstigatorPawn)
{
	if (bEnabledNPC)
	{
		Super::HandleInteract(InstigatorPawn);
	}
}

AHavenMarketStallActor::AHavenMarketStallActor()
{
	StationKind = EHavenStationKind::MarketStall;
	PromptAction = FText::FromString(TEXT("Browse stall"));
}

void AHavenMarketStallActor::BeginPlay()
{
	Super::BeginPlay();
	HavenApplyGreyboxMesh(Mesh, TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(1.1f, 0.7f, 0.9f), FLinearColor(0.2f, 0.17f, 0.12f));
}

void AHavenMarketStallActor::HandleInteract(APawn* InstigatorPawn)
{
	Super::HandleInteract(InstigatorPawn);
}

AHavenSeatActor::AHavenSeatActor()
{
	StationKind = EHavenStationKind::Seat;
	PromptAction = FText::FromString(TEXT("Sit"));
}

void AHavenSeatActor::BeginPlay()
{
	Super::BeginPlay();
	HavenApplyGreyboxMesh(Mesh, TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(0.9f, 0.4f, 0.28f), FLinearColor(0.18f, 0.16f, 0.13f));
}

FText AHavenSeatActor::GetInteractPrompt() const
{
	return Occupant.IsValid() ? FText::FromString(TEXT("Stand")) : FText::FromString(TEXT("Sit"));
}

void AHavenSeatActor::HandleInteract(APawn* InstigatorPawn)
{
	Super::HandleInteract(InstigatorPawn);
}

void AHavenSeatActor::SetOccupiedBy(APawn* Pawn, bool bSit)
{
	if (!Pawn)
	{
		return;
	}
	if (bSit)
	{
		if (Occupant.IsValid() && Occupant.Get() != Pawn)
		{
			return;
		}
		SavedPawnTransform = Pawn->GetActorTransform();
		Occupant = Pawn;
		Pawn->SetActorLocation(GetActorLocation() + FVector(0.f, 0.f, 50.f));
		if (ACharacter* Character = Cast<ACharacter>(Pawn))
		{
			if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
			{
				Move->DisableMovement();
			}
		}
		PromptAction = FText::FromString(TEXT("Stand"));
	}
	else if (Occupant.Get() == Pawn)
	{
		Pawn->SetActorTransform(SavedPawnTransform);
		if (ACharacter* Character = Cast<ACharacter>(Pawn))
		{
			if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
			{
				Move->SetMovementMode(MOVE_Walking);
			}
		}
		Occupant.Reset();
		PromptAction = FText::FromString(TEXT("Sit"));
	}
}
