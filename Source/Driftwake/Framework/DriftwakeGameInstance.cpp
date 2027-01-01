// Copyright Driftwake. All Rights Reserved.

#include "Framework/DriftwakeGameInstance.h"
#include "Core/DriftwakeGameplayTags.h"
#include "Core/DriftwakeDataCatalog.h"
#include "AbilitySystemGlobals.h"

void UDriftwakeGameInstance::Init()
{
	Super::Init();
	UAbilitySystemGlobals::Get().InitGlobalData();
	FDriftwakeGameplayTags::InitializeNativeTags();
	GetCatalog();
}

UDriftwakeDataCatalog* UDriftwakeGameInstance::GetCatalog()
{
	if (!Catalog)
	{
		Catalog = NewObject<UDriftwakeDataCatalog>(this, TEXT("DriftwakeCatalog"));
		Catalog->EnsureLoaded();
	}
	return Catalog;
}
