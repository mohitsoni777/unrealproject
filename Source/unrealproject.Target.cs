// Copyright (c) 2026 Ivan Murzak (Apache-2.0)
using UnrealBuildTool;

public class unrealprojectTarget : TargetRules
{
	public unrealprojectTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("unrealproject");
	}
}
