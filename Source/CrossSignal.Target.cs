using UnrealBuildTool;

public class CrossSignalTarget : TargetRules
{
    public CrossSignalTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("CrossSignal");
    }
}
