using UnrealBuildTool;
using System.Collections.Generic;
public class DinoTrialsTarget : TargetRules
{
    public DinoTrialsTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("DinoTrials");
    }
}
