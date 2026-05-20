// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class delivery : ModuleRules
{
	public delivery(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate",
			"SlateCore",
			"Niagara"
		});

        PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"delivery",
			"delivery/Variant_Platforming",
			"delivery/Variant_Platforming/Animation",
			"delivery/Variant_Combat",
			"delivery/Variant_Combat/AI",
			"delivery/Variant_Combat/Animation",
			"delivery/Variant_Combat/Gameplay",
			"delivery/Variant_Combat/Interfaces",
			"delivery/Variant_Combat/UI",
			"delivery/Variant_SideScrolling",
			"delivery/Variant_SideScrolling/AI",
			"delivery/Variant_SideScrolling/Gameplay",
			"delivery/Variant_SideScrolling/Interfaces",
			"delivery/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
