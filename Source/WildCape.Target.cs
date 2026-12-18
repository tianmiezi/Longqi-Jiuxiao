using UnrealBuildTool;
public class WildCapeTarget : TargetRules {
    public WildCapeTarget(TargetInfo Target) : base(Target){
        Type=TargetType.Game;
        DefaultBuildSettings=BuildSettingsVersion.Latest;
        IncludeOrderVersion=EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("WildCape");
    }
}