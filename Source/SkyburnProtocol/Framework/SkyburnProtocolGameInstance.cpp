// Copyright Skyburn Protocol. All Rights Reserved.

#include "Framework/SkyburnProtocolGameInstance.h"
#include "Core/SkyburnProtocolGameplayTags.h"
#include "Core/SkyburnProtocolDataCatalog.h"
#include "AbilitySystemGlobals.h"

void USkyburnProtocolGameInstance::Init()
{
	Super::Init();
	UAbilitySystemGlobals::Get().InitGlobalData();
	FSkyburnProtocolGameplayTags::InitializeNativeTags();
	GetCatalog();
}

USkyburnProtocolDataCatalog* USkyburnProtocolGameInstance::GetCatalog()
{
	if (!Catalog)
	{
		Catalog = NewObject<USkyburnProtocolDataCatalog>(this, TEXT("SkyburnProtocolCatalog"));
		Catalog->EnsureLoaded();
	}
	return Catalog;
}
