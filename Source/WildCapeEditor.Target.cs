using UnrealBuildTool;
public class WildCapeEditorTarget : TargetRules {
    public WildCapeEditorTarget(TargetInfo Target) : base(Target){
        Type=TargetType.Editor;
        DefaultBuildSettings=BuildSettingsVersion.Latest;
        IncludeOrderVersion=EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("WildCape");
    }
}