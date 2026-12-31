using UnrealBuildTool;

public class StillwaterTarget : TargetRules
{
    public StillwaterTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        ExtraModuleNames.Add("Stillwater");
    }
}
