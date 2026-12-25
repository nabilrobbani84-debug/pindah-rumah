using UnrealBuildTool;

public class PindahRumahServerTarget : TargetRules
{
    public PindahRumahServerTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Server;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.AddRange(new string[] { "PRSimCore", "PindahRumah" });
    }
}
