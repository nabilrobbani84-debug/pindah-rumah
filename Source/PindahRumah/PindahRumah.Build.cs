using UnrealBuildTool;

// Pembungkus Unreal di atas PRSimCore: jaringan, input, tampilan, dan UI. Aturan permainan tidak ditulis di sini.
public class PindahRumah : ModuleRules
{
    public PindahRumah(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateIncludePaths.Add(ModuleDirectory + "/Private");
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "PRSimCore" });
        PrivateDependencyModuleNames.AddRange(new string[]
        {
            "InputCore", "EnhancedInput", "NetCore", "ProceduralMeshComponent", "Slate", "SlateCore", "ApplicationCore"
        });
    }
}
