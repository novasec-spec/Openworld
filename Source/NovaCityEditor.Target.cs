// Copyright Nova City Project. All Rights Reserved.

using UnrealBuildTool;

public class NovaCityEditorTarget : TargetRules
{
	public NovaCityEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("NovaCity");
	}
}
