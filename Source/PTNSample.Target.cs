// Copyright 2026 pafuhana1213. All Rights Reserved.
using UnrealBuildTool;

public class PTNSampleTarget : TargetRules
{
	public PTNSampleTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("PTNSample");
	}
}
