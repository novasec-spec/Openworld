// Copyright Nova City Project. All Rights Reserved.

using UnrealBuildTool;

public class NovaLaw : ModuleRules
{
	public NovaLaw(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"DeveloperSettings",
			"NovaCore"
		});
	}
}
