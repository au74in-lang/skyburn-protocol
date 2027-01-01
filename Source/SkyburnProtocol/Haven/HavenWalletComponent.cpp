// Copyright Skyburn Protocol. All Rights Reserved.

#include "Haven/HavenWalletComponent.h"
#include "Haven/HavenCasinoConfig.h"
#include "Haven/HavenChipBagComponent.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Net/UnrealNetwork.h"
#include "Misc/DateTime.h"

UHavenWalletComponent::UHavenWalletComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UHavenWalletComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UHavenWalletComponent, DailyWagered);
	DOREPLIFETIME(UHavenWalletComponent, UtcDayStamp);
}

UHavenWalletComponent* UHavenWalletComponent::FindOrAdd(ASkyburnProtocolPlayerState* PlayerState)
{
	if (!PlayerState)
	{
		return nullptr;
	}
	if (UHavenWalletComponent* Existing = PlayerState->FindComponentByClass<UHavenWalletComponent>())
	{
		Existing->RefreshUtcDay();
		return Existing;
	}
	UHavenWalletComponent* Created = NewObject<UHavenWalletComponent>(PlayerState, TEXT("HavenWallet"));
	Created->RegisterComponent();
	PlayerState->AddInstanceComponent(Created);
	Created->RefreshUtcDay();
	return Created;
}

ASkyburnProtocolPlayerState* UHavenWalletComponent::GetPS() const
{
	return Cast<ASkyburnProtocolPlayerState>(GetOwner());
}

void UHavenWalletComponent::RefreshUtcDay()
{
	const FDateTime Now = FDateTime::UtcNow();
	const int32 Stamp = Now.GetYear() * 10000 + Now.GetMonth() * 100 + Now.GetDay();
	if (UtcDayStamp != Stamp)
	{
		UtcDayStamp = Stamp;
		DailyWagered = 0;
	}
}

int32 UHavenWalletComponent::GetScrip() const
{
	const ASkyburnProtocolPlayerState* PS = GetPS();
	return PS ? PS->GetCurrency() : 0;
}

int32 UHavenWalletComponent::GetDailyWagered() const
{
	return DailyWagered;
}

int32 UHavenWalletComponent::GetDailyWagerRemaining() const
{
	const int32 Cap = FHavenCasinoConfig::DailyWagerCap();
	if (Cap <= 0)
	{
		return MAX_int32;
	}
	return FMath::Max(0, Cap - DailyWagered);
}

FText UHavenWalletComponent::DescribeCapBlock(int32 Amount) const
{
	const int32 Cap = FHavenCasinoConfig::DailyWagerCap();
	const UHavenChipBagComponent* Bag = UHavenChipBagComponent::FindOrAdd(GetPS());
	if (!Bag || Bag->GetChipValue() < Amount)
	{
		return FText::FromString(TEXT("Not enough chips. Press F to exchange scrip for chips."));
	}
	if (Cap > 0 && DailyWagered + Amount > Cap)
	{
		return FText::FromString(FString::Printf(
			TEXT("Daily wager cap reached. %d / %d scrip used. Resets at 00:00 UTC."),
			DailyWagered, Cap));
	}
	return FText::GetEmpty();
}

bool UHavenWalletComponent::TryWager(int32 Amount, FText& OutError, ESkyburnProtocolCasinoGame Game, int32 AlreadyOnThisPlay)
{
	RefreshUtcDay();
	ASkyburnProtocolPlayerState* PS = GetPS();
	if (!PS || !PS->HasAuthority() || Amount <= 0)
	{
		OutError = FText::FromString(TEXT("Bet refused."));
		return false;
	}

	if (!FHavenCasinoConfig::IsAllowedBetAmount(Amount, Game))
	{
		FString Steps;
		for (const int32 Chip : FHavenCasinoConfig::BetDenominationsForGame(Game))
		{
			if (!Steps.IsEmpty())
			{
				Steps += TEXT(" / ");
			}
			Steps += FString::FromInt(Chip);
		}
		OutError = FText::FromString(FString::Printf(TEXT("Bets use chips of %s scrip."), *Steps));
		return false;
	}

	const int32 PlayTotal = AlreadyOnThisPlay + Amount;
	const int32 MaxPlay = FHavenCasinoConfig::ClampBetToRules(PlayTotal, Game);
	if (MaxPlay < PlayTotal)
	{
		const int32 MaxBetVal = FHavenCasinoConfig::MaxBetForGame(Game);
		OutError = FText::FromString(Game == ESkyburnProtocolCasinoGame::Roulette
			? FString::Printf(TEXT("Max bet is %d scrip per roulette spot."), MaxBetVal)
			: FString::Printf(TEXT("Max bet is %d scrip per bet, spin, or hand."), MaxBetVal));
		return false;
	}

	OutError = DescribeCapBlock(Amount);
	if (!OutError.IsEmpty())
	{
		return false;
	}

	UHavenChipBagComponent* Bag = UHavenChipBagComponent::FindOrAdd(PS);
	if (!Bag || !Bag->SpendChip(Amount, OutError))
	{
		return false;
	}

	DailyWagered += Amount;
	OutError = FText::GetEmpty();
	return true;
}

bool UHavenWalletComponent::TrySideBet(int32 Amount, FText& OutError, int32 AlreadyOnThisCircle)
{
	RefreshUtcDay();
	ASkyburnProtocolPlayerState* PS = GetPS();
	if (!PS || !PS->HasAuthority() || Amount <= 0)
	{
		OutError = FText::FromString(TEXT("Side bet refused."));
		return false;
	}
	if (!FHavenCasinoConfig::IsAllowedSideBetAmount(Amount))
	{
		OutError = FText::FromString(TEXT("Side bets use chips of 1,000 / 5,000 / 10,000 / 25,000 / 50,000 scrip."));
		return false;
	}
	const int32 CircleTotal = AlreadyOnThisCircle + Amount;
	const int32 Cap = FHavenCasinoConfig::BlackjackSideBets().MaxBet;
	if (Cap > 0 && CircleTotal > Cap)
	{
		OutError = FText::FromString(FString::Printf(TEXT("Max side bet is %d scrip per circle."), Cap));
		return false;
	}
	OutError = DescribeCapBlock(Amount);
	if (!OutError.IsEmpty())
	{
		return false;
	}
	UHavenChipBagComponent* Bag = UHavenChipBagComponent::FindOrAdd(PS);
	if (!Bag || !Bag->SpendChip(Amount, OutError))
	{
		return false;
	}
	DailyWagered += Amount;
	OutError = FText::GetEmpty();
	return true;
}

bool UHavenWalletComponent::TryHandWager(int32 Amount, FText& OutError, int32 HandTotalAfter)
{
	RefreshUtcDay();
	ASkyburnProtocolPlayerState* PS = GetPS();
	if (!PS || !PS->HasAuthority() || Amount <= 0)
	{
		OutError = FText::FromString(TEXT("Bet refused."));
		return false;
	}
	const int32 Cap = FHavenCasinoConfig::MaxBetForGame(ESkyburnProtocolCasinoGame::Blackjack);
	if (Cap > 0 && HandTotalAfter > Cap)
	{
		OutError = FText::FromString(FString::Printf(TEXT("Max bet is %d scrip per hand."), Cap));
		return false;
	}
	OutError = DescribeCapBlock(Amount);
	if (!OutError.IsEmpty())
	{
		return false;
	}
	UHavenChipBagComponent* Bag = UHavenChipBagComponent::FindOrAdd(PS);
	if (!Bag || !Bag->SpendValue(Amount, OutError))
	{
		return false;
	}
	DailyWagered += Amount;
	OutError = FText::GetEmpty();
	return true;
}

void UHavenWalletComponent::RefundWager(int32 Amount)
{
	RefreshUtcDay();
	ASkyburnProtocolPlayerState* PS = GetPS();
	if (!PS || !PS->HasAuthority() || Amount <= 0)
	{
		return;
	}
	if (UHavenChipBagComponent* Bag = UHavenChipBagComponent::FindOrAdd(PS))
	{
		Bag->AddValueAsChips(Amount);
	}
	DailyWagered = FMath::Max(0, DailyWagered - Amount);
}

void UHavenWalletComponent::CreditWin(int32 Amount)
{
	ASkyburnProtocolPlayerState* PS = GetPS();
	if (!PS || !PS->HasAuthority() || Amount <= 0)
	{
		return;
	}
	if (UHavenChipBagComponent* Bag = UHavenChipBagComponent::FindOrAdd(PS))
	{
		Bag->AddValueAsChips(Amount);
	}
}
