using UnrealBuildTool;

public class StillwaterEditorTarget : TargetRules
{
    public StillwaterEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        ExtraModuleNames.Add("Stillwater");
    }
}
