// Copyright Skyburn Protocol. All Rights Reserved.

#include "UI/Haven/HavenClickProxy.h"

void UHavenClickProxy::Handle()
{
	OnClick.ExecuteIfBound(Index);
}
