// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Raids/Save/SkyburnProtocolSaveGame.h"
#include "SkyburnProtocolPersistenceBackend.generated.h"

/**
 * Persistence seam. Local SaveGame is the current backend.
 * A later online backend should implement this class and be swapped in
 * UPersistenceSubsystem::SetBackend without changing raid or travel callers.
 */
UCLASS(Abstract)
class SKYBURNPROTOCOL_API USkyburnProtocolPersistenceBackend : public UObject
{
	GENERATED_BODY()

public:
	virtual bool SavePlayers(const TArray<FSkyburnProtocolPlayerSave>& Players) PURE_VIRTUAL(USkyburnProtocolPersistenceBackend::SavePlayers, return false;);
	virtual bool LoadPlayers(TArray<FSkyburnProtocolPlayerSave>& OutPlayers) PURE_VIRTUAL(USkyburnProtocolPersistenceBackend::LoadPlayers, return false;);
};

/** Writes and reads `skyburnprotocol-save-v1` through UGameplayStatics SaveGame slots. */
UCLASS()
class SKYBURNPROTOCOL_API USkyburnProtocolSaveGameBackend : public USkyburnProtocolPersistenceBackend
{
	GENERATED_BODY()

public:
	virtual bool SavePlayers(const TArray<FSkyburnProtocolPlayerSave>& Players) override;
	virtual bool LoadPlayers(TArray<FSkyburnProtocolPlayerSave>& OutPlayers) override;

	static const TCHAR* SlotName() { return TEXT("skyburnprotocol-save-v1"); }
};
