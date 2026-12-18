using UnrealBuildTool;
using System.IO;
public class LongqiOpenXR : ModuleRules {
 public LongqiOpenXR(ReadOnlyTargetRules target):base(target) {
  PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
  PrivateDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","InputCore","HeadMountedDisplay","XRBase","OpenXRHMD"});
  AddEngineThirdPartyPrivateStaticDependencies(target,"OpenXR");
  if(target.Platform==UnrealTargetPlatform.Android)
      AdditionalPropertiesForReceipt.Add("AndroidPlugin",Path.Combine(ModuleDirectory,"Longqi_UPL.xml"));
 }
}
