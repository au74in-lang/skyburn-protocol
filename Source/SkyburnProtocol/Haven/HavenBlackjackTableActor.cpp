// Copyright Skyburn Protocol. All Rights Reserved.

#include "Haven/HavenBlackjackTableActor.h"
#include "Haven/HavenBlackjackDev.h"
#include "UI/Haven/HavenContextPromptWidget.h"
#include "Haven/HavenBlackjackRules.h"
#include "Haven/HavenCasinoClick.h"
#include "Haven/HavenCasinoConfig.h"
#include "Haven/HavenChipBagComponent.h"
#include "Haven/HavenChipVisuals.h"
#include "Haven/HavenMeshUtil.h"
#include "Components/WidgetComponent.h"
#include "Haven/HavenPlayerComponent.h"
#include "Haven/HavenWalletComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/TextRenderComponent.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "EngineUtils.h"

namespace
{
	// The automated table's player side faces the actor's positive Y axis.
	constexpr float BJFeltZ = 77.4f;
	FRotator BJFlatRotation()
	{
		return FRotationMatrix::MakeFromXZ(FVector(0.f, 0.f, 1.f), FVector(0.f, -1.f, 0.f)).Rotator();
	}
	bool BJSideLayout(const TArray<FHavenSideBetDef>& Enabled, FName Id, FVector2D& OutOffset, FVector2D& OutHalf)
	{
		static const FName Order[] = {
			TEXT("perfectPairs"), TEXT("twentyOnePlusThree"), TEXT("luckyLadies"), TEXT("busterBlackjack"),
			TEXT("royalMatch"), TEXT("matchTheDealer"), TEXT("luckyLucky"), TEXT("hot3")
		};
		int32 Index = 0;
		bool bFound = false;
		for (const FName Candidate : Order)
		{
			const bool bOn = Enabled.ContainsByPredicate([&](const FHavenSideBetDef& Bet) { return Bet.Id == Candidate; });
			if (!bOn) continue;
			if (Candidate == Id) { bFound = true; break; }
			++Index;
		}
		if (!bFound) return false;
		// 2x2 side bets, shifted toward the dealer so the cards zone sits above the main bet.
		const float Width = (72.f - 3.2f) / 2.f;
		const float SideShift = 11.f;
		const float SideH = 30.f;
		const float Top = SideH * .5f + SideShift - 6.2f;
		const float Bot = -SideH * .5f + SideShift + 1.6f;
		const float CellH = (Top - Bot) / 2.f;
		const float LocalV = Top - (Index / 2 + .5f) * CellH;
		OutOffset = FVector2D((Index % 2 == 0 ? -1.f : 1.f) * Width * .5f, 54.128f - LocalV);
		OutHalf = FVector2D(Width * .5f, CellH * .5f);
		return true;
	}
	FString BJRank(int32 Rank, int32 Suit)
	{
		static const TCHAR* Names[] = { TEXT("?"), TEXT("A"), TEXT("2"), TEXT("3"), TEXT("4"), TEXT("5"), TEXT("6"), TEXT("7"), TEXT("8"), TEXT("9"), TEXT("10"), TEXT("J"), TEXT("Q"), TEXT("K") };
		static const TCHAR* Suits[] = { TEXT("H"), TEXT("D"), TEXT("C"), TEXT("S") };
		return FString::Printf(TEXT("%s\n%s"), Names[FMath::Clamp(Rank, 0, 13)], Suits[FMath::Clamp(Suit, 0, 3)]);
	}
	const TCHAR* BJChipMaterial(int32 Denom)
	{
		switch (Denom)
		{
		case 1000: return TEXT("M_HavenRound_BJChipGreen");
		case 5000: return TEXT("M_HavenRound_BJChipTerracotta");
		case 10000: return TEXT("M_HavenRound_BJChipTerracotta");
		case 25000: return TEXT("M_HavenRound_BJAmber");
		case 50000: return TEXT("M_HavenRound_BJChipGold");
		case 100000: return TEXT("M_HavenRound_BJChipDark");
		default: return TEXT("M_HavenRound_BJChipIvory");
		}
	}
}

AHavenBlackjackTableActor::AHavenBlackjackTableActor()
{
	StationKind = EHavenStationKind::CasinoTable;
	DisplayName = FText::FromString(TEXT("Blackjack"));
	PromptAction = FText::FromString(TEXT("Play"));
	TableText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("TableText"));
	TableText->SetupAttachment(Mesh);
	TableText->SetRelativeLocation(FVector(0.f, 0.f, 70.f));
	TableText->SetHorizontalAlignment(EHTA_Center);
	TableText->SetWorldSize(12.f);
	TableText->SetTextRenderColor(FColor::White);
	TableText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AHavenBlackjackTableActor::BeginPlay()
{
	Super::BeginPlay();
	UStaticMesh* Real = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/HavenRound/Meshes/SM_HavenRound_BlackjackAuto.SM_HavenRound_BlackjackAuto"));
	if (Real)
	{
		Mesh->SetStaticMesh(Real);
		Mesh->SetRelativeScale3D(FVector::OneVector);
		for (int32 i = 0; i < Real->GetStaticMaterials().Num(); ++i)
		{
			Mesh->SetMaterial(i, Real->GetMaterial(i));
		}
	}
	TableText->SetText(FText::GetEmpty());
	TableText->SetVisibility(false);
	TableText->SetHiddenInGame(true);

	PromptWidget->SetRelativeLocation(FVector(0.f, 115.f, 125.f));
	BuildTable();
	if (HasAuthority())
	{
		std::random_device Device;
		const FGuid Guid = FGuid::NewGuid();
		std::seed_seq Seed{ Device(), Device(), Device(), Device(), Guid.A, Guid.B, Guid.C, Guid.D };
		ShoeRng.seed(Seed);
		ShuffleShoe();
	}
	StatusLine = TEXT("Select chips, then click a bet on the felt.");
	RefreshFelt();
}

UStaticMeshComponent* AHavenBlackjackTableActor::MakeVisual(const TCHAR* Shape, const FVector& Location, const FVector& Size, const TCHAR* Material)
{
	UStaticMeshComponent* Visual = NewObject<UStaticMeshComponent>(this);
	Visual->SetupAttachment(Mesh);
	Visual->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Shape, Shape)));
	Visual->SetRelativeLocation(Location);
	Visual->SetRelativeScale3D(Size / 100.f);
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Visual->SetCastShadow(false);
	const FString Path = FString::Printf(TEXT("/Game/Art/HavenRound/Materials/%s.%s"), Material, Material);
	if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, *Path))
	{
		Visual->SetMaterial(0, Mat);
	}
	Visual->RegisterComponent();
	return Visual;
}

UTextRenderComponent* AHavenBlackjackTableActor::MakeTableLabel(const FVector& Location, float Size, const FString& Value)
{
	UTextRenderComponent* Label = NewObject<UTextRenderComponent>(this);
	Label->SetupAttachment(Mesh);
	Label->SetRelativeLocation(Location);
	Label->SetRelativeRotation(BJFlatRotation());
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetVerticalAlignment(EVRTA_TextCenter);
	Label->SetWorldSize(Size);
	Label->SetTextRenderColor(FColor::White);
	Label->SetText(FText::FromString(Value));
	Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Label->SetCastShadow(false);
	Label->RegisterComponent();
	return Label;
}

void AHavenBlackjackTableActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AHavenBlackjackTableActor, Phase);
	DOREPLIFETIME(AHavenBlackjackTableActor, bShuffling);
	DOREPLIFETIME(AHavenBlackjackTableActor, StatusLine);
	DOREPLIFETIME(AHavenBlackjackTableActor, MainBet);
	DOREPLIFETIME(AHavenBlackjackTableActor, PlayerValue);
	DOREPLIFETIME(AHavenBlackjackTableActor, DealerShown);
}

void AHavenBlackjackTableActor::BuildTable()
{
	if (ClickTargets.Num() > 0)
	{
		return;
	}
	auto Target = [this](FName Id, const FVector& Location, const FVector& Extent)
	{
		UBoxComponent* Box = HavenEnsureClickBox(this, Mesh, Id, Location, Extent);
		Box->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Box->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		Box->SetHiddenInGame(true);
		ClickTargets.Add(Id, Box);
		return Box;
	};

	// Center seat: one main circle, one side-bet box, and one insurance zone.
	Target(TEXT("BetCircle_0_main"), FVector(-17.7f, 108.8f, BJFeltZ + 2.f), FVector(12.f, 12.f, 3.f));
	const TArray<FHavenSideBetDef> Sides = FHavenCasinoConfig::EnabledSideBets(false);
	SideIds.Reset();
	const TArray<FName> Printed = {
		TEXT("perfectPairs"), TEXT("twentyOnePlusThree"), TEXT("luckyLadies"), TEXT("busterBlackjack"),
		TEXT("royalMatch"), TEXT("matchTheDealer"), TEXT("luckyLucky"), TEXT("hot3")
	};
	for (int32 i = 0; i < Sides.Num(); ++i)
	{
		SideIds.Add(Sides[i].Id);
		const int32 Slot = Printed.IndexOfByKey(Sides[i].Id);
		if (Slot == INDEX_NONE) continue;
		const FName Id(*FString::Printf(TEXT("BetCircle_0_%s"), *Sides[i].Id.ToString()));
		{
			FVector2D Offset, Half;
			BJSideLayout(Sides, Sides[i].Id, Offset, Half);
			Target(Id, FVector(Offset.X, Offset.Y, BJFeltZ + 1.f), FVector(Half.X, Half.Y, 3.f));
		}
	}
	Target(TEXT("Insurance_3"), FVector(0.f, -7.44f, BJFeltZ + 2.f), FVector(23.f, 8.f, 3.f));

	const TCHAR* Buttons[] = { TEXT("Btn_Hit"), TEXT("Btn_Stand"), TEXT("Btn_Double"), TEXT("Btn_Split"), TEXT("Btn_Insurance") };
	const TCHAR* Labels[] = { TEXT("HIT"), TEXT("STAND"), TEXT("DOUBLE"), TEXT("SPLIT"), TEXT("INSURANCE") };
	struct FTile { FVector Location; float Yaw; };
	static const FTile Tiles[] = {
{ FVector(-221.469, -11.554, 79.35f), 426.109 },
{ FVector(-216.351, -0.624, 79.35f), 423.633 },
{ FVector(-210.762, 10.081, 79.35f), 421.137 },
{ FVector(-204.706, 20.536, 79.35f), 418.619 },
{ FVector(-198.196, 30.719, 79.35f), 416.084 },
{ FVector(-141.694, 93.509, 79.35f), 36.584 },
{ FVector(-131.855, 100.454, 79.35f), 33.800 },
{ FVector(-121.689, 106.910, 79.35f), 30.986 },
{ FVector(-111.218, 112.854, 79.35f), 28.141 },
{ FVector(-100.466, 118.267, 79.35f), 25.268 },
{ FVector(-23.955, 141.082, 79.35f), 6.066 },
{ FVector(-11.994, 142.034, 79.35f), 3.035 },
{ FVector(-0.000, 142.352, 79.35f), 0.000 },
{ FVector(11.994, 142.034, 79.35f), -3.035 },
{ FVector(23.955, 141.082, 79.35f), -6.066 },
{ FVector(100.466, 118.267, 79.35f), -25.268 },
{ FVector(111.218, 112.854, 79.35f), -28.141 },
{ FVector(121.689, 106.910, 79.35f), -30.986 },
{ FVector(131.855, 100.454, 79.35f), -33.800 },
{ FVector(141.694, 93.509, 79.35f), -36.584 },
{ FVector(198.196, 30.719, 79.35f), -56.084 },
{ FVector(204.706, 20.536, 79.35f), -58.619 },
{ FVector(210.762, 10.081, 79.35f), -61.137 },
{ FVector(216.351, -0.624, 79.35f), -63.633 },
{ FVector(221.469, -11.554, 79.35f), -66.109 }};
	ControlLitMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/HavenRound/Materials/M_HavenRound_BJControlLit.M_HavenRound_BJControlLit"));
	ControlDimMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/HavenRound/Materials/M_HavenRound_BJControlDim.M_HavenRound_BJControlDim"));
	for (int32 i = 0; i < UE_ARRAY_COUNT(Tiles); ++i)
	{
		const int32 j = i % 5;
		const int32 Group = i / 5;
		const FVector GroupCenter = (Tiles[Group * 5].Location + Tiles[Group * 5 + 4].Location) * 0.5f;
		FVector Loc = Tiles[i].Location;
		Loc.X *= 1.08f;
		Loc.Y *= 1.08f;
		const FRotator Rot(0.f, Tiles[i].Yaw, 0.f);
		UStaticMeshComponent* Pocket = MakeVisual(TEXT("Cube"), Loc + FVector(0, 0, -.18f), FVector(23.2f, 13.6f, .22f), TEXT("M_HavenRound_BJEspresso"));
		Pocket->SetRelativeRotation(Rot);
		Pocket->SetVisibility(false);
		Pocket->SetHiddenInGame(true);
		UStaticMeshComponent* Bezel = MakeVisual(TEXT("Cube"), Loc + FVector(0, 0, .02f), FVector(22.2f, 12.6f, .32f), TEXT("M_HavenRound_BJGold"));
		Bezel->SetRelativeRotation(Rot);
		Bezel->SetVisibility(false);
		Bezel->SetHiddenInGame(true);
		UStaticMeshComponent* Face = MakeVisual(TEXT("Cube"), Loc + FVector(0, 0, .28f), FVector(19.4f, 10.0f, .42f), TEXT("M_HavenRound_BJControlDim"));
		Face->SetRelativeRotation(Rot);
		Face->SetVisibility(false);
		Face->SetHiddenInGame(true);
		Face->ComponentTags.Add(FName(*FString::Printf(TEXT("BJCap_%s"), Buttons[j])));
		UTextRenderComponent* Label = MakeTableLabel(Loc + FVector(0, 0, .58f), j == 4 ? 3.2f : (j == 2 ? 3.8f : 4.4f), Labels[j]);
		Label->ComponentTags.Add(FName(*FString::Printf(TEXT("BJCapLabel_%s"), Buttons[j])));
		Label->SetRelativeRotation(FRotationMatrix::MakeFromXZ(FVector::UpVector, Rot.RotateVector(FVector(0, -1, 0))).Rotator());
		Label->SetTextRenderColor(FColor(30, 20, 12));
		Label->SetVisibility(false);
		Label->SetHiddenInGame(true);
		ControlVisuals.Add(Face);
		ControlLabels.Add(Label);
		ControlActions.Add(Buttons[j]);
		ControlStates.Add(-1);
		if (i / 5 == 2)
		{
			UBoxComponent* Box = Target(Buttons[j], Loc + FVector(0, 0, .7f), FVector(8.2f, 4.8f, 1.5f));
			Box->SetRelativeRotation(Rot);
		}
		else
		{
			const FName Extra(*FString::Printf(TEXT("Seat%d_%s"), i / 5 + 1, Buttons[j]));
			UBoxComponent* Box = Target(Extra, Loc + FVector(0, 0, .7f), FVector(8.2f, 4.8f, 1.5f));
			Box->SetRelativeRotation(Rot);
			ExtraControls.Add(Box, Buttons[j]);
		}
	}

	TimerText = MakeTableLabel(FVector(0.f, -88.f, BJFeltZ + 1.f), 6.f, FString());
	TimerText->SetRelativeLocation(FVector(-5.f, -34.f, BJFeltZ + 1.f));
	TimerText->SetVisibility(false);

	const TArray<int32>& Denoms = FHavenCasinoConfig::BetDenominationsForGame(ESkyburnProtocolCasinoGame::Blackjack);
	for (int32 i = 0; i < Denoms.Num(); ++i)
	{
		const FName StackId(*FString::Printf(TEXT("ChipStack_%d"), Denoms[i]));
		// Dealer rack: earlier working version, colored chips lined up in rows.
		const float ChannelY = -155.0f + i * 4.4f;
		const float Radius = HavenChipVisuals::DisplayDiameter(Denoms[i]) * 0.5f;
		const FVector Loc(-52.f, ChannelY, 82.8f + Radius);
		UStaticMeshComponent* Stack = NewObject<UStaticMeshComponent>(this, StackId);
		Stack->SetupAttachment(Mesh);
		Stack->RegisterComponent();
		HavenChipVisuals::Apply(Stack, Denoms[i]);
		Stack->SetRelativeLocation(Loc);
		Stack->SetRelativeScale3D(HavenChipVisuals::DisplayScale(Denoms[i]));
		Stack->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Stack->SetCastShadow(false);
		ChipStacks.Add(Stack);
		for (int32 Layer = 1; Layer < 8; ++Layer)
		{
			UStaticMeshComponent* Chip = NewObject<UStaticMeshComponent>(this);
			Chip->SetupAttachment(Mesh);
			Chip->RegisterComponent();
			HavenChipVisuals::Apply(Chip, Denoms[i]);
			Chip->SetRelativeLocation(Loc + FVector(Layer * (HavenChipVisuals::DisplayDiameter(Denoms[i]) + 0.35f), 0.f, 0.f));
			Chip->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));
			Chip->SetRelativeScale3D(HavenChipVisuals::DisplayScale(Denoms[i]));
			Chip->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Chip->SetCastShadow(false);
			HouseChipLayers.Add(Chip);
		}
		Stack->SetRelativeRotation(FRotator(0.f, 0.f, 90.f));
		MakeTableLabel(FVector(58.f, ChannelY, 83.4f), 2.6f, FString::Printf(TEXT("%dK"), Denoms[i] / 1000));
	}
	for (int32 i = 1; i < ChipStacks.Num(); ++i)
	{
		const float Y1 = ChipStacks[i - 1]->GetRelativeLocation().Y;
		const float Y2 = ChipStacks[i]->GetRelativeLocation().Y;
		MakeVisual(TEXT("Cube"), FVector(0.f, (Y1 + Y2) * .5f, 82.6f), FVector(118.f, .45f, .7f), TEXT("M_HavenRound_BJGold"));
	}

		// Blank cream panel beside the dealer tray becomes the table limits sign.
	{
		UStaticMeshComponent* LimitsSign = MakeVisual(TEXT("Plane"), FVector(98.3f, -150.6f, 94.0f), FVector(52.f, 16.f, 1.f), TEXT("M_BJ_LimitsSign"));
		LimitsSign->SetRelativeRotation(FRotator(0.f, 0.f, 65.f));
		LimitsSign->ComponentTags.Add(TEXT("LimitsSign"));
	}
SelectedChipGlow = MakeVisual(TEXT("Cylinder"), FVector(0, 0, 82.7f), FVector(7.f, 7.f, .16f), TEXT("M_HavenRound_BJSelectionGlow"));
	SelectedChipGlow->SetVisibility(false);
	BuildSeatChipStacks();

	for (int32 i = 0; i < 5; ++i)
	{
		UTextRenderComponent* Total = MakeTableLabel(FVector::ZeroVector, 5.f, FString());
		Total->SetTextRenderColor(FColor(255, 241, 211));
		Total->SetVisibility(false);
		HandTotals.Add(Total);
	}
	if (TimerText) TimerText->SetVisibility(false);
	TimerWidget = NewObject<UWidgetComponent>(this);
	TimerWidget->SetupAttachment(Mesh);
	TimerWidget->SetRelativeLocation(FVector(0.f, -34.f, BJFeltZ + 2.f));
	TimerWidget->SetWidgetSpace(EWidgetSpace::Screen);
	TimerWidget->SetDrawAtDesiredSize(true);
	TimerWidget->SetWidgetClass(UHavenContextPromptWidget::StaticClass());
	TimerWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TimerWidget->RegisterComponent();
	TimerWidget->InitWidget();
	TimerWidget->SetVisibility(false);

	for (int32 i = 0; i < 10; ++i)
	{
		FVector Loc(-17.7f, 108.8f, BJFeltZ);
		if (i >= 1 && i <= 8)
		{
			const int32 Slot = i - 1;
			{
				FVector2D Offset, Half;
				if (BJSideLayout(FHavenCasinoConfig::EnabledSideBets(false), Printed[Slot], Offset, Half))
				{
					Loc = FVector(Offset.X, Offset.Y, BJFeltZ);
				}
			}
		}
		else if (i == 9) Loc = FVector(0.f, -7.44f, BJFeltZ);
		UStaticMeshComponent* Bet = MakeVisual(TEXT("Cylinder"), Loc + FVector(0, 0, 1.5f), FVector(8.f, 8.f, 3.f), TEXT("M_HavenRound_BJChipGold"));
		Bet->SetVisibility(false);
		Bet->SetHiddenInGame(true);
		BetVisuals.Add(Bet);
	}
}

FName AHavenBlackjackTableActor::FindHitId(const UPrimitiveComponent* HitComp) const
{
	if (!HitComp)
	{
		return NAME_None;
	}
	for (const TPair<FName, TObjectPtr<UPrimitiveComponent>>& Pair : ClickTargets)
	{
		if (Pair.Value == HitComp)
		{
			return Pair.Key;
		}
	}
	for (const auto& Pair : ExtraControls)
	{
		if (Pair.Key == HitComp) return Pair.Value;
	}
	return NAME_None;
}

void AHavenBlackjackTableActor::HandleInteract(APawn* InstigatorPawn)
{
	if (APlayerController* PC = InstigatorPawn ? Cast<APlayerController>(InstigatorPawn->GetController()) : nullptr)
	{
		if (UHavenPlayerComponent* Haven = UHavenPlayerComponent::FindOrAdd(PC))
		{
			Haven->EngageCasino(this);
		}
	}
}

void AHavenBlackjackTableActor::Sit(APawn* Pawn)
{
	if (!HasAuthority() || !Pawn)
	{
		return;
	}
	if (Occupant.IsValid() && Occupant.Get() != Pawn && Phase != EHavenBlackjackPhase::Betting)
	{
		return;
	}
	Occupant = Pawn;
}

bool AHavenBlackjackTableActor::IsOccupiedBy(const APawn* Pawn) const
{
	return Pawn && Occupant.Get() == Pawn;
}

UHavenWalletComponent* AHavenBlackjackTableActor::WalletOf(APawn* Pawn) const
{
	return UHavenWalletComponent::FindOrAdd(Pawn ? Pawn->GetPlayerState<ASkyburnProtocolPlayerState>() : nullptr);
}

int32 AHavenBlackjackTableActor::HandValue(const TArray<int32>& Ranks) const
{
	return HavenBlackjackRules::BestTotal(Ranks);
}

void AHavenBlackjackTableActor::Leave(APawn* Pawn)
{
	if (!HasAuthority() || !Pawn)
	{
		return;
	}
	if (Occupant.IsValid() && Occupant.Get() != Pawn)
	{
		return;
	}
	if (Phase == EHavenBlackjackPhase::Betting)
	{
		if (UHavenWalletComponent* Wallet = WalletOf(Pawn))
		{
			if (MainBet > 0) Wallet->RefundWager(MainBet);
			for (const int32 Stake : SideStakes)
			{
				if (Stake > 0) Wallet->RefundWager(Stake);
			}
		}
		MainBet = 0;
		MainBetChipHistory.Reset();
		SideBetChipHistory.Reset();
		SideStakes.Init(0, SideIds.Num());
		DealCountdown = -1.f;
		ClosedDisplayRemaining = 0.f;
		StatusLine = TEXT("Select chips, then click a bet on the felt.");
		RefreshFelt();
		Occupant.Reset();
		return;
	}
	if (Phase == EHavenBlackjackPhase::Insurance || Phase == EHavenBlackjackPhase::Playing)
	{
		AutoStandAndResolve(Pawn);
	}
	Occupant.Reset();
}

void AHavenBlackjackTableActor::AutoStandAndResolve(APawn* Pawn)
{
	UHavenWalletComponent* Wallet = WalletOf(Pawn);
	bInsuranceOpen = false;
	for (FHavenTableHand& Hand : Hands)
	{
		Hand.bDone = true;
	}
	ResolveDealer(Wallet);
}


namespace
{
	struct FCasinoPress
	{
		TWeakObjectPtr<USceneComponent> Comp;
		FVector Rest = FVector::ZeroVector;
		float Remaining = 0.f;
	};
	TArray<FCasinoPress> GCasinoPresses;
}

namespace
{
	struct FDealFlight
	{
		TWeakObjectPtr<UStaticMeshComponent> Comp;
		FVector Target = FVector::ZeroVector;
		FRotator TargetRot = FRotator::ZeroRotator;
		float Age = 0.f;
		bool bStayDown = false;
	};
	TMap<TWeakObjectPtr<UStaticMeshComponent>, FDealFlight> GDealFlights;
	TMap<TWeakObjectPtr<AActor>, int32> GDealSeen;
}
static void BeginCasinoButtonPress(AActor* Table, FName HitId)
{
	if (!Table || !HitId.ToString().StartsWith(TEXT("Btn_"))) return;
	const FName CapTag(*FString::Printf(TEXT("BJCap_%s"), *HitId.ToString()));
	const FName LabelTag(*FString::Printf(TEXT("BJCapLabel_%s"), *HitId.ToString()));
	TArray<UActorComponent*> Comps;
	Table->GetComponents(Comps);
	for (UActorComponent* C : Comps)
	{
		USceneComponent* Scene = Cast<USceneComponent>(C);
		if (!Scene) continue;
		if (!Scene->ComponentHasTag(CapTag) && !Scene->ComponentHasTag(LabelTag)) continue;
		FCasinoPress Press;
		Press.Comp = Scene;
		Press.Rest = Scene->GetRelativeLocation();
		Press.Remaining = 0.16f;
		Scene->SetRelativeLocation(Press.Rest - FVector(0.f, 0.f, 0.22f));
		GCasinoPresses.Add(Press);
	}
}

static void TickCasinoButtonPress(float DeltaSeconds)
{
	for (int32 i = GCasinoPresses.Num() - 1; i >= 0; --i)
	{
		FCasinoPress& Press = GCasinoPresses[i];
		Press.Remaining -= DeltaSeconds;
		if (Press.Remaining <= 0.f)
		{
			if (USceneComponent* Scene = Press.Comp.Get())
			{
				Scene->SetRelativeLocation(Press.Rest);
			}
			GCasinoPresses.RemoveAt(i);
		}
	}
}

bool AHavenBlackjackTableActor::HandleWorldClick(APawn* Pawn, FName HitId, int32 SelectedChip, bool bRemove)
{
	if (!HasAuthority() || !Pawn || HitId.IsNone())
	{
		return false;
	}
	if (bShuffling || bShufflePending)
	{
		return false;
	}
	BeginCasinoButtonPress(this, HitId);
	Sit(Pawn);
	if (Phase == EHavenBlackjackPhase::Resolved)
	{
		Phase = EHavenBlackjackPhase::Betting;
		StatusLine = TEXT("Place a main bet. The shoe deals.");
		PlayerValue = 0;
		DealerShown = 0;
	}
	if (Phase == EHavenBlackjackPhase::Betting && ClosedDisplayRemaining > 0.f)
	{
		return false;
	}
	if (HitId == TEXT("Insurance_3"))
	{
		return HandleWorldClick(Pawn, TEXT("Btn_Insurance"), SelectedChip, bRemove);
	}
	const FString Id = HitId.ToString();
	if (Id.StartsWith(TEXT("ChipStack_")))
	{
		return true;
	}

	UHavenWalletComponent* Wallet = WalletOf(Pawn);
	if (!Wallet)
	{
		StatusLine = TEXT("No wallet.");
		return false;
	}

	if (Phase == EHavenBlackjackPhase::Betting && Id.StartsWith(TEXT("BetCircle_0_")))
	{
		const FString BetId = Id.Mid(12);
		FText Error;
		if (BetId == TEXT("main"))
		{
			if (bRemove)
			{
				if (MainBet <= 0)
				{
					return false;
				}
				const int32 Refund = MainBetChipHistory.Num() > 0 ? MainBetChipHistory.Pop() : FMath::Min(SelectedChip > 0 ? SelectedChip : MainBet, MainBet);
				Wallet->RefundWager(Refund);
				MainBet -= Refund;
				if (!HasAnyBet()) DealCountdown = -1.f;
			}
			else if (Wallet->TryWager(SelectedChip, Error, ESkyburnProtocolCasinoGame::Blackjack, MainBet))
			{
				MainBet += SelectedChip;
				MainBetChipHistory.Add(SelectedChip);
				if (DealCountdown < 0.f) DealCountdown = 10.f;
			}
			else
			{
				StatusLine = Error.ToString();
			}
		}
		else
		{
			const FHavenSideBetDef* SideDefinition = FHavenCasinoConfig::FindSideBet(FName(*BetId));
			if (!bRemove && (!SideDefinition || !SideDefinition->bEnabled))
			{
				return false;
			}
			const int32 Index = SideIds.IndexOfByKey(FName(*BetId));
			if (!SideStakes.IsValidIndex(Index))
			{
				return false;
			}
			if (bRemove)
			{
				if (SideStakes[Index] <= 0)
				{
					return false;
				}
				if (SideBetChipHistory.Num() < SideIds.Num()) SideBetChipHistory.SetNum(SideIds.Num());
				const int32 Refund = SideBetChipHistory[Index].Num() > 0 ? SideBetChipHistory[Index].Pop() : FMath::Min(SelectedChip > 0 ? SelectedChip : SideStakes[Index], SideStakes[Index]);
				Wallet->RefundWager(Refund);
				SideStakes[Index] -= Refund;
					if (!HasAnyBet()) DealCountdown = -1.f;
			}
			else if (Wallet->TrySideBet(SelectedChip, Error, SideStakes[Index]))
			{
				SideStakes[Index] += SelectedChip;
				if (SideBetChipHistory.Num() < SideIds.Num()) SideBetChipHistory.SetNum(SideIds.Num());
				SideBetChipHistory[Index].Add(SelectedChip);
					if (DealCountdown < 0.f) DealCountdown = 10.f;
			}
			else
			{
				StatusLine = Error.ToString();
			}
		}
		RefreshFelt();
		return true;
	}

	if (Phase == EHavenBlackjackPhase::Insurance && HitId == TEXT("Btn_Stand"))
	{
		bInsuranceOpen = false;
		if (HandValue(PlayerRanks) == 21)
		{
			Hands[0].bDone = true;
			ResolveDealer(Wallet);
			return true;
		}
		Phase = EHavenBlackjackPhase::Playing;
		StatusLine = TEXT("Hit, stand, double, or split.");
		RefreshFelt();
		return true;
	}

	if (HitId == TEXT("Btn_Insurance") && Phase == EHavenBlackjackPhase::Insurance)
	{
		FText Error;
		const int32 Half = FMath::Max(1000, (MainBet / 2 / 1000) * 1000);
		if (Half > 0 && Wallet->TrySideBet(FMath::Min(Half, FHavenCasinoConfig::BlackjackSideBets().MaxBet), Error, 0))
		{
			InsuranceStake = FMath::Min(Half, FHavenCasinoConfig::BlackjackSideBets().MaxBet);
		}
		bInsuranceOpen = false;
		const FHavenCard Up{ DealerRanks[0], DealerSuits[0] };
		const FHavenCard Hole{ DealerRanks[1], DealerSuits[1] };
		if (InsuranceStake > 0 && HavenBlackjackRules::IsBlackjack(Up, Hole))
		{
			const int32 Credit = HavenBlackjackRules::CreditFromOdds(InsuranceStake, FHavenCasinoConfig::SideBetOdds(TEXT("insurance"), TEXT("dealerBlackjack")));
			Wallet->CreditWin(Credit);
			ResolveDealer(Wallet);
			return true;
		}
		if (HandValue(PlayerRanks) == 21)
		{
			Hands[0].bDone = true;
			ResolveDealer(Wallet);
			return true;
		}
		Phase = EHavenBlackjackPhase::Playing;
		StatusLine = TEXT("Hit, stand, double, or split.");
		RefreshFelt();
		return true;
	}

	if (Phase != EHavenBlackjackPhase::Playing || !Hands.IsValidIndex(ActiveHandIndex))
	{
		return false;
	}

	FHavenTableHand& Hand = Hands[ActiveHandIndex];
	if (HitId == TEXT("Btn_Hit") && CanHit())
	{
		const FHavenCard Card = DrawShoeCard();
		Hand.Ranks.Add(Card.Rank);
		Hand.Suits.Add(Card.Suit);
		PlayerRanks = Hand.Ranks;
		if (HandValue(Hand.Ranks) >= 21)
		{
			Hand.bDone = true;
		}
	}
	else if (HitId == TEXT("Btn_Stand"))
	{
		Hand.bDone = true;
	}
	else if (HitId == TEXT("Btn_Double") && CanDouble())
	{
		FText Error;
		if (!Wallet->TryHandWager(Hand.Bet, Error, Hand.Bet * 2))
		{
			StatusLine = Error.ToString();
			RefreshFelt();
			return false;
		}
		Hand.Bet *= 2;
		MainBet = Hand.Bet;
		Hand.bDoubled = true;
		const FHavenCard Card = DrawShoeCard();
		Hand.Ranks.Add(Card.Rank);
		Hand.Suits.Add(Card.Suit);
		Hand.bDone = true;
		PlayerRanks = Hand.Ranks;
	}
	else if (HitId == TEXT("Btn_Split") && CanSplit())
	{
		FText Error;
		if (!Wallet->TryHandWager(Hand.Bet, Error, Hand.Bet))
		{
			StatusLine = Error.ToString();
			RefreshFelt();
			return false;
		}
		FHavenTableHand NewHand;
		NewHand.Ranks = { Hand.Ranks[1] };
		NewHand.Suits = { Hand.Suits.IsValidIndex(1) ? Hand.Suits[1] : 0 };
		NewHand.Bet = Hand.Bet;
		NewHand.bFromSplit = true;
		Hand.Ranks.SetNum(1);
		Hand.Suits.SetNum(1);
		Hand.bFromSplit = true;
		const FHavenCard A = DrawShoeCard();
		const FHavenCard B = DrawShoeCard();
		Hand.Ranks.Add(A.Rank);
		Hand.Suits.Add(A.Suit);
		NewHand.Ranks.Add(B.Rank);
		NewHand.Suits.Add(B.Suit);
		if (Hand.Ranks[0] == 1 && !FHavenCasinoConfig::Get().bHitSplitAces)
		{
			Hand.bDone = true;
			NewHand.bDone = true;
		}
		Hands.Insert(NewHand, ActiveHandIndex + 1);
		PlayerRanks = Hand.Ranks;
	}
	else
	{
		return false;
	}

	bool bAnyOpen = false;
	for (int32 i = 0; i < Hands.Num(); ++i)
	{
		if (!Hands[i].bDone)
		{
			ActiveHandIndex = i;
			PlayerRanks = Hands[i].Ranks;
			bAnyOpen = true;
			break;
		}
	}
	if (!bAnyOpen)
	{
		ResolveDealer(Wallet);
	}
	else
	{
		StatusLine = FString::Printf(TEXT("Hand %d  value %d"), ActiveHandIndex + 1, HandValue(PlayerRanks));
		RefreshFelt();
	}
	return true;
}

bool AHavenBlackjackTableActor::CanHit() const
{
	if (!Hands.IsValidIndex(ActiveHandIndex))
	{
		return false;
	}
	const FHavenTableHand& Hand = Hands[ActiveHandIndex];
	if (Hand.bDone || Hand.bDoubled)
	{
		return false;
	}
	if (Hand.bFromSplit && Hand.Ranks.Num() > 0 && Hand.Ranks[0] == 1 && !FHavenCasinoConfig::Get().bHitSplitAces)
	{
		return false;
	}
	return HandValue(Hand.Ranks) < 21;
}

bool AHavenBlackjackTableActor::CanDouble() const
{
	if (!Hands.IsValidIndex(ActiveHandIndex))
	{
		return false;
	}
	const FHavenTableHand& Hand = Hands[ActiveHandIndex];
	if (Hand.bDone || Hand.Ranks.Num() != 2)
	{
		return false;
	}
	if (Hand.bFromSplit && !FHavenCasinoConfig::Get().bDoubleAfterSplit)
	{
		return false;
	}
	return true;
}

bool AHavenBlackjackTableActor::CanSplit() const
{
	if (!Hands.IsValidIndex(ActiveHandIndex) || Hands.Num() >= FHavenCasinoConfig::Get().MaxSplitHands)
	{
		return false;
	}
	const FHavenTableHand& Hand = Hands[ActiveHandIndex];
	if (Hand.bDone || Hand.Ranks.Num() != 2 || !HavenBlackjackRules::CanSplitRanks(Hand.Ranks[0], Hand.Ranks[1]))
	{
		return false;
	}
	if (Hand.Ranks[0] == 1 && Hand.bFromSplit && !FHavenCasinoConfig::Get().bResplitAces)
	{
		return false;
	}
	return true;
}

bool AHavenBlackjackTableActor::HasAnyBet() const
{
	if (MainBet > 0) return true;
	for (const int32 Stake : SideStakes)
	{
		if (Stake > 0) return true;
	}
	return false;
}

bool AHavenBlackjackTableActor::IsControlEnabled(FName Id) const
{
	if (Id == TEXT("Btn_Hit")) return Phase == EHavenBlackjackPhase::Playing && CanHit();
	if (Id == TEXT("Btn_Stand"))
	{
		return Phase == EHavenBlackjackPhase::Insurance || (Phase == EHavenBlackjackPhase::Playing && Hands.IsValidIndex(ActiveHandIndex) && !Hands[ActiveHandIndex].bDone);
	}
	if (Id == TEXT("Btn_Double")) return Phase == EHavenBlackjackPhase::Playing && CanDouble();
	if (Id == TEXT("Btn_Split")) return Phase == EHavenBlackjackPhase::Playing && CanSplit();
	if (Id == TEXT("Btn_Insurance"))
	{
		return Phase == EHavenBlackjackPhase::Insurance && bInsuranceOpen && DealerRanks.Num() > 0 && DealerRanks[0] == 1;
	}
	return true;
}

void AHavenBlackjackTableActor::ShuffleShoe()
{
	if (!HasAuthority()) return;
	const int32 Decks = FMath::Clamp(FHavenCasinoConfig::Get().BlackjackDecks, 1, 8);
	ShoeCards.Reset(Decks * 52);
	for (int32 Deck = 0; Deck < Decks; ++Deck)
	{
		for (int32 Suit = 0; Suit < 4; ++Suit)
		{
			for (int32 Rank = 1; Rank <= 13; ++Rank)
			{
				FHavenCard Card;
				Card.Rank = Rank;
				Card.Suit = Suit;
				ShoeCards.Add(Card);
			}
		}
	}
	for (int32 i = ShoeCards.Num() - 1; i > 0; --i)
	{
		std::uniform_int_distribution<int32> Distribution(0, i);
		ShoeCards.Swap(i, Distribution(ShoeRng));
	}
	ShoeIndex = 0;
	{
		std::uniform_real_distribution<float> CutDist(0.70f, 0.80f);
		const float Penetration = CutDist(ShoeRng);
		ShoeCutIndex = FMath::Clamp(FMath::FloorToInt(ShoeCards.Num() * Penetration), 1, ShoeCards.Num() - 1);
	}
	bCutCardReached = false;
	UE_LOG(LogTemp, Log, TEXT("%s shuffled %d cards; cut card at %d"), *GetName(), ShoeCards.Num(), ShoeCutIndex);
}

FHavenCard AHavenBlackjackTableActor::DrawShoeCard()
{
	check(HasAuthority());
	if (ShoeIndex >= ShoeCards.Num())
	{
		ShuffleShoe();
	}
	if (ActiveDevHand >= 0 && ActiveDevHand < 6 && HavenBlackjackDev::Enabled(GetWorld()))
	{
		// Initial deal order: player, player, dealer up, dealer hole.
		static const int32 Opening[6][4] = {
			{ 8, 8, 6, 10 },
			{ 1, 13, 9, 8 },
			{ 10, 7, 1, 13 },
			{ 10, 8, 1, 6 },
			{ 6, 5, 9, 7 },
			{ 10, 6, 10, 8 }
		};
		int32 Wanted = 2;
		if (DevDrawCount < 4)
		{
			Wanted = Opening[ActiveDevHand][DevDrawCount];
		}
		else if (bDevDealerDraw)
		{
			switch (ActiveDevHand)
			{
			case 0: Wanted = 4; break;
			case 3: Wanted = 3; break;
			case 4: Wanted = 10; break;
			default: Wanted = 10; break;
			}
		}
		else
		{
			switch (ActiveDevHand)
			{
			case 0:
				// Split cards stay 8s until four hands exist, so the pair can be split three times.
				if (Hands.Num() > 1 && Hands.Num() < 4) Wanted = 8;
				else if (DevDrawCount == 4 && Hands.IsValidIndex(0) && Hands[0].bFromSplit) Wanted = 8;
				else if (DevDrawCount == 5 && Hands.IsValidIndex(0) && Hands[0].bFromSplit) Wanted = 8;
				else Wanted = 2;
				break;
			case 3: Wanted = 3; break;
			case 4: Wanted = DevDrawCount == 4 ? 10 : 1; break;
			case 5: Wanted = 10; break;
			default: Wanted = 2; break;
			}
		}
		++DevDrawCount;
		for (int32 i = ShoeIndex; i < ShoeCards.Num(); ++i)
		{
			if (ShoeCards[i].Rank == Wanted)
			{
				ShoeCards.Swap(ShoeIndex, i);
				break;
			}
		}
	}
	if (ShoeIndex >= ShoeCutIndex)
	{
		bCutCardReached = true;
	}
	return ShoeCards[ShoeIndex++];
}

void AHavenBlackjackTableActor::StartShuffleAnimation()
{
	if (!HasAuthority() || bShuffling) return;
	bShuffling = true;
	bShufflePending = false;
	ShuffleDuration = FMath::Max(.5f, FHavenCasinoConfig::Get().BlackjackShuffleSeconds);
	ShuffleRemaining = ShuffleDuration;
	ShuffleShoe();
	MulticastShuffle(ShuffleDuration);
}

void AHavenBlackjackTableActor::MulticastShuffle_Implementation(float Seconds)
{
	ShuffleDuration = Seconds;
	ShuffleRemaining = Seconds;
	if (GetNetMode() == NM_DedicatedServer) return;
	while (ShuffleCards.Num() < 8)
	{
		UStaticMeshComponent* Card = MakeVisual(TEXT("Cube"), FVector(-112.f, -116.f, 83.f), FVector(13.f, 19.f, .35f), TEXT("M_HavenRound_BJEspresso"));
		Card->SetVisibility(false);
		ShuffleCards.Add(Card);
	}
	for (UStaticMeshComponent* Card : ShuffleCards) Card->SetVisibility(true);
	if (USoundBase* Sound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Art/HavenRound/Audio/S_HavenBlackjack_Shuffle.S_HavenBlackjack_Shuffle")))
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorTransform().TransformPosition(FVector(-112.f, -143.f, 100.f)));
	}
}

void AHavenBlackjackTableActor::TickShuffle(float DeltaSeconds)
{
	if (HasAuthority() && bShufflePending)
	{
		ShuffleDelay -= DeltaSeconds;
		if (ShuffleDelay <= 0.f) StartShuffleAnimation();
	}
	if (ShuffleRemaining > 0.f)
	{
		ShuffleRemaining = FMath::Max(0.f, ShuffleRemaining - DeltaSeconds);
		const float Progress = 1.f - ShuffleRemaining / FMath::Max(.1f, ShuffleDuration);
		const float Spread = FMath::Sin(Progress * PI * 3.f);
		for (int32 i = 0; i < ShuffleCards.Num(); ++i)
		{
			const float Side = i % 2 == 0 ? -1.f : 1.f;
			const float Lift = (1.f - FMath::Abs(Spread)) * i * .45f;
			const FVector Location(-112.f + Side * FMath::Abs(Spread) * (17.f + i * .7f),
				-116.f - FMath::Sin(Progress * PI) * 12.f,
				80.f + i * .5f + FMath::Sin(Progress * PI) * 8.f + Lift * .1f);
			ShuffleCards[i]->SetRelativeLocation(Location);
			ShuffleCards[i]->SetRelativeRotation(FRotator(0.f, Side * Spread * 18.f, 0.f));
		}
		if (ShuffleRemaining <= 0.f)
		{
			for (UStaticMeshComponent* Card : ShuffleCards) Card->SetVisibility(false);
		}
	}
	if (HasAuthority() && bShuffling && ShuffleRemaining <= 0.f)
	{
		bShuffling = false;
		if (Phase == EHavenBlackjackPhase::Resolved)
		{
			Phase = EHavenBlackjackPhase::Betting;
			PlayerRanks.Reset(); DealerRanks.Reset();
			PlayerSuits.Reset(); DealerSuits.Reset();
			FinalHands.Reset();
			PlayerValue = 0; DealerShown = 0;
			StatusLine = TEXT("Select chips, then click a bet on the felt.");
		}
		// A new round starts its full betting timer when the first new bet is placed.
		DealCountdown = HasAnyBet() ? FHavenCasinoConfig::Get().BlackjackAutoDealSeconds : -1.f;
	}
}

void AHavenBlackjackTableActor::DealIfReady()
{
	if (!HasAuthority() || Phase != EHavenBlackjackPhase::Betting || !HasAnyBet() || !Occupant.IsValid())
	{
		return;
	}
	DealCountdown = -1.f;
	ActiveDevHand = -1;
	DevDrawCount = 0;
	bDevDealerDraw = false;
	if (HavenBlackjackDev::Enabled(GetWorld()) && DevNextHand < 6)
	{
		ActiveDevHand = DevNextHand++;
		UE_LOG(LogTemp, Log, TEXT("%s dealing development blackjack hand %d of 6"), *GetName(), DevNextHand);
	}
	else if (DevNextHand == 6)
	{
		DevNextHand = 7;
		UE_LOG(LogTemp, Log, TEXT("%s returned to normal random blackjack shoe"), *GetName());
	}
	const FHavenCard P1 = DrawShoeCard();
	const FHavenCard P2 = DrawShoeCard();
	const FHavenCard D1 = DrawShoeCard();
	const FHavenCard D2 = DrawShoeCard();
	PlayerRanks = { P1.Rank, P2.Rank };
	PlayerSuits = { P1.Suit, P2.Suit };
	DealerRanks = { D1.Rank, D2.Rank };
	DealerSuits = { D1.Suit, D2.Suit };
	Hands.Reset();
	FHavenTableHand First;
	First.Ranks = PlayerRanks;
	First.Suits = PlayerSuits;
	First.Bet = MainBet;
	Hands.Add(First);
	ActiveHandIndex = 0;
	FinalHands.Reset();
	PlayerValue = HandValue(PlayerRanks);
	DealerShown = D1.Rank == 1 ? 11 : FMath::Min(D1.Rank, 10);

	UHavenWalletComponent* Wallet = WalletOf(Occupant.Get());
	SettleSideBets(Wallet);

	const FHavenSideBetDef* Insurance = FHavenCasinoConfig::FindSideBet(TEXT("insurance"));
	if (Insurance && Insurance->bEnabled && D1.Rank == 1)
	{
		Phase = EHavenBlackjackPhase::Insurance;
		bInsuranceOpen = true;
		StatusLine = TEXT("Dealer shows Ace. Insurance or play on.");
		RefreshFelt();
		return;
	}
	if (PlayerValue == 21)
	{
		Hands[0].bDone = true;
		ResolveDealer(Wallet);
		return;
	}
	Phase = EHavenBlackjackPhase::Playing;
	StatusLine = FString::Printf(TEXT("You %d. Dealer shows %d."), PlayerValue, DealerShown);
	RefreshFelt();
}

void AHavenBlackjackTableActor::SettleSideBets(UHavenWalletComponent* Wallet)
{
	if (!Wallet || PlayerRanks.Num() < 2 || DealerRanks.Num() < 1)
	{
		return;
	}
	const FHavenCard P1{ PlayerRanks[0], PlayerSuits[0] };
	const FHavenCard P2{ PlayerRanks[1], PlayerSuits[1] };
	const FHavenCard Up{ DealerRanks[0], DealerSuits[0] };
	const FHavenCard Hole{ DealerRanks.IsValidIndex(1) ? DealerRanks[1] : 1, DealerSuits.IsValidIndex(1) ? DealerSuits[1] : 0 };
	const bool bDealerBJ = DealerRanks.Num() >= 2 && HavenBlackjackRules::IsBlackjack(Up, Hole);
	const TArray<FHavenSideBetDef> Bets = FHavenCasinoConfig::EnabledSideBets(false);

	auto Pay = [&](int32 Index, FName Outcome)
	{
		if (!SideStakes.IsValidIndex(Index) || SideStakes[Index] <= 0 || !Bets.IsValidIndex(Index) || Outcome.IsNone())
		{
			return;
		}
		const int32 Credit = HavenBlackjackRules::CreditFromOdds(SideStakes[Index], FHavenCasinoConfig::SideBetOdds(Bets[Index].Id, Outcome));
		if (Credit > 0)
		{
			Wallet->CreditWin(Credit);
		}
	};

	for (int32 i = 0; i < Bets.Num(); ++i)
	{
		const FName Id = Bets[i].Id;
		if (Id == TEXT("perfectPairs")) Pay(i, HavenBlackjackRules::PerfectPairsOutcome(P1, P2));
		else if (Id == TEXT("twentyOnePlusThree")) Pay(i, HavenBlackjackRules::TwentyOnePlusThreeOutcome(P1, P2, Up));
		else if (Id == TEXT("luckyLadies")) Pay(i, HavenBlackjackRules::LuckyLadiesOutcome(P1, P2, bDealerBJ));
		else if (Id == TEXT("royalMatch")) Pay(i, HavenBlackjackRules::RoyalMatchOutcome(P1, P2));
		else if (Id == TEXT("matchTheDealer"))
		{
			const float OddsA = HavenBlackjackRules::MatchTheDealerOdds(P1, Up);
			const float OddsB = HavenBlackjackRules::MatchTheDealerOdds(P2, Up);
			int32 Credit = 0;
			if (SideStakes.IsValidIndex(i))
			{
				if (OddsA > 0.f) Credit += HavenBlackjackRules::CreditFromOdds(SideStakes[i], OddsA);
				if (OddsB > 0.f) Credit += HavenBlackjackRules::CreditFromOdds(SideStakes[i], OddsB);
			}
			if (Credit > 0) Wallet->CreditWin(Credit);
		}
		else if (Id == TEXT("luckyLucky")) Pay(i, HavenBlackjackRules::LuckyLuckyOutcome(P1, P2, Up));
		else if (Id == TEXT("hot3")) Pay(i, HavenBlackjackRules::Hot3Outcome(P1, P2, Up));
	}
}

void AHavenBlackjackTableActor::ResolveDealer(UHavenWalletComponent* Wallet)
{
	bDevDealerDraw = true;
	while (HavenBlackjackRules::DealerShouldHit(DealerRanks))
	{
		const FHavenCard Hit = DrawShoeCard();
		DealerRanks.Add(Hit.Rank);
		DealerSuits.Add(Hit.Suit);
	}
	bDevDealerDraw = false;
	if (ActiveDevHand == 3 && HavenBlackjackDev::Enabled(GetWorld()))
	{
		UE_LOG(LogTemp, Log, TEXT("sp.BJ.TestDeck soft-17: dealer cards %d, total %d, stands on soft 17 (S17)"), DealerRanks.Num(), HandValue(DealerRanks));
	}
	const int32 DealerValue = HandValue(DealerRanks);
	FString Line = FString::Printf(TEXT("Dealer %d."), DealerValue);
	for (int32 i = 0; i < Hands.Num(); ++i)
	{
		const FHavenTableHand& Hand = Hands[i];
		const int32 Value = HandValue(Hand.Ranks);
		const bool bPlayerNatural = !Hand.bFromSplit && Value == 21 && Hand.Ranks.Num() == 2;
		const bool bDealerNatural = DealerRanks.Num() == 2 && DealerValue == 21;
		if (Value > 21)
		{
			Line += FString::Printf(TEXT(" Hand %d busts."), i + 1);
		}
		else if (bDealerNatural && !bPlayerNatural)
		{
			Line += FString::Printf(TEXT(" Hand %d loses."), i + 1);
		}
		else if (DealerValue > 21 || Value > DealerValue || (bPlayerNatural && !bDealerNatural))
		{
			const bool bNatural = !Hand.bFromSplit && Value == 21 && Hand.Ranks.Num() == 2;
			const int32 Credit = bNatural ? FMath::RoundToInt(Hand.Bet * 2.5f) : Hand.Bet * 2;
			if (Wallet) Wallet->CreditWin(Credit);
			Line += FString::Printf(TEXT(" Hand %d wins %d."), i + 1, Credit);
		}
		else if (Value == DealerValue)
		{
			if (Wallet) Wallet->CreditWin(Hand.Bet);
			Line += FString::Printf(TEXT(" Hand %d pushes."), i + 1);
		}
		else
		{
			Line += FString::Printf(TEXT(" Hand %d loses."), i + 1);
		}
	}
	const TArray<FHavenSideBetDef> Bets = FHavenCasinoConfig::EnabledSideBets(false);
	for (int32 i = 0; i < Bets.Num(); ++i)
	{
		if (Bets[i].Id == TEXT("busterBlackjack") && SideStakes.IsValidIndex(i) && SideStakes[i] > 0 && DealerValue > 21)
		{
			const int32 Credit = HavenBlackjackRules::CreditFromOdds(SideStakes[i], FHavenCasinoConfig::SideBetOdds(TEXT("busterBlackjack"), HavenBlackjackRules::BusterOutcome(DealerRanks.Num())));
			if (Credit > 0 && Wallet) Wallet->CreditWin(Credit);
		}
	}
	Phase = EHavenBlackjackPhase::Resolved;
	StatusLine = Line;
	PlayerValue = Hands.Num() > 0 ? HandValue(Hands[0].Ranks) : 0;
	DealerShown = DealerValue;
	FinalHands = Hands;
	if (bCutCardReached)
	{
		// Finish this hand, then reshuffle all decks immediately. No shuffle wait.
		bShufflePending = false;
		bShuffling = false;
		ShuffleRemaining = 0.f;
		ShuffleShoe();
		if (Phase == EHavenBlackjackPhase::Resolved)
		{
			Phase = EHavenBlackjackPhase::Betting;
		}
		StatusLine = TEXT("Fresh shoe. Place a main bet.");
	}
	MainBet = 0;
		MainBetChipHistory.Reset();
		SideBetChipHistory.Reset();
	SideStakes.Init(0, SideIds.Num());
	Hands.Reset();
	InsuranceStake = 0;
	bInsuranceOpen = false;
	RefreshFelt();
}


UStaticMeshComponent* AHavenBlackjackTableActor::MakeChip(int32 Denomination, const FVector& Location, float Scale)
{
	UStaticMeshComponent* Chip = NewObject<UStaticMeshComponent>(this);
	Chip->SetupAttachment(Mesh);
	Chip->RegisterComponent();
	HavenChipVisuals::Apply(Chip, Denomination);
	Chip->SetRelativeLocation(Location);
	Chip->SetRelativeScale3D(FVector(Scale));
	Chip->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Chip->SetCastShadow(false);
	Chip->SetVisibility(false);
	return Chip;
}

void AHavenBlackjackTableActor::BuildSeatChipStacks()
{
	if (SeatChipStacks.Num() > 0) return;
	const TArray<int32>& Denoms = FHavenCasinoConfig::BetDenominationsForGame(ESkyburnProtocolCasinoGame::Blackjack);
	// 3x2 grid in each seat's printed CHIPS zone, rotated to that zone's arc tangent.
	struct FSeatChipGrid { float Yaw; FVector Loc[6]; };
	static const FSeatChipGrid Grids[5] = {
		{ 66.33f, { FVector(-205.71f, -5.64f, 0.f), FVector(-200.49f, 6.27f, 0.f), FVector(-195.27f, 18.17f, 0.f), FVector(-194.72f, -10.46f, 0.f), FVector(-189.50f, 1.45f, 0.f), FVector(-184.28f, 13.36f, 0.f) } },
		{ 31.87f, { FVector(-107.77f, 96.77f, 0.f), FVector(-96.73f, 103.64f, 0.f), FVector(-85.69f, 110.50f, 0.f), FVector(-101.44f, 86.58f, 0.f), FVector(-90.40f, 93.45f, 0.f), FVector(-79.36f, 100.31f, 0.f) } },
		{ 0.00f, { FVector(24.00f, 124.88f, 0.f), FVector(37.00f, 124.88f, 0.f), FVector(50.00f, 124.88f, 0.f), FVector(24.00f, 112.88f, 0.f), FVector(37.00f, 112.88f, 0.f), FVector(50.00f, 112.88f, 0.f) } },
		{ -31.87f, { FVector(148.54f, 71.43f, 0.f), FVector(159.58f, 64.56f, 0.f), FVector(170.62f, 57.70f, 0.f), FVector(142.20f, 61.23f, 0.f), FVector(153.24f, 54.37f, 0.f), FVector(164.28f, 47.51f, 0.f) } },
		{ -66.33f, { FVector(224.98f, -49.60f, 0.f), FVector(230.20f, -61.51f, 0.f), FVector(235.42f, -73.42f, 0.f), FVector(213.99f, -54.42f, 0.f), FVector(219.21f, -66.33f, 0.f), FVector(224.42f, -78.23f, 0.f) } },
	};
	for (int32 Seat = 0; Seat < 5; ++Seat)
	{
		for (int32 i = 0; i < Denoms.Num() && i < 6; ++i)
		{
			const float HalfThickness = 0.225f * HavenChipVisuals::DisplayScale(Denoms[i]).Z;
			FVector Loc = Grids[Seat].Loc[i];
			Loc.Z = BJFeltZ + HalfThickness;
			const FString IdString = (Seat == 2)
				? FString::Printf(TEXT("PlayerChip_%d"), Denoms[i])
				: FString::Printf(TEXT("PlayerChip_%d_S%d"), Denoms[i], Seat + 1);
			const FName Id(*IdString);
			UStaticMeshComponent* Stack = NewObject<UStaticMeshComponent>(this, Id);
			Stack->SetupAttachment(Mesh);
			Stack->RegisterComponent();
			HavenChipVisuals::Apply(Stack, Denoms[i]);
			Stack->SetRelativeLocation(Loc);
			Stack->SetRelativeRotation(FRotator(0.f, Grids[Seat].Yaw, 0.f));
			Stack->SetRelativeScale3D(HavenChipVisuals::DisplayScale(Denoms[i]));
			Stack->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			Stack->SetCollisionResponseToAllChannels(ECR_Ignore);
			Stack->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
			Stack->SetCastShadow(false);
			Stack->SetVisibility(false);
			Stack->SetHiddenInGame(true);
			SeatChipStacks.Add(Stack);
			SeatChipDenoms.Add(Denoms[i]);
			ClickTargets.Add(Id, Stack);
			const FString HitString = (Seat == 2)
				? FString::Printf(TEXT("PlayerChipHit_%d"), Denoms[i])
				: FString::Printf(TEXT("PlayerChip_%d_HitS%d"), Denoms[i], Seat + 1);
			UBoxComponent* Hit = HavenEnsureClickBox(this, Mesh, FName(*HitString), Loc + FVector(0.f, 0.f, 1.2f), FVector(6.6f, 6.6f, 3.2f));
			Hit->SetRelativeRotation(FRotator(0.f, Grids[Seat].Yaw, 0.f));
			Hit->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			Hit->SetCollisionResponseToAllChannels(ECR_Ignore);
			Hit->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
			Hit->SetHiddenInGame(true);
			ClickTargets.Add(Id, Hit);
		}
	}
}
void AHavenBlackjackTableActor::RefreshChipDisplays()
{
	const bool bSeated = Occupant.IsValid();
	UHavenChipBagComponent* Bag = nullptr;
	if (bSeated && Occupant->GetPlayerState<ASkyburnProtocolPlayerState>())
	{
		Bag = UHavenChipBagComponent::FindOrAdd(Occupant->GetPlayerState<ASkyburnProtocolPlayerState>());
	}

	while (SeatChipLayers.Num() < SeatChipStacks.Num() * 5)
	{
		const int32 Index = SeatChipLayers.Num() / 5;
		const int32 Denom = SeatChipDenoms.IsValidIndex(Index) ? SeatChipDenoms[Index] : 1000;
		SeatChipLayers.Add(MakeChip(Denom, FVector::ZeroVector, 1.f));
	}

	for (int32 i = 0; i < SeatChipStacks.Num(); ++i)
	{
		UStaticMeshComponent* Stack = SeatChipStacks[i];
		if (!Stack) continue;
		{
			// Reapply the seat-tangent CHIPS grid so a live reload updates stacks built by an older layout.
			static const float GridYaw[5] = { 66.33f, 31.87f, 0.f, -31.87f, -66.33f };
			static const FVector GridLoc[30] = {
				FVector(-205.71f, -5.64f, 0.f), FVector(-200.49f, 6.27f, 0.f), FVector(-195.27f, 18.17f, 0.f), FVector(-194.72f, -10.46f, 0.f), FVector(-189.50f, 1.45f, 0.f), FVector(-184.28f, 13.36f, 0.f),
				FVector(-107.77f, 96.77f, 0.f), FVector(-96.73f, 103.64f, 0.f), FVector(-85.69f, 110.50f, 0.f), FVector(-101.44f, 86.58f, 0.f), FVector(-90.40f, 93.45f, 0.f), FVector(-79.36f, 100.31f, 0.f),
				FVector(24.00f, 124.88f, 0.f), FVector(37.00f, 124.88f, 0.f), FVector(50.00f, 124.88f, 0.f), FVector(24.00f, 112.88f, 0.f), FVector(37.00f, 112.88f, 0.f), FVector(50.00f, 112.88f, 0.f),
				FVector(148.54f, 71.43f, 0.f), FVector(159.58f, 64.56f, 0.f), FVector(170.62f, 57.70f, 0.f), FVector(142.20f, 61.23f, 0.f), FVector(153.24f, 54.37f, 0.f), FVector(164.28f, 47.51f, 0.f),
				FVector(224.98f, -49.60f, 0.f), FVector(230.20f, -61.51f, 0.f), FVector(235.42f, -73.42f, 0.f), FVector(213.99f, -54.42f, 0.f), FVector(219.21f, -66.33f, 0.f), FVector(224.42f, -78.23f, 0.f)
			};
			if (i < 30)
			{
				const int32 GridDenom = SeatChipDenoms.IsValidIndex(i) ? SeatChipDenoms[i] : 1000;
				FVector GridAt = GridLoc[i];
				GridAt.Z = BJFeltZ + 0.225f * HavenChipVisuals::DisplayScale(GridDenom).Z;
				Stack->SetRelativeLocation(GridAt);
				Stack->SetRelativeRotation(FRotator(0.f, GridYaw[i / 6], 0.f));
				Stack->SetCastShadow(false);
				const FString GridHitName = ((i / 6) == 2)
					? FString::Printf(TEXT("PlayerChipHit_%d"), GridDenom)
					: FString::Printf(TEXT("PlayerChip_%d_HitS%d"), GridDenom, (i / 6) + 1);
				if (UPrimitiveComponent* GridHit = ClickTargets.FindRef(FName(*GridHitName)))
				{
					GridHit->SetRelativeLocation(GridAt + FVector(0.f, 0.f, 1.2f));
					GridHit->SetRelativeRotation(FRotator(0.f, GridYaw[i / 6], 0.f));
					GridHit->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				}

			}
		}
		if (!Stack) continue;
		const int32 Denom = SeatChipDenoms.IsValidIndex(i) ? SeatChipDenoms[i] : 0;
		const int32 Count = (bSeated && Bag) ? Bag->GetChipCount(Denom) : 0;
		const bool bPlayerSeat = (i / 6) == 2;
		const bool bShow = false; // player chip stacks removed; betting uses the wheel
		Stack->SetVisibility(bShow);
		Stack->SetHiddenInGame(!bShow);
		Stack->SetCollisionEnabled(bShow ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
		const int32 ChipLayerCount = bShow ? FMath::Clamp(Count, 1, 6) : 0;
		const FVector Base = Stack->GetRelativeLocation();
		for (int32 Layer = 1; Layer < 6; ++Layer)
		{
			UStaticMeshComponent* Chip = SeatChipLayers[i * 5 + (Layer - 1)];
			const bool bLayer = Layer < ChipLayerCount && Layer < 3;
			Chip->SetVisibility(bLayer);
			Chip->SetHiddenInGame(!bLayer);
			Chip->SetRelativeScale3D(HavenChipVisuals::DisplayScale(Denom));
			if (bLayer) Chip->SetRelativeLocation(Base + FVector(0.f, 0.f, Layer * 0.42f * HavenChipVisuals::ThicknessMultiplier(Denom)));
		}
	}

	SetSelectedChipVisual(SelectedChipDenom);


	const TArray<FName> Printed = {
		TEXT("perfectPairs"), TEXT("twentyOnePlusThree"), TEXT("luckyLadies"), TEXT("busterBlackjack"),
		TEXT("royalMatch"), TEXT("matchTheDealer"), TEXT("luckyLucky"), TEXT("hot3")
	};
	TArray<int32> Amounts;
	Amounts.Init(0, 10);
	Amounts[0] = MainBet;
	for (int32 i = 0; i < 8; ++i)
	{
		const int32 Index = SideIds.IndexOfByKey(Printed[i]);
		Amounts[i + 1] = SideStakes.IsValidIndex(Index) ? SideStakes[Index] : 0;
	}
	Amounts[9] = InsuranceStake;

	int32 Used = 0;
	auto PlaceStack = [&](const FVector& Base, int32 Denom, int32 Count)
	{
		const int32 ChipLayerCount = FMath::Clamp(Count, 1, 6);
		for (int32 Layer = 0; Layer < ChipLayerCount; ++Layer)
		{
			if (!BetChipVisuals.IsValidIndex(Used)) BetChipVisuals.Add(MakeChip(Denom, Base, 0.85f));
			UStaticMeshComponent* Chip = BetChipVisuals[Used++];
			HavenChipVisuals::Apply(Chip, Denom);
			Chip->SetRelativeLocation(Base + FVector(0.f, 0.f, Layer * 0.45f * HavenChipVisuals::ThicknessMultiplier(Denom)));
			Chip->SetRelativeScale3D(HavenChipVisuals::DisplayScale(Denom));
			Chip->SetVisibility(true);
			Chip->SetHiddenInGame(false);
		}
	};
	auto PlaceAmount = [&](const FVector& Base, int32 Amount)
	{
		if (Amount <= 0) return;
		TArray<int32> Denoms;
		TArray<int32> Counts;
		HavenChipVisuals::Breakdown(Amount, Denoms, Counts);
		const int32 Stacks = FMath::Min(Denoms.Num(), 3);
		for (int32 n = 0; n < Stacks; ++n)
		{
			PlaceStack(Base + FVector((n - (Stacks - 1) * 0.5f) * 4.2f, 0.f, 0.f), Denoms[n], Counts[n]);
		}
	};

	const TArray<FHavenTableHand>& DisplayHands = Phase == EHavenBlackjackPhase::Resolved ? FinalHands : Hands;
	if (!bSeated)
	{
		for (UStaticMeshComponent* Chip : BetChipVisuals)
		{
			if (Chip) { Chip->SetVisibility(false); Chip->SetHiddenInGame(true); }
		}
	}
	else if (DisplayHands.Num() > 1 && Phase != EHavenBlackjackPhase::Betting)
	{
		const FVector Anchor(0.f, 73.6f, BJFeltZ + 0.2f); // under each hand in the wide CARDS zone
		const int32 HandCount = DisplayHands.Num();
		const float Spacing = HandCount >= 4 ? 15.5f : (HandCount == 3 ? 18.f : 20.f);
		for (int32 h = 0; h < HandCount; ++h)
		{
			const float Offset = (h - (HandCount - 1) * 0.5f) * Spacing;
			PlaceAmount(Anchor + FVector(Offset, 9.5f, 0.f), DisplayHands[h].Bet);
		}
		for (int32 Spot = 1; Spot < Amounts.Num() && BetVisuals.IsValidIndex(Spot); ++Spot)
		{
			if (Spot == 0) continue;
			PlaceAmount(BetVisuals[Spot]->GetRelativeLocation() + FVector(0.f, 0.f, -1.3f), Amounts[Spot]);
		}
	}
	else
	{
		for (int32 Spot = 0; Spot < Amounts.Num() && BetVisuals.IsValidIndex(Spot); ++Spot)
		{
			// Main bet chips sit above the printed MAIN BET text so the label stays readable.
			const FVector Lift = Spot == 0 ? FVector(0.f, -5.5f, -1.3f) : FVector(0.f, 0.f, -1.3f);
			PlaceAmount(BetVisuals[Spot]->GetRelativeLocation() + Lift, Amounts[Spot]);
		}
	}
	for (int32 i = Used; i < BetChipVisuals.Num(); ++i)
	{
		BetChipVisuals[i]->SetVisibility(false);
		BetChipVisuals[i]->SetHiddenInGame(true);
	}

	if (bSeated && Bag)
	{
		const int32 Value = Bag->GetChipValue();
		if (LastSeenChipValue >= 0 && Value > LastSeenChipValue && Phase == EHavenBlackjackPhase::Resolved)
		{
			BeginPayoutFlight(Value - LastSeenChipValue);
		}
		LastSeenChipValue = Value;
	}
	else
	{
		LastSeenChipValue = -1;
	}
}

void AHavenBlackjackTableActor::BeginPayoutFlight(int32 Amount)
{
	if (Amount <= 0) return;
	for (UStaticMeshComponent* Chip : PayoutChips)
	{
		if (Chip) Chip->DestroyComponent();
	}
	PayoutChips.Reset();
	TArray<int32> Denoms;
	TArray<int32> Counts;
	HavenChipVisuals::Breakdown(Amount, Denoms, Counts);
	int32 Made = 0;
	for (int32 n = 0; n < Denoms.Num() && Made < 6; ++n)
	{
		const int32 ChipLayerCount = FMath::Clamp(Counts[n], 1, 3);
		for (int32 Layer = 0; Layer < ChipLayerCount && Made < 6; ++Layer)
		{
			UStaticMeshComponent* Chip = MakeChip(Denoms[n], FVector(0.f, -147.f, 86.f), 1.f);
			Chip->SetRelativeScale3D(HavenChipVisuals::DisplayScale(Denoms[n]));
			Chip->SetVisibility(true);
			Chip->SetHiddenInGame(false);
			PayoutChips.Add(Chip);
			++Made;
		}
	}
	PayoutElapsed = 0.f;
	bPayoutFlying = PayoutChips.Num() > 0;
}

void AHavenBlackjackTableActor::TickPayoutFlight(float DeltaSeconds)
{
	if (!bPayoutFlying) return;
	PayoutElapsed += DeltaSeconds;
	const FVector Rack(0.f, -147.f, 86.f);
	const FVector Bet(0.f, 98.13f, BJFeltZ + 2.f);
	const FVector Seat(25.f, 98.13f, BJFeltZ + 2.f);
	const float T = FMath::Clamp(PayoutElapsed / 1.8f, 0.f, 1.f);
	for (int32 i = 0; i < PayoutChips.Num(); ++i)
	{
		FVector Loc;
		if (T < 0.5f)
		{
			const float U = T / 0.5f;
			Loc = FMath::Lerp(Rack, Bet, U);
			Loc.Z += FMath::Sin(U * PI) * 8.f;
		}
		else
		{
			const float U = (T - 0.5f) / 0.5f;
			Loc = FMath::Lerp(Bet, Seat, U);
			Loc.Z += FMath::Sin(U * PI) * 6.f;
		}
		Loc.X += (i % 3 - 1) * 1.5f;
		if (PayoutChips[i]) PayoutChips[i]->SetRelativeLocation(Loc);
	}
	if (T >= 1.f)
	{
		for (UStaticMeshComponent* Chip : PayoutChips)
		{
			if (Chip) Chip->DestroyComponent();
		}
		PayoutChips.Reset();
		bPayoutFlying = false;
	}
}

void AHavenBlackjackTableActor::SetSelectedChipVisual(int32 Chip)
{
	SelectedChipDenom = Chip;
	if (SelectedChipGlow)
	{
		SelectedChipGlow->SetVisibility(false);
		SelectedChipGlow->SetHiddenInGame(true);
	}
	if (!ChipReadout)
	{
		ChipReadout = MakeTableLabel(FVector(46.f, 138.f, 80.4f), 3.6f, FString());
		ChipReadout->SetTextRenderColor(FColor(245, 230, 190));
	}
	const bool bShowReadout = Occupant.IsValid();
	const int32 Shown = Chip > 0 ? Chip : 1000;
	const FString Label = Shown >= 1000 ? FString::Printf(TEXT("CHIP %dK"), Shown / 1000) : FString::Printf(TEXT("CHIP %d"), Shown);
	ChipReadout->SetText(FText::FromString(Label));
	ChipReadout->SetVisibility(false);
	ChipReadout->SetHiddenInGame(true);
	if (!SelectedChipGlow) return;
	SelectedChipGlow->SetVisibility(false);
	if (!Occupant.IsValid()) return;
	const FName Name(*FString::Printf(TEXT("PlayerChip_%d"), Chip));
	for (UStaticMeshComponent* Stack : SeatChipStacks)
	{
		if (Stack && Stack->IsVisible() && (Stack->GetFName() == Name || Stack->GetName() == Name.ToString()))
		{
			SelectedChipGlow->SetRelativeLocation(Stack->GetRelativeLocation() - FVector(0.f, 0.f, 0.05f));
			SelectedChipGlow->SetVisibility(true);
			break;
		}
	}
}

void AHavenBlackjackTableActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	TickCasinoButtonPress(DeltaSeconds);
	TickShuffle(DeltaSeconds);
	TickPayoutFlight(DeltaSeconds);
	if (HasAuthority() && !bShuffling && !bShufflePending && Phase == EHavenBlackjackPhase::Betting)
	{
		if (ClosedDisplayRemaining > 0.f)
		{
			ClosedDisplayRemaining -= DeltaSeconds;
			if (ClosedDisplayRemaining <= 0.f)
			{
				ClosedDisplayRemaining = 0.f;
				if (HasAnyBet()) DealIfReady();
			}
		}
		else if (DealCountdown >= 0.f)
		{
			if (!HasAnyBet())
			{
				DealCountdown = -1.f;
			}
			else
			{
				DealCountdown -= DeltaSeconds;
				if (DealCountdown <= 0.f)
				{
					DealCountdown = -1.f;
					ClosedDisplayRemaining = 1.f;
					StatusLine = TEXT("BETS CLOSED");
				}
			}
		}
	}
	if (HasAuthority() && Occupant.IsValid() == false && (Phase == EHavenBlackjackPhase::Playing || Phase == EHavenBlackjackPhase::Insurance))
	{
		// Occupant left without Leave(); still finish the hand.
	}
	if (HasAuthority() && Phase == EHavenBlackjackPhase::Resolved)
	{
		// Hold the result on the felt until the next sit/click.
	}
	RefreshFelt();
}

void AHavenBlackjackTableActor::RefreshFelt()
{
	if (!TableText)
	{
		return;
	}
	TableText->SetVisibility(false);
	TableText->SetHiddenInGame(true);

	if (TimerText)
	{
		FString Timer;
		if (Phase == EHavenBlackjackPhase::Betting && HasAnyBet())
		{
			if (ClosedDisplayRemaining > 0.f) Timer = TEXT("BETS CLOSED");
			else if (DealCountdown >= 0.f) Timer = FString::Printf(TEXT("%d"), FMath::CeilToInt(DealCountdown));
		}
		TimerText->SetVisibility(false);
		if (TimerWidget)
		{
			TimerWidget->SetVisibility(!Timer.IsEmpty());
			if (UHavenContextPromptWidget* Widget = Cast<UHavenContextPromptWidget>(TimerWidget->GetUserWidgetObject()))
			{
				Widget->SetRawPrompt(FText::FromString(Timer));
				Widget->SetPromptAlpha(Timer.IsEmpty() ? 0.f : 1.f);
			}
		}
	}
	for (int32 i = 0; i < ControlVisuals.Num(); ++i)
	{
		const bool bEnabled = IsControlEnabled(ControlActions[i]);
		const int32 State = bEnabled ? 1 : 0;
		if (ControlStates[i] == State) continue;
		ControlStates[i] = State;
		UMaterialInterface* Mat = bEnabled ? ControlLitMaterial.Get() : ControlDimMaterial.Get();
		if (Mat) ControlVisuals[i]->SetMaterial(0, Mat);
		ControlLabels[i]->SetTextRenderColor(bEnabled ? FColor(25, 17, 9) : FColor(236, 214, 164));
	}

	if (TimerText)
	{
		// Keep the betting countdown visible below the center legend.
	}

	const TArray<FName> Printed = {
		TEXT("perfectPairs"), TEXT("twentyOnePlusThree"), TEXT("luckyLadies"), TEXT("busterBlackjack"),
		TEXT("royalMatch"), TEXT("matchTheDealer"), TEXT("luckyLucky"), TEXT("hot3")
	};
	for (UStaticMeshComponent* Anchor : BetVisuals)
	{
		if (Anchor)
		{
			Anchor->SetVisibility(false);
			Anchor->SetHiddenInGame(true);
		}
	}
	RefreshChipDisplays();
	if (false && BetVisuals.Num() == 10)
	{
		BetVisuals[0]->SetVisibility(MainBet > 0);
		for (int32 i = 0; i < 8; ++i)
		{
			const int32 Index = SideIds.IndexOfByKey(Printed[i]);
			BetVisuals[i + 1]->SetVisibility(SideStakes.IsValidIndex(Index) && SideStakes[Index] > 0);
		}
		BetVisuals[9]->SetVisibility(InsuranceStake > 0);
	}

	struct FCardDraw { int32 Rank; int32 Suit; FVector Location; float Yaw; float Scale; bool bHidden; };
	TArray<FCardDraw> Cards;

	// Table-local anchors. Layout coordinates use +Y toward the dealer; Unreal Y is flipped.
	// Seat 3 CARDS outline is centered at layout (-25, -98.13). Dealer boxes are at layout x -20, 0, 20, y 84.
	const FVector SeatCardsAnchor(0.f, 73.6f, BJFeltZ + 1.5f); // wide CARDS zone on the dealer side of MAIN BET
	const FVector SeatRight(1.f, 0.f, 0.f);
	const FVector SeatTowardDealer(0.f, -1.f, 0.f);
	const FVector SeatTowardPlayer(0.f, 1.f, 0.f);

	const TArray<FHavenTableHand>& DisplayHands = Phase == EHavenBlackjackPhase::Resolved ? FinalHands : Hands;
	const int32 HandCount = DisplayHands.Num();
	const float HandSpacing = HandCount >= 4 ? 15.5f : (HandCount == 3 ? 18.f : 20.f);
	const float HandScale = HandCount >= 4 ? 0.72f : (HandCount == 3 ? 0.82f : (HandCount == 2 ? 0.9f : 1.f));

	TArray<FVector> HandCenters;
	if (Occupant.IsValid() && Phase != EHavenBlackjackPhase::Betting)
	{
		for (int32 h = 0; h < HandCount; ++h)
		{
			const FHavenTableHand& Hand = DisplayHands[h];
			const float HandOffset = (h - (HandCount - 1) * 0.5f) * HandSpacing;
			const FVector Center = SeatCardsAnchor + SeatRight * HandOffset;
			HandCenters.Add(Center);
			const int32 Count = Hand.Ranks.Num();
			for (int32 c = 0; c < Count; ++c)
			{
				const float Fan = (c - (Count - 1) * 0.5f) * 5.2f * HandScale; // ~40% of card width
				const FVector Loc = Center + SeatRight * Fan + SeatTowardDealer * (c * 1.1f * HandScale)
					+ FVector(0.f, 0.f, 0.15f - 1.5f + c * 0.08f);
				const float CardYaw = (Hand.bDoubled && c == Count - 1 && Count > 1) ? 90.f : 0.f;
				Cards.Add({ Hand.Ranks[c], Hand.Suits.IsValidIndex(c) ? Hand.Suits[c] : 0, Loc, CardYaw, HandScale, false });
			}
		}
		for (int32 c = 0; c < DealerRanks.Num(); ++c)
		{
			const bool bFaceDown = c == 1 && Phase != EHavenBlackjackPhase::Resolved;
			const float X = c < 3 ? (-20.f + c * 20.f) : (20.f + (c - 2) * 6.f);
			const float Y = c < 3 ? -84.f : -84.f - (c - 2) * 2.f;
			Cards.Add({ DealerRanks[c], DealerSuits.IsValidIndex(c) ? DealerSuits[c] : 0,
				FVector(X, Y, BJFeltZ + 0.15f + c * 0.08f), 0.f, 1.f, bFaceDown });
		}
	}

	// Per-hand totals sit just toward the player from each hand. Dealer total sits beside the dealer boxes.
	if (HandTotals.Num() == 5)
	{
		for (int32 h = 0; h < 4; ++h)
		{
			const bool bShowTotal = Occupant.IsValid() && Phase != EHavenBlackjackPhase::Betting && HandCenters.IsValidIndex(h);
			UTextRenderComponent* Label = HandTotals[h];
			Label->SetVisibility(bShowTotal);
			if (bShowTotal)
			{
				Label->SetRelativeLocation(HandCenters[h] + SeatTowardPlayer * 14.5f + FVector(0.f, 0.f, 0.6f));
				Label->SetWorldSize(HandCount > 1 ? 3.6f : 4.6f);
				Label->SetText(FText::AsNumber(HandValue(DisplayHands[h].Ranks)));
			}
		}
		const bool bShowDealer = Occupant.IsValid() && Phase != EHavenBlackjackPhase::Betting && DealerRanks.Num() > 0;
		HandTotals[4]->SetVisibility(bShowDealer);
		if (bShowDealer)
		{
			HandTotals[4]->SetRelativeLocation(FVector(0.f, -84.f + 13.5f, BJFeltZ + 2.f));
			HandTotals[4]->SetText(FText::AsNumber(DealerShown));
		}
	}

	FString Signature;
	for (const FCardDraw& Card : Cards)
	{
		Signature += FString::Printf(TEXT("%d/%d/%.1f/%.1f/%.2f/%d;"), Card.Rank, Card.Suit, Card.Location.X, Card.Location.Y, Card.Scale, Card.bHidden ? 1 : 0);
	}
	Signature += FString::Printf(TEXT("active%d/%d"), ActiveHandIndex, HandCount);
	if (Signature != LastVisualState)
	{
	LastVisualState = Signature;
	while (CardVisuals.Num() < Cards.Num())
	{
		CardVisuals.Add(MakeVisual(TEXT("Plane"), FVector::ZeroVector, FVector(13.f, 19.f, 1.f), TEXT("M_HavenRound_BJChipIvory")));
		CardLabels.Add(MakeTableLabel(FVector::ZeroVector, 5.f, FString()));
	}
	for (int32 i = 0; i < CardVisuals.Num(); ++i)
	{
		const bool bShow = Cards.IsValidIndex(i);
		CardVisuals[i]->SetVisibility(bShow);
		CardLabels[i]->SetVisibility(false);
		if (!bShow) continue;
		const FCardDraw& Card = Cards[i];
		CardVisuals[i]->SetRelativeLocation(Card.Location);
		CardVisuals[i]->SetRelativeScale3D(FVector(13.f, 19.f, 1.f) / 100.f * Card.Scale);
		CardVisuals[i]->SetRelativeRotation(FRotator(0.f, Card.Yaw, 0.f));
		const int32 AtlasSuit = (Card.Suit + 1) % 4;
		const int32 AtlasIndex = AtlasSuit * 13 + FMath::Clamp(Card.Rank, 1, 13) - 1;
		if (UMaterialInterface* CardMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/HavenRound/Materials/M_HavenBlackjackCard.M_HavenBlackjackCard")))
		{
			UMaterialInstanceDynamic* Mid = Cast<UMaterialInstanceDynamic>(CardVisuals[i]->GetMaterial(0));
			if (!Mid || Mid->Parent != CardMat)
			{
				Mid = UMaterialInstanceDynamic::Create(CardMat, this);
				CardVisuals[i]->SetMaterial(0, Mid);
			}
			if (Mid)
			{
				Mid->SetScalarParameterValue(TEXT("AtlasIndex"), static_cast<float>(AtlasIndex));
				Mid->SetScalarParameterValue(TEXT("FaceDown"), Card.bHidden ? 1.f : 0.f);
			}
		}
		CardLabels[i]->SetRelativeLocation(Card.Location + FVector(0.f, 0.f, 0.8f));
		CardLabels[i]->SetWorldSize(5.f * Card.Scale);
		CardLabels[i]->SetText(FText::FromString(Card.bHidden ? FString() : BJRank(Card.Rank, Card.Suit)));
		CardLabels[i]->SetTextRenderColor(Card.Suit < 2 ? FColor(180, 20, 20) : FColor(15, 15, 15));
	}

	}

	// Active split hand: subtle gold outline. Each split hand gets its own bet stack beside it.
	if (!ActiveHandGlow)
	{
		ActiveHandGlow = MakeVisual(TEXT("Cube"), FVector::ZeroVector, FVector(16.f, 22.f, 0.12f), TEXT("M_HavenRound_BJGold"));
		ActiveHandGlow->SetVisibility(false);
	}
	const bool bShowActive = Phase == EHavenBlackjackPhase::Playing && HandCount > 1 && HandCenters.IsValidIndex(ActiveHandIndex);
	ActiveHandGlow->SetVisibility(bShowActive);
	if (bShowActive)
	{
		ActiveHandGlow->SetRelativeLocation(HandCenters[ActiveHandIndex] - FVector(0.f, 0.f, 0.35f));
		ActiveHandGlow->SetRelativeScale3D(FVector(16.f, 22.f, 0.12f) / 100.f * HandScale);
	}

	// Deal animation: new cards slide face-down from the shoe, then flip on landing.
	// The dealer hole card stays face-down until the reveal.
	{
		const float Dt = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.f;
		const FVector Shoe(-121.f, -156.f, 104.f);
		int32 Visible = 0;
		for (UStaticMeshComponent* Card : CardVisuals)
		{
			if (Card && Card->IsVisible()) ++Visible;
		}
		int32& Seen = GDealSeen.FindOrAdd(this);
		if (Visible < Seen) Seen = Visible;
		if (Visible == 0) Seen = 0;
		for (int32 i = 0; i < CardVisuals.Num(); ++i)
		{
			UStaticMeshComponent* Card = CardVisuals[i];
			if (!Card || !Card->IsVisible()) continue;
			if (i >= Seen)
			{
				FDealFlight Flight;
				Flight.Comp = Card;
				Flight.Target = Card->GetRelativeLocation();
				Flight.TargetRot = Card->GetRelativeRotation();
				Flight.Age = -0.12f * float(i - Seen);
				Flight.bStayDown = Cards.IsValidIndex(i) && Cards[i].bHidden;
				GDealFlights.Add(Card, Flight);
			}
		}
		Seen = FMath::Max(Seen, Visible);
		for (auto It = GDealFlights.CreateIterator(); It; ++It)
		{
			FDealFlight& Flight = It.Value();
			UStaticMeshComponent* Card = Flight.Comp.Get();
			if (!Card || !Card->IsVisible())
			{
				It.RemoveCurrent();
				continue;
			}
			Flight.Age += Dt;
			if (Flight.Age < 0.f)
			{
				Card->SetRelativeLocation(Shoe);
				Card->SetVisibility(false);
				continue;
			}
			const float Slide = 0.55f;
			const float Flip = 0.22f;
			if (Flight.Age < Slide)
			{
				const float A = FMath::Clamp(Flight.Age / Slide, 0.f, 1.f);
				const float S = A * A * (3.f - 2.f * A);
				Card->SetRelativeLocation(FMath::Lerp(Shoe, Flight.Target, S) + FVector(0.f, 0.f, FMath::Sin(S * PI) * 8.f));
				Card->SetRelativeRotation(Flight.TargetRot + FRotator(180.f, 0.f, 0.f));
				if (UMaterialInstanceDynamic* Mid = Cast<UMaterialInstanceDynamic>(Card->GetMaterial(0)))
				{
					Mid->SetScalarParameterValue(TEXT("FaceDown"), 1.f);
				}
			}
			else if (!Flight.bStayDown && Flight.Age < Slide + Flip)
			{
				const float A = FMath::Clamp((Flight.Age - Slide) / Flip, 0.f, 1.f);
				Card->SetRelativeLocation(Flight.Target);
				Card->SetRelativeRotation(Flight.TargetRot + FRotator(180.f * (1.f - A), 0.f, 0.f));
				if (UMaterialInstanceDynamic* Mid = Cast<UMaterialInstanceDynamic>(Card->GetMaterial(0)))
				{
					Mid->SetScalarParameterValue(TEXT("FaceDown"), A < 0.5f ? 1.f : 0.f);
				}
			}
			else
			{
				Card->SetRelativeLocation(Flight.Target);
				Card->SetRelativeRotation(Flight.TargetRot);
				if (Flight.bStayDown)
				{
					if (UMaterialInstanceDynamic* Mid = Cast<UMaterialInstanceDynamic>(Card->GetMaterial(0)))
					{
						Mid->SetScalarParameterValue(TEXT("FaceDown"), 1.f);
					}
				}
				It.RemoveCurrent();
			}
		}
	}
}

FVector AHavenBlackjackTableActor::GetSeatCameraLocation() const
{
	return GetActorTransform().TransformPosition(FVector(0.f, 190.f, 285.f));
}

FRotator AHavenBlackjackTableActor::GetSeatCameraRotation() const
{
	return (GetActorTransform().TransformPosition(FVector(0.f, 10.f, 77.f)) - GetSeatCameraLocation()).Rotation();
}
