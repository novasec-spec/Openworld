// Copyright Nova City Project. All Rights Reserved.

using UnrealBuildTool;

public class NovaMissions : ModuleRules
{
	public NovaMissions(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"GameplayTags",
			"NovaCore"
		});
	}
}
