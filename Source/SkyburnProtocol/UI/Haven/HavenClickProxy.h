// Copyright Skyburn Protocol. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "HavenClickProxy.generated.h"

DECLARE_DELEGATE_OneParam(FHavenIndexedClick, int32);

UCLASS()
class SKYBURNPROTOCOL_API UHavenClickProxy : public UObject
{
	GENERATED_BODY()

public:
	int32 Index = 0;
	FHavenIndexedClick OnClick;

	UFUNCTION()
	void Handle();
};
