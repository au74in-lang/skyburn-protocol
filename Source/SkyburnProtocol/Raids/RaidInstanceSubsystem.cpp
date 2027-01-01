// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/RaidInstanceSubsystem.h"
#include "Raids/RaidSessionActor.h"
#include "Raids/StarMapSubsystem.h"
#include "Raids/RespawnSubsystem.h"
#include "Raids/Save/PersistenceSubsystem.h"
#include "Framework/SkyburnProtocolGameState.h"
#include "Framework/SkyburnProtocolPlayerState.h"
#include "Characters/SkyburnProtocolCharacter.h"
#include "Ships/SkyburnProtocolShipPawn.h"
#include "Core/SkyburnProtocolTypes.h"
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
		Session->StartInstance(LocalInstanceId, LocalLootSeed, SkyburnProtocolConstants::RaidClockSeconds);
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
	return SessionActor.IsValid() ? SessionActor->GetClockRemaining() : SkyburnProtocolConstants::RaidClockSeconds;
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

ESkyburnProtocolRaidRarity URaidInstanceSubsystem::RollRarity(FRandomStream& Stream, bool bRich) const
{
	const float Roll = Stream.FRand();
	const float Secret = bRich ? 0.0035f : 0.002f;
	const float Legendary = Secret + (bRich ? 0.028f : 0.018f);
	const float Epic = Legendary + (bRich ? 0.08f : 0.06f);
	const float Rare = Epic + (bRich ? 0.15f : 0.12f);
	const float Uncommon = Rare + (bRich ? 0.28f : 0.26f);

	if (Roll < Secret) return ESkyburnProtocolRaidRarity::Secret;
	if (Roll < Legendary) return ESkyburnProtocolRaidRarity::Legendary;
	if (Roll < Epic) return ESkyburnProtocolRaidRarity::Epic;
	if (Roll < Rare) return ESkyburnProtocolRaidRarity::Rare;
	if (Roll < Uncommon) return ESkyburnProtocolRaidRarity::Uncommon;
	return ESkyburnProtocolRaidRarity::Common;
}

FName URaidInstanceSubsystem::PickItemForRarity(FRandomStream& Stream, ESkyburnProtocolRaidRarity Rarity, bool bGear) const
{
	if (bGear)
	{
		if (Stream.FRand() < 0.5f)
		{
			switch (Rarity)
			{
			case ESkyburnProtocolRaidRarity::Uncommon: return TEXT("gun-2");
			case ESkyburnProtocolRaidRarity::Rare: return TEXT("gun-3");
			case ESkyburnProtocolRaidRarity::Epic: return TEXT("gun-4");
			case ESkyburnProtocolRaidRarity::Legendary:
			case ESkyburnProtocolRaidRarity::Secret: return TEXT("gun-5");
			default: return TEXT("gun-1");
			}
		}

		switch (Rarity)
		{
		case ESkyburnProtocolRaidRarity::Uncommon: return TEXT("armor-2");
		case ESkyburnProtocolRaidRarity::Rare: return TEXT("armor-3");
		case ESkyburnProtocolRaidRarity::Epic: return TEXT("armor-4");
		case ESkyburnProtocolRaidRarity::Legendary:
		case ESkyburnProtocolRaidRarity::Secret: return TEXT("armor-5");
		default: return TEXT("armor-1");
		}
	}

	switch (Rarity)
	{
	case ESkyburnProtocolRaidRarity::Uncommon: return Stream.FRand() < 0.5f ? FName(TEXT("coolant")) : FName(TEXT("wafer"));
	case ESkyburnProtocolRaidRarity::Rare: return Stream.FRand() < 0.5f ? FName(TEXT("azure")) : FName(TEXT("glyph"));
	case ESkyburnProtocolRaidRarity::Epic: return Stream.FRand() < 0.5f ? FName(TEXT("coil")) : FName(TEXT("cipher"));
	case ESkyburnProtocolRaidRarity::Legendary: return TEXT("relic");
	case ESkyburnProtocolRaidRarity::Secret:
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

FSkyburnProtocolItemStack URaidInstanceSubsystem::RollOneItem(bool bRich) const
{
	FRandomStream Stream(GetLootSeed() ^ FMath::Rand());
	const ESkyburnProtocolRaidRarity Rarity = RollRarity(Stream, bRich);
	const bool bGear = Stream.FRand() < (bRich ? 0.22f : 0.34f);

	FSkyburnProtocolItemStack Stack;
	Stack.ItemId = PickItemForRarity(Stream, Rarity, bGear);
	Stack.Quantity = bGear ? 1 : Stream.RandRange(1, 2);
	Stack.RaidRarity = Rarity;
	return Stack;
}

TArray<FSkyburnProtocolItemStack> URaidInstanceSubsystem::RollCrateContents(bool bRich, int32 Count) const
{
	TArray<FSkyburnProtocolItemStack> Contents;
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

	if (const ASkyburnProtocolCharacter* Character = Cast<ASkyburnProtocolCharacter>(Controller->GetPawn()))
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

	if (ASkyburnProtocolGameState* GS = World->GetGameState<ASkyburnProtocolGameState>())
	{
		GS->BroadcastEvent(FText::FromString(TEXT("Extracted")));
	}

	// Star map opens from ServerRequestAtmosphereExit / pad extract callers.
	// Do not recurse into BeginAtmosphereExit here.
}
