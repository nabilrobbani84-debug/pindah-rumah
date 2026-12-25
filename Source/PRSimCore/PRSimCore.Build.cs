using UnrealBuildTool;

// Inti simulasi: C++ standar tanpa header Unreal, supaya bisa diuji di luar engine (lihat Tests/Standalone).
public class PRSimCore : ModuleRules
{
    public PRSimCore(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.NoPCHs;
        bUseUnity = false;
        PublicDependencyModuleNames.Add("Core");
    }
}
