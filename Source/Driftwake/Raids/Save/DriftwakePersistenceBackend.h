// Copyright Driftwake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Raids/Save/DriftwakeSaveGame.h"
#include "DriftwakePersistenceBackend.generated.h"

/**
 * Persistence seam. Local SaveGame is the current backend.
 * A later online backend should implement this class and be swapped in
 * UPersistenceSubsystem::SetBackend without changing raid or travel callers.
 */
UCLASS(Abstract)
class DRIFTWAKE_API UDriftwakePersistenceBackend : public UObject
{
	GENERATED_BODY()

public:
	virtual bool SavePlayers(const TArray<FDriftwakePlayerSave>& Players) PURE_VIRTUAL(UDriftwakePersistenceBackend::SavePlayers, return false;);
	virtual bool LoadPlayers(TArray<FDriftwakePlayerSave>& OutPlayers) PURE_VIRTUAL(UDriftwakePersistenceBackend::LoadPlayers, return false;);
};

/** Writes and reads `driftwake-save-v1` through UGameplayStatics SaveGame slots. */
UCLASS()
class DRIFTWAKE_API UDriftwakeSaveGameBackend : public UDriftwakePersistenceBackend
{
	GENERATED_BODY()

public:
	virtual bool SavePlayers(const TArray<FDriftwakePlayerSave>& Players) override;
	virtual bool LoadPlayers(TArray<FDriftwakePlayerSave>& OutPlayers) override;

	static const TCHAR* SlotName() { return TEXT("driftwake-save-v1"); }
};
