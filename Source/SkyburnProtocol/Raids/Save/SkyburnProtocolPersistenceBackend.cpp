// Copyright Skyburn Protocol. All Rights Reserved.

#include "Raids/Save/SkyburnProtocolPersistenceBackend.h"
#include "Kismet/GameplayStatics.h"

bool USkyburnProtocolSaveGameBackend::SavePlayers(const TArray<FSkyburnProtocolPlayerSave>& Players)
{
	USkyburnProtocolSaveGame* Save = Cast<USkyburnProtocolSaveGame>(UGameplayStatics::CreateSaveGameObject(USkyburnProtocolSaveGame::StaticClass()));
	if (!Save)
	{
		return false;
	}

	Save->SaveVersion = 1;
	Save->Players = Players;
	return UGameplayStatics::SaveGameToSlot(Save, SlotName(), 0);
}

bool USkyburnProtocolSaveGameBackend::LoadPlayers(TArray<FSkyburnProtocolPlayerSave>& OutPlayers)
{
	OutPlayers.Reset();
	if (!UGameplayStatics::DoesSaveGameExist(SlotName(), 0))
	{
		return false;
	}

	if (USkyburnProtocolSaveGame* Save = Cast<USkyburnProtocolSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName(), 0)))
	{
		OutPlayers = Save->Players;
		return true;
	}
	return false;
}
