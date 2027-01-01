// Copyright Skyburn Protocol. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class SkyburnProtocolServerTarget : TargetRules
{
	public SkyburnProtocolServerTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Server;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("SkyburnProtocol");
	}
}
