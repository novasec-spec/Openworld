// Copyright Nova City Project. All Rights Reserved.

using UnrealBuildTool;

public class NovaCharacter : ModuleRules
{
	public NovaCharacter(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"EnhancedInput",
			"GameplayTags",
			"NovaCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"InputCore"
		});
	}
}
