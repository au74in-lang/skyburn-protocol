// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SkyburnProtocolHUD.generated.h"

UCLASS()
class SKYBURNPROTOCOL_API ASkyburnProtocolHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};
