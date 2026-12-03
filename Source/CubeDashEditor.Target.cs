using UnrealBuildTool;

// Needed even though nobody opens the editor: the cook step runs
// UnrealEditor-Cmd, which loads the project's editor module.
public class CubeDashEditorTarget : TargetRules
{
	public CubeDashEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("CubeDash");
	}
}
