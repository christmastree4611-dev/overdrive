using UnrealBuildTool;
public class Overdrive : ModuleRules
{
    public Overdrive(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;
        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent", "Json", "JsonUtilities", "Slate", "SlateCore", "Sockets", "Networking", "WebSockets", "ApplicationCore", "AudioMixer", "RenderCore", "RHI", "MeshDescription", "StaticMeshDescription" });
    }
}
