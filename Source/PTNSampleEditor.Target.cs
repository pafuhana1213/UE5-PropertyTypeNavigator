// Copyright 2026 pafuhana1213. All Rights Reserved.
using UnrealBuildTool;

public class PTNSampleEditorTarget : TargetRules
{
	public PTNSampleEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("PTNSample");
	}
}
