// Copyright Driftwake. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class DriftwakeEditorTarget : TargetRules
{
	public DriftwakeEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V5;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
		ExtraModuleNames.Add("Driftwake");
	}
}
