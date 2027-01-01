// Copyright Driftwake. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class DriftwakeServerTarget : TargetRules
{
	public DriftwakeServerTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Server;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
		ExtraModuleNames.Add("Driftwake");
	}
}
