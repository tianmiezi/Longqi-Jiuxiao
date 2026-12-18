using UnrealBuildTool;
public class WildCape:ModuleRules {
 public WildCape(ReadOnlyTargetRules Target):base(Target){
    // Keep independent TU namespaces intact, including on incremental and Git builds.
    bUseUnity=false;
    PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
    PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","InputCore","ProceduralMeshComponent","RenderCore","Renderer","RHI","AudioExtensions","XRBase","HeadMountedDisplay","EnhancedInput","ApplicationCore"});
    if(Target.bBuildEditor)PrivateDependencyModuleNames.AddRange(new[]{"MeshConversion","UnrealEd","MeshDescription","StaticMeshDescription","AssetRegistry"});
 }
}
