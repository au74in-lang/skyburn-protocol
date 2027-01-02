// Copyright Skyburn Protocol. All Rights Reserved.

#include "Haven/HavenRouletteTableActor.h"
#include "Haven/HavenCasinoClick.h"
#include "Haven/HavenCasinoConfig.h"
#include "Haven/HavenMeshUtil.h"
#include "Haven/HavenPlayerComponent.h"
#include "Haven/HavenRouletteRules.h"
#include "Haven/HavenWalletComponent.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"

AHavenRouletteTableActor::AHavenRouletteTableActor()
{
	StationKind = EHavenStationKind::RouletteTable;
	DisplayName = FText::FromString(TEXT("Roulette"));
	PromptAction = FText::FromString(TEXT("Play roulette"));
	Wheel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Wheel"));
	Wheel->SetupAttachment(Mesh);
	Ball = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ball"));
	Ball->SetupAttachment(Wheel);
	BoardText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("BoardText"));
	BoardText->SetupAttachment(Mesh);
	BoardText->SetRelativeLocation(FVector(0.f, 0.f, 140.f));
	BoardText->SetHorizontalAlignment(EHTA_Center);
	BoardText->SetWorldSize(16.f);
	BoardText->SetTextRenderColor(FColor::White);
	BoardText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AHavenRouletteTableActor::BeginPlay()
{
	Super::BeginPlay();
	HavenApplyGreyboxMesh(Mesh, TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(3.2f, 1.8f, 0.18f), FLinearColor(0.05f, 0.28f, 0.12f));
	if (UStaticMesh* RealWheel = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/CasinoProps/Meshes/SM_Haven_RouletteWheel.SM_Haven_RouletteWheel")))
	{
		Wheel->SetStaticMesh(RealWheel);
		Wheel->SetRelativeScale3D(FVector::OneVector);
		if (Mesh && Mesh->DoesSocketExist(TEXT("SOCKET_WheelMount")))
		{
			Wheel->AttachToComponent(Mesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("SOCKET_WheelMount"));
		}
	}
	else
	{
		HavenApplyGreyboxMesh(Wheel, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), FVector(0.7f, 0.7f, 0.12f), FLinearColor(0.28f, 0.16f, 0.08f));
	}
	UStaticMeshComponent* Rim = NewObject<UStaticMeshComponent>(this, TEXT("WoodRim"));
	Rim->SetupAttachment(Mesh);
	Rim->RegisterComponent();
	HavenApplyGreyboxMesh(Rim, TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(3.5f, 2.1f, 0.08f), FLinearColor(0.32f, 0.18f, 0.08f));
	Rim->SetRelativeLocation(FVector(0.f, 0.f, -6.f));
	UStaticMeshComponent* ArmL = NewObject<UStaticMeshComponent>(this, TEXT("ArmL"));
	ArmL->SetupAttachment(Mesh);
	ArmL->RegisterComponent();
	HavenApplyGreyboxMesh(ArmL, TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(3.4f, 0.18f, 0.12f), FLinearColor(0.18f, 0.08f, 0.05f));
	ArmL->SetRelativeLocation(FVector(0.f, -110.f, 8.f));
	UStaticMeshComponent* ArmR = NewObject<UStaticMeshComponent>(this, TEXT("ArmR"));
	ArmR->SetupAttachment(Mesh);
	ArmR->RegisterComponent();
	HavenApplyGreyboxMesh(ArmR, TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(3.4f, 0.18f, 0.12f), FLinearColor(0.18f, 0.08f, 0.05f));
	ArmR->SetRelativeLocation(FVector(0.f, 110.f, 8.f));
	if (!Mesh || !Mesh->DoesSocketExist(TEXT("SOCKET_WheelMount"))) { Wheel->SetRelativeLocation(FVector(-150.f, 0.f, 28.f)); }
	if (UStaticMesh* RealBall = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/CasinoProps/Meshes/SM_Haven_RouletteBall.SM_Haven_RouletteBall")))
	{
		Ball->SetStaticMesh(RealBall);
		Ball->SetRelativeScale3D(FVector::OneVector);
	}
	else
	{
		HavenApplyGreyboxMesh(Ball, TEXT("/Engine/BasicShapes/Sphere.Sphere"), FVector(0.08f, 0.08f, 0.08f), FLinearColor(0.92f, 0.92f, 0.9f));
	}
	Ball->SetRelativeLocation(FVector(28.f, 0.f, 10.f));
	BuildLayout();
	const TArray<int32>& Denoms = FHavenCasinoConfig::BetDenominationsForGame(ESkyburnProtocolCasinoGame::Roulette);
	for (int32 i = 0; i < Denoms.Num(); ++i)
	{
		const FName StackId = *FString::Printf(TEXT("ChipStack_%d"), Denoms[i]);
		SelectStacks.Add(HavenEnsureChipMesh(this, Mesh, StackId, FVector(150.f, -60.f + i * 18.f, 18.f), HavenChipColor(Denoms[i])));
	}
	PhaseTimeRemaining = static_cast<float>(FHavenCasinoConfig::Get().RouletteBetSeconds);
	RefreshBoard();
}

void AHavenRouletteTableActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHavenRouletteTableActor, Phase);
	DOREPLIFETIME(AHavenRouletteTableActor, PhaseTimeRemaining);
	DOREPLIFETIME(AHavenRouletteTableActor, WinningNumber);
	DOREPLIFETIME(AHavenRouletteTableActor, Bets);
	DOREPLIFETIME(AHavenRouletteTableActor, LastResultLine);
}

void AHavenRouletteTableActor::AddSpot(FName SpotId, const FVector& Local, const FVector& Scale, const FLinearColor& Color)
{
	UStaticMeshComponent* SpotMesh = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("Spot_%s"), *SpotId.ToString()));
	SpotMesh->SetupAttachment(Mesh);
	SpotMesh->RegisterComponent();
	HavenApplyGreyboxMesh(SpotMesh, TEXT("/Engine/BasicShapes/Cube.Cube"), Scale, Color);
	SpotMesh->SetRelativeLocation(Local);
	SpotMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SpotMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	SpotMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	FHavenRouletteSpot Spot;
	Spot.SpotId = SpotId;
	Spot.Mesh = SpotMesh;
	Spot.LocalLocation = Local;
	Spots.Add(Spot);
}

void AHavenRouletteTableActor::BuildLayout()
{
	if (Spots.Num() > 0)
	{
		return;
	}

	AddSpot(TEXT("n0"), FVector(-110.f, 0.f, 12.f), FVector(0.18f, 0.72f, 0.04f), FLinearColor(0.08f, 0.42f, 0.16f));
	for (int32 N = 1; N <= 36; ++N)
	{
		const int32 Col = (N - 1) / 3;
		const int32 Row = (N - 1) % 3;
		const FVector Loc(-80.f + Col * 18.f, (Row - 1) * 22.f, 12.f);
		const FLinearColor Color = HavenRouletteRules::IsRed(N) ? FLinearColor(0.45f, 0.08f, 0.08f) : FLinearColor(0.06f, 0.06f, 0.07f);
		AddSpot(*FString::Printf(TEXT("n%d"), N), Loc, FVector(0.16f, 0.18f, 0.04f), Color);
	}

	for (int32 N = 1; N <= 36; ++N)
	{
		const int32 Col = (N - 1) / 3;
		const int32 Row = (N - 1) % 3;
		if (Row < 2)
		{
			AddSpot(*FString::Printf(TEXT("split_%d_%d"), N, N + 1), FVector(-80.f + Col * 18.f, (Row - 0.5f) * 22.f, 13.f), FVector(0.12f, 0.05f, 0.03f), FLinearColor(0.2f, 0.2f, 0.18f));
		}
		if (N + 3 <= 36)
		{
			AddSpot(*FString::Printf(TEXT("split_%d_%d"), N, N + 3), FVector(-71.f + Col * 18.f, (Row - 1) * 22.f, 13.f), FVector(0.05f, 0.12f, 0.03f), FLinearColor(0.2f, 0.2f, 0.18f));
		}
	}
	AddSpot(TEXT("split_0_1"), FVector(-95.f, -22.f, 13.f), FVector(0.08f, 0.08f, 0.03f), FLinearColor(0.2f, 0.2f, 0.18f));
	AddSpot(TEXT("split_0_2"), FVector(-95.f, 0.f, 13.f), FVector(0.08f, 0.08f, 0.03f), FLinearColor(0.2f, 0.2f, 0.18f));
	AddSpot(TEXT("split_0_3"), FVector(-95.f, 22.f, 13.f), FVector(0.08f, 0.08f, 0.03f), FLinearColor(0.2f, 0.2f, 0.18f));

	for (int32 Street = 0; Street < 12; ++Street)
	{
		const int32 A = Street * 3 + 1;
		AddSpot(*FString::Printf(TEXT("street_%d_%d_%d"), A, A + 1, A + 2), FVector(-80.f + Street * 18.f, -40.f, 12.f), FVector(0.16f, 0.08f, 0.03f), FLinearColor(0.16f, 0.16f, 0.14f));
	}
	for (int32 Col = 0; Col < 11; ++Col)
	{
		for (int32 Row = 0; Row < 2; ++Row)
		{
			const int32 A = Col * 3 + Row + 1;
			AddSpot(*FString::Printf(TEXT("corner_%d_%d_%d_%d"), A, A + 1, A + 3, A + 4), FVector(-71.f + Col * 18.f, (Row - 0.5f) * 22.f, 14.f), FVector(0.05f, 0.05f, 0.03f), FLinearColor(0.24f, 0.22f, 0.16f));
		}
	}
	for (int32 Line = 0; Line < 11; ++Line)
	{
		const int32 A = Line * 3 + 1;
		AddSpot(*FString::Printf(TEXT("six_%d_%d_%d_%d_%d_%d"), A, A + 1, A + 2, A + 3, A + 4, A + 5), FVector(-71.f + Line * 18.f, -40.f, 13.f), FVector(0.06f, 0.08f, 0.03f), FLinearColor(0.18f, 0.18f, 0.16f));
	}

	AddSpot(TEXT("dozen1"), FVector(-50.f, 52.f, 12.f), FVector(0.7f, 0.12f, 0.04f), FLinearColor(0.1f, 0.1f, 0.12f));
	AddSpot(TEXT("dozen2"), FVector(16.f, 52.f, 12.f), FVector(0.7f, 0.12f, 0.04f), FLinearColor(0.1f, 0.1f, 0.12f));
	AddSpot(TEXT("dozen3"), FVector(82.f, 52.f, 12.f), FVector(0.7f, 0.12f, 0.04f), FLinearColor(0.1f, 0.1f, 0.12f));
	AddSpot(TEXT("col1"), FVector(128.f, -22.f, 12.f), FVector(0.12f, 0.18f, 0.04f), FLinearColor(0.1f, 0.1f, 0.12f));
	AddSpot(TEXT("col2"), FVector(128.f, 0.f, 12.f), FVector(0.12f, 0.18f, 0.04f), FLinearColor(0.1f, 0.1f, 0.12f));
	AddSpot(TEXT("col3"), FVector(128.f, 22.f, 12.f), FVector(0.12f, 0.18f, 0.04f), FLinearColor(0.1f, 0.1f, 0.12f));
	AddSpot(TEXT("low"), FVector(-72.f, 72.f, 12.f), FVector(0.28f, 0.1f, 0.04f), FLinearColor(0.1f, 0.1f, 0.12f));
	AddSpot(TEXT("even"), FVector(-40.f, 72.f, 12.f), FVector(0.28f, 0.1f, 0.04f), FLinearColor(0.1f, 0.1f, 0.12f));
	AddSpot(TEXT("red"), FVector(-8.f, 72.f, 12.f), FVector(0.28f, 0.1f, 0.04f), FLinearColor(0.45f, 0.08f, 0.08f));
	AddSpot(TEXT("black"), FVector(24.f, 72.f, 12.f), FVector(0.28f, 0.1f, 0.04f), FLinearColor(0.06f, 0.06f, 0.07f));
	AddSpot(TEXT("odd"), FVector(56.f, 72.f, 12.f), FVector(0.28f, 0.1f, 0.04f), FLinearColor(0.1f, 0.1f, 0.12f));
	AddSpot(TEXT("high"), FVector(88.f, 72.f, 12.f), FVector(0.28f, 0.1f, 0.04f), FLinearColor(0.1f, 0.1f, 0.12f));
}

void AHavenRouletteTableActor::HandleInteract(APawn* InstigatorPawn)
{
	if (APlayerController* PC = InstigatorPawn ? Cast<APlayerController>(InstigatorPawn->GetController()) : nullptr)
	{
		if (UHavenPlayerComponent* Haven = UHavenPlayerComponent::FindOrAdd(PC))
		{
			Haven->BeginRoulettePlay(this);
		}
	}
}

UHavenWalletComponent* AHavenRouletteTableActor::WalletOf(APawn* Pawn) const
{
	ASkyburnProtocolPlayerState* PS = Pawn ? Pawn->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr;
	return UHavenWalletComponent::FindOrAdd(PS);
}

int32 AHavenRouletteTableActor::PlayerStakeOnTable(int32 PlayerId) const
{
	int32 Total = 0;
	for (const FHavenRouletteBet& Bet : Bets)
	{
		if (Bet.PlayerId == PlayerId)
		{
			Total += Bet.Amount;
		}
	}
	return Total;
}

bool AHavenRouletteTableActor::TryPlaceChip(APawn* Bettor, FName SpotId, int32 Amount, FText& OutError)
{
	if (!HasAuthority() || !Bettor)
	{
		OutError = FText::FromString(TEXT("Bet refused."));
		return false;
	}
	if (Phase != EHavenRoulettePhase::Betting)
	{
		OutError = FText::FromString(TEXT("Betting is closed. Wait for the next round."));
		return false;
	}
	{
		const FString SpotText = SpotId.ToString();
		if (SpotText.IsNumeric())
		{
			SpotId = FName(*FString::Printf(TEXT("n%s"), *SpotText));
		}
	}
	if (SpotId.IsNone())
	{
		OutError = FText::FromString(TEXT("Pick a spot on the layout."));
		return false;
	}
	bool bKnown = false;
	for (const FHavenRouletteSpot& Spot : Spots)
	{
		if (Spot.SpotId == SpotId)
		{
			bKnown = true;
			break;
		}
	}
	if (!bKnown)
	{
		OutError = FText::FromString(TEXT("Unknown roulette spot."));
		return false;
	}

	ASkyburnProtocolPlayerState* PS = Bettor->GetPlayerState<ASkyburnProtocolPlayerState>();
	const int32 PlayerId = PS ? PS->GetPlayerId() : 0;
	int32 AlreadyOnSpot = 0;
	for (const FHavenRouletteBet& Bet : Bets)
	{
		if (Bet.PlayerId == PlayerId && Bet.SpotId == SpotId)
		{
			AlreadyOnSpot += Bet.Amount;
		}
	}

	UHavenWalletComponent* Wallet = WalletOf(Bettor);
	if (!Wallet || !Wallet->TryWager(Amount, OutError, ESkyburnProtocolCasinoGame::Roulette, AlreadyOnSpot))
	{
		return false;
	}

	bool bMerged = false;
	for (FHavenRouletteBet& Bet : Bets)
	{
		if (Bet.PlayerId == PlayerId && Bet.SpotId == SpotId)
		{
			Bet.Amount += Amount;
			bMerged = true;
			break;
		}
	}
	if (!bMerged)
	{
		FHavenRouletteBet Bet;
		Bet.PlayerId = PlayerId;
		Bet.SpotId = SpotId;
		Bet.Amount = Amount;
		Bets.Add(Bet);
	}
	RefreshChips();
	OutError = FText::FromString(FString::Printf(TEXT("Placed %d on %s."), Amount, *SpotId.ToString()));
	return true;
}

bool AHavenRouletteTableActor::TryClearBets(APawn* Bettor, FText& OutError)
{
	if (!HasAuthority() || !Bettor)
	{
		OutError = FText::FromString(TEXT("Clear refused."));
		return false;
	}
	if (Phase != EHavenRoulettePhase::Betting)
	{
		OutError = FText::FromString(TEXT("Bets are locked."));
		return false;
	}
	ASkyburnProtocolPlayerState* PS = Bettor->GetPlayerState<ASkyburnProtocolPlayerState>();
	const int32 PlayerId = PS ? PS->GetPlayerId() : 0;
	UHavenWalletComponent* Wallet = WalletOf(Bettor);
	int32 Refund = 0;
	for (int32 i = Bets.Num() - 1; i >= 0; --i)
	{
		if (Bets[i].PlayerId == PlayerId)
		{
			Refund += Bets[i].Amount;
			Bets.RemoveAt(i);
		}
	}
	if (Wallet && Refund > 0)
	{
		Wallet->RefundWager(Refund);
	}
	RefreshChips();
	OutError = FText::FromString(Refund > 0 ? TEXT("Bets cleared.") : TEXT("No bets to clear."));
	return true;
}

bool AHavenRouletteTableActor::TryRemoveChip(APawn* Bettor, FName SpotId, int32 Amount, FText& OutError)
{
	if (!HasAuthority() || !Bettor || Phase != EHavenRoulettePhase::Betting)
	{
		OutError = FText::FromString(TEXT("Cannot remove that chip."));
		return false;
	}
	ASkyburnProtocolPlayerState* PS = Bettor->GetPlayerState<ASkyburnProtocolPlayerState>();
	const int32 PlayerId = PS ? PS->GetPlayerId() : 0;
	for (int32 i = 0; i < Bets.Num(); ++i)
	{
		if (Bets[i].PlayerId == PlayerId && Bets[i].SpotId == SpotId && Bets[i].Amount >= Amount)
		{
			Bets[i].Amount -= Amount;
			if (Bets[i].Amount <= 0)
			{
				Bets.RemoveAt(i);
			}
			if (UHavenWalletComponent* Wallet = WalletOf(Bettor))
			{
				Wallet->RefundWager(Amount);
			}
			RefreshChips();
			OutError = FText::FromString(TEXT("Chip removed."));
			return true;
		}
	}
	OutError = FText::FromString(TEXT("No chip to remove."));
	return false;
}

void AHavenRouletteTableActor::HighlightSpot(FName SpotId)
{
	for (FHavenRouletteSpot& Spot : Spots)
	{
		if (!Spot.Mesh)
		{
			continue;
		}
		const bool bNumber = Spot.SpotId.ToString().StartsWith(TEXT("n"));
		const bool bCovered = !SpotId.IsNone() && bNumber && HavenRouletteRules::SpotWins(SpotId, FCString::Atoi(*Spot.SpotId.ToString().Mid(1)));
		Spot.Mesh->SetRenderCustomDepth(bCovered || Spot.SpotId == SpotId);
	}
}

int32 AHavenRouletteTableActor::GetPlayerTotalBet(int32 PlayerId) const
{
	return PlayerStakeOnTable(PlayerId);
}

FString AHavenRouletteTableActor::GetWinnersBanner() const
{
	return LastResultLine;
}

FVector AHavenRouletteTableActor::GetLayoutCameraLocation() const
{
	return GetActorLocation() + FVector(0.f, 0.f, 280.f);
}

FVector AHavenRouletteTableActor::GetWheelCameraLocation() const
{
	return Wheel ? Wheel->GetComponentLocation() + FVector(0.f, -80.f, 70.f) : GetActorLocation() + FVector(-150.f, -80.f, 90.f);
}

FName AHavenRouletteTableActor::FindSpotFromHit(const UPrimitiveComponent* HitComp) const
{
	if (!HitComp)
	{
		return NAME_None;
	}
	for (const FHavenRouletteSpot& Spot : Spots)
	{
		if (Spot.Mesh == HitComp)
		{
			return Spot.SpotId;
		}
	}
	return NAME_None;
}

FString AHavenRouletteTableActor::GetBoardStatus() const
{
	const int32 Seconds = FMath::CeilToInt(PhaseTimeRemaining);
	switch (Phase)
	{
	case EHavenRoulettePhase::Spinning:
		// ALL BETS SET only at the moment the timer ends. Never together with WINNERS.
		return PhaseTimeRemaining > static_cast<float>(FHavenCasinoConfig::Get().RouletteSpinSeconds) - 1.5f
			? TEXT("ALL BETS SET")
			: FString();
	case EHavenRoulettePhase::Result:
	case EHavenRoulettePhase::Payout:
		return FString::Printf(TEXT("WINNERS  %d"), WinningNumber);
	case EHavenRoulettePhase::Betting:
	default:
		return FString::Printf(TEXT("%d"), Seconds);
	}
}

void AHavenRouletteTableActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority())
	{
		PhaseTimeRemaining -= DeltaSeconds;
		if (PhaseTimeRemaining <= 0.f)
		{
			AdvancePhase();
		}
	}
	if (Phase == EHavenRoulettePhase::Spinning && Wheel)
	{
		Wheel->AddLocalRotation(FRotator(0.f, 220.f * DeltaSeconds, 0.f));
		if (Ball)
		{
			Ball->AddLocalRotation(FRotator(0.f, -480.f * DeltaSeconds, 0.f));
		}
	}
	RefreshChips();
	RefreshBoard();
}

void AHavenRouletteTableActor::AdvancePhase()
{
	const FHavenCasinoConfigData& Config = FHavenCasinoConfig::Get();
	switch (Phase)
	{
	case EHavenRoulettePhase::Betting:
		Phase = EHavenRoulettePhase::Spinning;
		PhaseTimeRemaining = static_cast<float>(Config.RouletteSpinSeconds);
		WinningNumber = -1;
		LastResultLine = TEXT("All bets set");
		break;
	case EHavenRoulettePhase::Spinning:
		ResolveSpin();
		Phase = EHavenRoulettePhase::Result;
		PhaseTimeRemaining = static_cast<float>(Config.RouletteResultSeconds);
		break;
	case EHavenRoulettePhase::Result:
		PayBets();
		Phase = EHavenRoulettePhase::Payout;
		PhaseTimeRemaining = static_cast<float>(Config.RoulettePayoutSeconds);
		break;
	case EHavenRoulettePhase::Payout:
	default:
		Bets.Reset();
		WinningNumber = -1;
		LastResultLine.Reset();
		Phase = EHavenRoulettePhase::Betting;
		PhaseTimeRemaining = static_cast<float>(Config.RouletteBetSeconds);
		break;
	}
}

void AHavenRouletteTableActor::ResolveSpin()
{
	WinningNumber = FMath::RandRange(0, 36);
	LastResultLine = FString::Printf(TEXT("Winning number %d"), WinningNumber);
}

bool AHavenRouletteTableActor::SpotWins(FName SpotId, int32 Winning) const
{
	return HavenRouletteRules::SpotWins(SpotId, Winning);
}

int32 AHavenRouletteTableActor::PayoutFor(FName SpotId, int32 Amount, int32 Winning) const
{
	return SpotWins(SpotId, Winning) ? HavenRouletteRules::CreditOnWin(SpotId, Amount) : 0;
}

void AHavenRouletteTableActor::PayBets()
{
	TMap<int32, int32> Credits;
	int32 WinnerCount = 0;
	for (const FHavenRouletteBet& Bet : Bets)
	{
		const int32 Credit = PayoutFor(Bet.SpotId, Bet.Amount, WinningNumber);
		if (Credit > 0)
		{
			Credits.FindOrAdd(Bet.PlayerId) += Credit;
			++WinnerCount;
		}
	}

	if (UWorld* World = GetWorld())
	{
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PC = It->Get();
			ASkyburnProtocolPlayerState* PS = PC ? PC->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr;
			if (!PS)
			{
				continue;
			}
			if (const int32* Credit = Credits.Find(PS->GetPlayerId()))
			{
				if (UHavenWalletComponent* Wallet = UHavenWalletComponent::FindOrAdd(PS))
				{
					Wallet->CreditWin(*Credit);
				}
			}
		}
	}

	LastResultLine = WinnerCount > 0
		? FString::Printf(TEXT("Winning number %d. Winners paid."), WinningNumber)
		: FString::Printf(TEXT("Winning number %d. No winners."), WinningNumber);
}

void AHavenRouletteTableActor::RefreshBoard()
{
	if (!BoardText)
	{
		return;
	}
	bool bEngaged = false;
	if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		if (UHavenPlayerComponent* Haven = PC->FindComponentByClass<UHavenPlayerComponent>())
		{
			bEngaged = Haven->IsEngagedWith(this);
		}
	}
	const FString Status = bEngaged ? GetBoardStatus() : FString();
	BoardText->SetVisibility(bEngaged && !Status.IsEmpty());
	BoardText->SetText(FText::FromString(Status));
}

void AHavenRouletteTableActor::RefreshChips()
{
	for (UStaticMeshComponent* Chip : ChipMeshes)
	{
		if (Chip)
		{
			Chip->DestroyComponent();
		}
	}
	ChipMeshes.Reset();

	TMap<FName, int32> Stacks;
	for (const FHavenRouletteBet& Bet : Bets)
	{
		Stacks.FindOrAdd(Bet.SpotId) += 1;
	}

	int32 ChipIndex = 0;
	for (const FHavenRouletteBet& Bet : Bets)
	{
		FVector Local = FVector::ZeroVector;
		for (const FHavenRouletteSpot& Spot : Spots)
		{
			if (Spot.SpotId == Bet.SpotId)
			{
				Local = Spot.LocalLocation;
				break;
			}
		}
		UStaticMeshComponent* Chip = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("ChipVis_%d"), ChipIndex++));
		Chip->SetupAttachment(Mesh);
		Chip->RegisterComponent();
		HavenApplyGreyboxMesh(Chip, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), FVector(0.08f, 0.08f, 0.03f), FLinearColor(0.92f, 0.82f, 0.28f));
		Chip->SetRelativeLocation(Local + FVector(0.f, 0.f, 8.f + 3.f * (ChipIndex % 4)));
		Chip->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		ChipMeshes.Add(Chip);
	}
}
