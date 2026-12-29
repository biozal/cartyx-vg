using UnrealBuildTool;
using System.IO;

public class CartyxPartner : ModuleRules
{
    public CartyxPartner(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "Projects", "InputCore", "Slate", "SlateCore",
            "Json", "JsonUtilities", "ImageCore", "ImageWrapper", "RenderCore", "RHI"
        });
        RuntimeDependencies.Add(Path.Combine(PluginDirectory, "Resources", "..."), StagedFileType.UFS);
    }
}
