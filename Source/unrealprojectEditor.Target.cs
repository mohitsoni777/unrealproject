// Copyright (c) 2026 Ivan Murzak (Apache-2.0)
using UnrealBuildTool;

public class unrealprojectEditorTarget : TargetRules
{
	public unrealprojectEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("unrealproject");
	}
}
