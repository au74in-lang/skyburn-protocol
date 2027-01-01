// Copyright Driftwake. All Rights Reserved.

#include "Raids/RaidInstanceSubsystem.h"
#include "Raids/RaidSessionActor.h"
#include "Raids/StarMapSubsystem.h"
#include "Raids/RespawnSubsystem.h"
#include "Raids/Save/PersistenceSubsystem.h"
#include "Framework/DriftwakeGameState.h"
#include "Framework/DriftwakePlayerState.h"
#include "Characters/DriftwakeCharacter.h"
#include "Ships/DriftwakeShipPawn.h"
#include "Core/DriftwakeTypes.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"

void URaidInstanceSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
}

FString URaidInstanceSubsystem::PlayerKey(const APlayerController* Controller) const
{
	if (!Controller)
	{
		return FString();
	}
	if (const APlayerState* PS = Controller->PlayerState)
	{
		if (PS->GetUniqueId().IsValid())
		{
			return PS->GetUniqueId().ToString();
		}
		return PS->GetPlayerName();
	}
	return FString::Printf(TEXT("pc-%u"), Controller->GetUniqueID());
}

void URaidInstanceSubsystem::BeginNewInstance()
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client || bInstanceStarted)
	{
		return;
	}

	bInstanceStarted = true;
	LocalInstanceId = FMath::RandRange(100000, 999999);
	LocalLootSeed = FMath::Rand();
	LockedOutPlayers.Reset();
	ExtractedPlayers.Reset();
	ExtractReadyPlayers.Reset();

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ARaidSessionActor* Session = World->SpawnActor<ARaidSessionActor>(ARaidSessionActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params))
	{
		Session->StartInstance(LocalInstanceId, LocalLootSeed, DriftwakeConstants::RaidClockSeconds);
		SessionActor = Session;
	}
}

int32 URaidInstanceSubsystem::GetInstanceId() const
{
	return SessionActor.IsValid() ? SessionActor->GetInstanceId() : LocalInstanceId;
}

int32 URaidInstanceSubsystem::GetLootSeed() const
{
	return SessionActor.IsValid() ? SessionActor->GetLootSeed() : LocalLootSeed;
}

float URaidInstanceSubsystem::GetClockRemaining() const
{
	return SessionActor.IsValid() ? SessionActor->GetClockRemaining() : DriftwakeConstants::RaidClockSeconds;
}

bool URaidInstanceSubsystem::IsInstanceClosed() const
{
	return SessionActor.IsValid() && SessionActor->IsClosed();
}

void URaidInstanceSubsystem::LockOutPlayer(APlayerController* Controller)
{
	const FString Key = PlayerKey(Controller);
	if (!Key.IsEmpty())
	{
		LockedOutPlayers.Add(Key);
	}
}

bool URaidInstanceSubsystem::IsPlayerLockedOut(const APlayerController* Controller) const
{
	return LockedOutPlayers.Contains(PlayerKey(Controller));
}

void URaidInstanceSubsystem::MarkExtracted(APlayerController* Controller)
{
	const FString Key = PlayerKey(Controller);
	if (!Key.IsEmpty())
	{
		ExtractedPlayers.Add(Key);
	}
}

bool URaidInstanceSubsystem::HasExtracted(const APlayerController* Controller) const
{
	return ExtractedPlayers.Contains(PlayerKey(Controller));
}

void URaidInstanceSubsystem::MarkExtractReady(APlayerController* Controller)
{
	const FString Key = PlayerKey(Controller);
	if (!Key.IsEmpty())
	{
		ExtractReadyPlayers.Add(Key);
	}
}

bool URaidInstanceSubsystem::IsExtractReady(const APlayerController* Controller) const
{
	return ExtractReadyPlayers.Contains(PlayerKey(Controller));
}

EDriftwakeRaidRarity URaidInstanceSubsystem::RollRarity(FRandomStream& Stream, bool bRich) const
{
	const float Roll = Stream.FRand();
	const float Secret = bRich ? 0.0035f : 0.002f;
	const float Legendary = Secret + (bRich ? 0.028f : 0.018f);
	const float Epic = Legendary + (bRich ? 0.08f : 0.06f);
	const float Rare = Epic + (bRich ? 0.15f : 0.12f);
	const float Uncommon = Rare + (bRich ? 0.28f : 0.26f);

	if (Roll < Secret) return EDriftwakeRaidRarity::Secret;
	if (Roll < Legendary) return EDriftwakeRaidRarity::Legendary;
	if (Roll < Epic) return EDriftwakeRaidRarity::Epic;
	if (Roll < Rare) return EDriftwakeRaidRarity::Rare;
	if (Roll < Uncommon) return EDriftwakeRaidRarity::Uncommon;
	return EDriftwakeRaidRarity::Common;
}

FName URaidInstanceSubsystem::PickItemForRarity(FRandomStream& Stream, EDriftwakeRaidRarity Rarity, bool bGear) const
{
	if (bGear)
	{
		if (Stream.FRand() < 0.5f)
		{
			switch (Rarity)
			{
			case EDriftwakeRaidRarity::Uncommon: return TEXT("gun-2");
			case EDriftwakeRaidRarity::Rare: return TEXT("gun-3");
			case EDriftwakeRaidRarity::Epic: return TEXT("gun-4");
			case EDriftwakeRaidRarity::Legendary:
			case EDriftwakeRaidRarity::Secret: return TEXT("gun-5");
			default: return TEXT("gun-1");
			}
		}

		switch (Rarity)
		{
		case EDriftwakeRaidRarity::Uncommon: return TEXT("armor-2");
		case EDriftwakeRaidRarity::Rare: return TEXT("armor-3");
		case EDriftwakeRaidRarity::Epic: return TEXT("armor-4");
		case EDriftwakeRaidRarity::Legendary:
		case EDriftwakeRaidRarity::Secret: return TEXT("armor-5");
		default: return TEXT("armor-1");
		}
	}

	switch (Rarity)
	{
	case EDriftwakeRaidRarity::Uncommon: return Stream.FRand() < 0.5f ? FName(TEXT("coolant")) : FName(TEXT("wafer"));
	case EDriftwakeRaidRarity::Rare: return Stream.FRand() < 0.5f ? FName(TEXT("azure")) : FName(TEXT("glyph"));
	case EDriftwakeRaidRarity::Epic: return Stream.FRand() < 0.5f ? FName(TEXT("coil")) : FName(TEXT("cipher"));
	case EDriftwakeRaidRarity::Legendary: return TEXT("relic");
	case EDriftwakeRaidRarity::Secret:
	{
		const float Pick = Stream.FRand();
		if (Pick < 0.34f) return TEXT("voidheart");
		if (Pick < 0.67f) return TEXT("prismseed");
		return TEXT("echomask");
	}
	default:
		{
			const float Pick = Stream.FRand();
			if (Pick < 0.4f) return TEXT("scrap");
			if (Pick < 0.7f) return TEXT("plating");
			if (Pick < 0.85f) return TEXT("ammo");
			return TEXT("medkit");
		}
	}
}

FDriftwakeItemStack URaidInstanceSubsystem::RollOneItem(bool bRich) const
{
	FRandomStream Stream(GetLootSeed() ^ FMath::Rand());
	const EDriftwakeRaidRarity Rarity = RollRarity(Stream, bRich);
	const bool bGear = Stream.FRand() < (bRich ? 0.22f : 0.34f);

	FDriftwakeItemStack Stack;
	Stack.ItemId = PickItemForRarity(Stream, Rarity, bGear);
	Stack.Quantity = bGear ? 1 : Stream.RandRange(1, 2);
	Stack.RaidRarity = Rarity;
	return Stack;
}

TArray<FDriftwakeItemStack> URaidInstanceSubsystem::RollCrateContents(bool bRich, int32 Count) const
{
	TArray<FDriftwakeItemStack> Contents;
	const int32 SafeCount = FMath::Max(1, Count);
	for (int32 i = 0; i < SafeCount; ++i)
	{
		Contents.Add(RollOneItem(bRich));
	}
	return Contents;
}

void URaidInstanceSubsystem::CompleteExtraction(APlayerController* Controller)
{
	UWorld* World = GetWorld();
	if (!World || !Controller || World->GetNetMode() == NM_Client)
	{
		return;
	}

	if (IsPlayerLockedOut(Controller) || HasExtracted(Controller))
	{
		return;
	}

	if (const ADriftwakeCharacter* Character = Cast<ADriftwakeCharacter>(Controller->GetPawn()))
	{
		if (Character->IsDead())
		{
			return;
		}
	}

	MarkExtracted(Controller);

	if (URespawnSubsystem* Respawn = World->GetSubsystem<URespawnSubsystem>())
	{
		Respawn->NotifyExtracted(Controller);
	}

	if (UGameInstance* GI = World->GetGameInstance())
	{
		if (UPersistenceSubsystem* Persist = GI->GetSubsystem<UPersistenceSubsystem>())
		{
			Persist->BankCarriedItems(Controller);
		}
	}

	if (ADriftwakeGameState* GS = World->GetGameState<ADriftwakeGameState>())
	{
		GS->BroadcastEvent(FText::FromString(TEXT("Extracted")));
	}

	if (UStarMapSubsystem* StarMap = World->GetGameInstance() ? World->GetGameInstance()->GetSubsystem<UStarMapSubsystem>() : nullptr)
	{
		StarMap->BeginAtmosphereExit(Controller);
	}
}
