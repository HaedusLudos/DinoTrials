using UnrealBuildTool;
using System.Collections.Generic;
public class DinoTrialsEditorTarget : TargetRules
{
    public DinoTrialsEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("DinoTrials");
    }
}
