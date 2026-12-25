using UnrealBuildTool;

public class VoidbreakerEditorTarget : TargetRules
{
	public VoidbreakerEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Voidbreaker");
	}
}
