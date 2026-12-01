using UnrealBuildTool;

public class unrealproject : ModuleRules
{
	public unrealproject(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"Slate",
			"SlateCore",
			"ChaosVehicles",
			"PhysicsCore"
		});

		// Subfolders (Character/, Core/, UI/, ...) are included as "Character/OWCharacter.h".
		PublicIncludePaths.Add(ModuleDirectory);
	}
}
