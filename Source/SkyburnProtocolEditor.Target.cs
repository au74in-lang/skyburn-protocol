// Copyright Skyburn Protocol. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class SkyburnProtocolEditorTarget : TargetRules
{
	public SkyburnProtocolEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("SkyburnProtocol");
	}
}
