// Copyright Driftwake. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class DriftwakeTarget : TargetRules
{
	public DriftwakeTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
		ExtraModuleNames.Add("Driftwake");
	}
}
