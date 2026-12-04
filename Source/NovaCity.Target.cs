// Copyright Nova City Project. All Rights Reserved.

using UnrealBuildTool;

public class NovaCityTarget : TargetRules
{
	public NovaCityTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("NovaCity");
	}
}
