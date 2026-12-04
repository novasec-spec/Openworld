// Copyright Nova City Project. All Rights Reserved.

using UnrealBuildTool;

public class NovaCity : ModuleRules
{
	public NovaCity(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"NovaCore",
			"NovaCharacter"
		});
	}
}
