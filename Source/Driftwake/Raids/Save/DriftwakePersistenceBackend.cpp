// Copyright Driftwake. All Rights Reserved.

#include "Raids/Save/DriftwakePersistenceBackend.h"
#include "Kismet/GameplayStatics.h"

bool UDriftwakeSaveGameBackend::SavePlayers(const TArray<FDriftwakePlayerSave>& Players)
{
	UDriftwakeSaveGame* Save = Cast<UDriftwakeSaveGame>(UGameplayStatics::CreateSaveGameObject(UDriftwakeSaveGame::StaticClass()));
	if (!Save)
	{
		return false;
	}

	Save->SaveVersion = 1;
	Save->Players = Players;
	return UGameplayStatics::SaveGameToSlot(Save, SlotName(), 0);
}

bool UDriftwakeSaveGameBackend::LoadPlayers(TArray<FDriftwakePlayerSave>& OutPlayers)
{
	OutPlayers.Reset();
	if (!UGameplayStatics::DoesSaveGameExist(SlotName(), 0))
	{
		return false;
	}

	if (UDriftwakeSaveGame* Save = Cast<UDriftwakeSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName(), 0)))
	{
		OutPlayers = Save->Players;
		return true;
	}
	return false;
}
