// Copyright Skyburn Protocol. All Rights Reserved.

using UnrealBuildTool;

public class SkyburnProtocol : ModuleRules
{
	public SkyburnProtocol(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"CoreOnline",
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"UMG",
			"Slate",
			"SlateCore",
			"GameplayAbilities",
			"GameplayTags",
			"GameplayTasks",
			"AIModule",
			"NavigationSystem",
			"NetCore",
			"PhysicsCore",
			"AnimGraphRuntime",
			"Niagara",
			"MotionWarping",
			"GeometryCollectionEngine",
			"HairStrandsCore",
			"Json"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Projects",
			"AssetRegistry",
			"Json"
		});
	}
}
