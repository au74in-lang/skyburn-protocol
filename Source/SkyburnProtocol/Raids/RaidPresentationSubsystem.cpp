// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/RaidPresentationSubsystem.h"
#include "Raids/UI/RaidEventBannerWidget.h"
#include "Framework/SkyburnProtocolGameInstance.h"
#include "Raids/UI/VaultHackWidget.h"
#include "Raids/UI/TravelTransitionWidget.h"
#include "Raids/VaultTerminal.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Blueprint/UserWidget.h"

void URaidPresentationSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	TravelTime = 0.f;
	BindGameState();
}

TStatId URaidPresentationSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(URaidPresentationSubsystem, STATGROUP_Tickables);
}

APlayerController* URaidPresentationSubsystem::GetLocalController() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		if (APlayerController* PC = It->Get())
		{
			if (PC->IsLocalController())
			{
				return PC;
			}
		}
	}
	return nullptr;
}

void URaidPresentationSubsystem::EnsureWidgets(APlayerController* PC)
{
	if (!PC)
	{
		return;
	}

	if (!BannerWidget)
	{
		BannerWidget = CreateWidget<URaidEventBannerWidget>(PC, URaidEventBannerWidget::StaticClass());
		if (BannerWidget)
		{
			BannerWidget->AddToViewport(35);
		}
	}
	if (!VaultWidget)
	{
		VaultWidget = CreateWidget<UVaultHackWidget>(PC, UVaultHackWidget::StaticClass());
		if (VaultWidget)
		{
			VaultWidget->AddToViewport(22);
			VaultWidget->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void URaidPresentationSubsystem::BindGameState()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	ASkyburnProtocolGameState* GS = World->GetGameState<ASkyburnProtocolGameState>();
	if (!GS || BoundGameState.Get() == GS)
	{
		return;
	}

	if (BoundGameState.IsValid())
	{
		BoundGameState->OnEventBanner.RemoveDynamic(this, &URaidPresentationSubsystem::HandleBanner);
	}

	GS->OnEventBanner.AddDynamic(this, &URaidPresentationSubsystem::HandleBanner);
	BoundGameState = GS;
}

void URaidPresentationSubsystem::HandleBanner(const FText& Message)
{
	const USkyburnProtocolGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance<USkyburnProtocolGameInstance>() : nullptr;
	if (!GI || !GI->bEventBannersEnabled)
	{
		return; // pop-up banners disabled
	}
	if (APlayerController* PC = GetLocalController())
	{
		EnsureWidgets(PC);
	}
	if (BannerWidget)
	{
		BannerWidget->SetBanner(Message);
		BannerTime = 3.4f;
	}
}

void URaidPresentationSubsystem::ShowTravelTransition(const FText& Destination)
{
	APlayerController* PC = GetLocalController();
	if (!PC)
	{
		return;
	}

	if (!TravelWidget)
	{
		TravelWidget = CreateWidget<UTravelTransitionWidget>(PC, UTravelTransitionWidget::StaticClass());
	}
	if (TravelWidget)
	{
		TravelWidget->Setup(Destination);
		TravelWidget->AddToViewport(80);
		TravelTime = 2.4f;
	}
}

void URaidPresentationSubsystem::Tick(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	BindGameState();

	APlayerController* PC = GetLocalController();
	if (!PC)
	{
		return;
	}

	EnsureWidgets(PC);

	if (TravelTime > 0.f)
	{
		TravelTime -= DeltaTime;
		if (TravelTime <= 0.f && TravelWidget)
		{
			TravelWidget->RemoveFromParent();
		}
	}

	float BestHack = -1.f;
	float AlarmRemaining = -1.f;
	TArray<AActor*> Vaults;
	UGameplayStatics::GetAllActorsOfClass(World, AVaultTerminal::StaticClass(), Vaults);
	for (AActor* Actor : Vaults)
	{
		if (AVaultTerminal* Vault = Cast<AVaultTerminal>(Actor))
		{
			if (Vault->IsHacking())
			{
				BestHack = FMath::Max(BestHack, Vault->GetHackProgress());
			}
			if (Vault->IsAlarmActive())
			{
				AlarmRemaining = Vault->GetCountdownRemaining();
			}
		}
	}

	if (VaultWidget)
	{
		VaultWidget->SetProgress(FMath::Max(0.f, BestHack), BestHack >= 0.f);
	}

	if (BannerWidget)
	{
		if (AlarmRemaining >= 0.f)
		{
			BannerWidget->SetCountdown(FText::FromString(FString::Printf(TEXT("Reinforcements in %.0f"), FMath::CeilToFloat(AlarmRemaining))), true);
		}
		else
		{
			BannerWidget->SetCountdown(FText::GetEmpty(), false);
		}

		if (BannerTime > 0.f)
		{
			BannerTime -= DeltaTime;
			if (BannerTime <= 0.f)
			{
				BannerWidget->SetBanner(FText::GetEmpty());
			}
		}
	}
}
