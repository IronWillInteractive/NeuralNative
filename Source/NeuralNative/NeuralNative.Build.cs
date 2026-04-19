// NeuralNative Plugin
// Iron Will Interactive | Author: Asterisk
// UE5.5 - 5.7 Compatible

using UnrealBuildTool;

public class NeuralNative : ModuleRules
{
	public NeuralNative(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		
		// Required for UE5.5+ proper module isolation
		bUseUnity = false;

		PublicIncludePaths.AddRange(new string[] { });
		PrivateIncludePaths.AddRange(new string[] { });

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"AIModule",            // AAIController, UAIPerceptionComponent, UAISenseConfig_Sight, etc.
			"GameplayTags",       // FGameplayTag, FGameplayTagContainer
			"NavigationSystem",   // UNavigationSystemV1, FNavLocation
			"GameplayTasks",      // UGameplayTask (for latent tasks)
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Slate",
			"SlateCore",
		});

		// Optional: StateTree integration for UE5.5+
		if (Target.Version.MajorVersion >= 5 && Target.Version.MinorVersion >= 5)
		{
			PublicDependencyModuleNames.Add("StateTreeModule");
			PublicDependencyModuleNames.Add("GameplayStateTreeModule");
			PublicDefinitions.Add("NEURALNATIVE_STATETREE=1");
		}
		else
		{
			PublicDefinitions.Add("NEURALNATIVE_STATETREE=0");
		}

		// Smart Objects for UE5.5+
		if (Target.Version.MajorVersion >= 5 && Target.Version.MinorVersion >= 5)
		{
			PublicDependencyModuleNames.Add("SmartObjectsModule");
			PublicDefinitions.Add("NEURALNATIVE_SMARTOBJECTS=1");
		}
		else
		{
			PublicDefinitions.Add("NEURALNATIVE_SMARTOBJECTS=0");
		}
	}
}
