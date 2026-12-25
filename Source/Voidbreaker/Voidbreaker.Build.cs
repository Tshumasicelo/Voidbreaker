using UnrealBuildTool;

public class Voidbreaker : ModuleRules
{
	public Voidbreaker(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// The files in Core have private helpers that must not be merged into one source file.
		bUseUnity = false;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent", "Slate", "SlateCore", "UMG"
		});
	}
}
