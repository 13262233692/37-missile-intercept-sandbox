using UnrealBuildTool;
using System.Collections.Generic;

public class MissileInterceptSandboxTarget : TargetRules
{
    public MissileInterceptSandboxTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
        ExtraModuleNames.AddRange(new string[] { "MissileInterceptSandbox" });
    }
}
