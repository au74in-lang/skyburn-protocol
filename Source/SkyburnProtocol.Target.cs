// Copyright Skyburn Protocol. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class SkyburnProtocolTarget : TargetRules
{
	public SkyburnProtocolTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("SkyburnProtocol");
	}
}
