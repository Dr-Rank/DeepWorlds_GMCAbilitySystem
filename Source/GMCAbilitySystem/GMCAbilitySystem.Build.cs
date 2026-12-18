// Copyright Epic Games, Inc. All Rights Reserved.

using System.IO;
using UnrealBuildTool;

public class GMCAbilitySystem : ModuleRules
{
	public GMCAbilitySystem(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		
		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"GMCCore",
				"EnhancedInput",
				"GameplayTasks",
				"GameplayTags",
				"GameplayDebugger",
				"NetCore"
				// ... add other public dependencies that you statically link with here ...
			}
			);

		// InstancedStruct moved into CoreUObject in UE 5.5 and the StructUtils plugin is deprecated there;
		// only older engines still need the module.
		if (Target.Version.MajorVersion == 5 && Target.Version.MinorVersion < 5)
		{
			PublicDependencyModuleNames.Add("StructUtils");
		}

		// Fork: FAttributeData::ValueValidationTolerance needs UGMC_MovementUtilityCmp::SetSinglePrecisionFloatValidationTolerance,
		// which released GMC (2.3.9, 2.3.10) does not have. Set to 1 only with a GMC build that provides it; at 0 a
		// non-zero tolerance is ignored with a warning and the attribute validates at GMC's default tolerance.
		PublicDefinitions.Add("GMAS_WITH_GMC_VALIDATION_TOLERANCE=0");

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"CoreUObject",
				"Engine",
				"Slate",
				"SlateCore", "Niagara",
				// Replay-burst diagnostics: settings registration + on-screen warning widget.
				"DeveloperSettings",
				"UMG"
				// ... add private dependencies that you statically link with here ...
			}
			);
		
		if (Target.Configuration != UnrealTargetConfiguration.Shipping)
		{
			PrivateDependencyModuleNames.AddRange(new string[] {
				"AutomationController",
				"AutomationWorker"
			});
		}
		
		DynamicallyLoadedModuleNames.AddRange(
			new string[]
			{
				// ... add any modules that your module loads dynamically here ...
			}
			);
		
		PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public"));
		PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public/Components"));
		PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public/Attributes"));
		PrivateIncludePaths.Add(Path.Combine(ModuleDirectory, "Private"));
		// Expose test helper headers (e.g. UGMAS_TestDelayAbility) so Layer-3
		// functional tests compiled into the game module can include them.
		PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Private/Tests"));
	}
}
