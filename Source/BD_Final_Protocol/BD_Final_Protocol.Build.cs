// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class BD_Final_Protocol : ModuleRules
{
	public BD_Final_Protocol(ReadOnlyTargetRules Target) : base(Target)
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
			"Slate"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"BD_Final_Protocol",
			"BD_Final_Protocol/Bomb",
			"BD_Final_Protocol/Variant_Horror",
			"BD_Final_Protocol/Variant_Horror/UI",
			"BD_Final_Protocol/Variant_Shooter",
			"BD_Final_Protocol/Variant_Shooter/AI",
			"BD_Final_Protocol/Variant_Shooter/UI",
			"BD_Final_Protocol/Variant_Shooter/Weapons"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
