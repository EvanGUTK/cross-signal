using UnrealBuildTool;

public class CrossSignalEditorTarget : TargetRules
{
    public CrossSignalEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("CrossSignal");
    }
}
