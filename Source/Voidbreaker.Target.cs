using UnrealBuildTool;

public class VoidbreakerTarget : TargetRules
{
	public VoidbreakerTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Voidbreaker");
	}
}
