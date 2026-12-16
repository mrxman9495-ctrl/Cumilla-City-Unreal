using UnrealBuildTool;
using System.Collections.Generic;
public class CumillaCityEditorTarget : TargetRules
{
    public CumillaCityEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("CumillaCity");
    }
}
