[CmdletBinding()]
param([string]$Engine=$env:UE57_ROOT,[string]$Output,[switch]$CheckOnly)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$project="$root/WildCape.uproject"
if(!$Engine){throw 'Set UE57_ROOT or -Engine to the UE 5.7 installation directory'}
$ueVersion=Get-Content -Raw -LiteralPath "$Engine/Engine/Build/Build.version" | ConvertFrom-Json
if($ueVersion.MajorVersion -ne 5 -or $ueVersion.MinorVersion -ne 7){throw 'Expected Unreal Engine 5.7 with Android platform support'}
foreach($asset in @('Source/WildCape.Target.cs','Config/DefaultEngine.ini','Plugins/LongqiOpenXR/LongqiOpenXR.uplugin','Plugins/PICOOpenXR/PICOOpenXR.uplugin','Content/XR/XR_World.umap','Content/XRFlight/T_Pelt28.uasset','Content/XRAtlas/Island.bin','Source/WildCape/JadeMoon33.cpp','Content/XRAtlas/Basin33.lqt','Content/XRAtlas/Mare33.lqt','Content/XRAtlas/Crown33.lqt','Content/XRFlight/M_Mare33.uasset','Content/XRFlight/M_SkyMoon33.uasset','Content/XRFlight/T_Terra33.uasset','Content/XRFlight/T_Weather33.uasset','Content/XRFlight/T_Dust33.uasset','Content/XRFlight/T_Impact33.uasset','Content/XRAtlas/Court32.lqc','Content/XRFlight/M_Court32.uasset','Content/XRFlight/M_Swim32.uasset','Content/XRKit/M_Prologue32.uasset','Content/XRKit/T_Prologue32.uasset','Content/XRKit/IMC_Longqi.uasset','Content/XRSkin/Dragon.skin','Content/Survey/FlightAudio/LongqiScore.lqx')){
 if(!(Test-Path -LiteralPath "$root/$asset" -PathType Leaf)){throw "Missing $asset. See README.md for the SDK step."}
}
if((Get-Content "$root/Plugins/PICOOpenXR/PICOOpenXR.uplugin" -Raw|ConvertFrom-Json).VersionName -ne '6.0.0'){throw 'Expected PICOOpenXR 6.0.0'}
$files=(Get-ChildItem -LiteralPath "$root/Content/XRFar" -Recurse -File | Measure-Object).Count
if($files -ne 17482){throw "Unexpected distant cell count $files"}
$plugin=(Get-Content $project -Raw | ConvertFrom-Json).Plugins | Where-Object Name -eq 'PICOOpenXR'
if(!$plugin.Enabled -or $plugin.PlatformAllowList -notcontains 'Win64' -or $plugin.PlatformAllowList -notcontains 'Android'){throw 'Both the Windows cook host and Android must register the PICO global shaders'}
if(!(Test-Path -LiteralPath "$root/Plugins/PICOOpenXR/Shaders/Private/PICOShaders.usf")){throw 'Missing PICO global shader source'}
$profileText=Get-Content -LiteralPath "$root/Config/DefaultDeviceProfiles.ini" -Raw
foreach($p in 'Android','Android_Default','Android_Adreno6xx','Android_Adreno6xx_Vulkan'){
 if($profileText -notmatch ("(?m)^\["+$p+" DeviceProfile\]\r?\n(?:-CVars=r\.Android\.DisableVulkanSupport=1\r?\n)?\+CVars=r\.Android\.DisableVulkanSupport=0\r?$")){throw "Incomplete Vulkan configuration for $p"}
}
if((Get-FileHash -LiteralPath "$root/Plugins/PICOOpenXR/Source/PICOOpenXRHMD/Private/PICO_HMD.cpp" -Algorithm SHA256).Hash -ne '5A8EDD8D8CCF2E43971A096CFA7CFA5920E6E3AD0D2F4685964C8ACAD3C03980'){throw 'Neo3 compatibility not applied. Run Prepare-Pico.ps1 with the pinned SDK.'}
if(!(Select-String -LiteralPath "$root/Config/DefaultEngine.ini" -Pattern '^r\.DefaultBackBufferPixelFormat=0$' -Quiet) -or $profileText -notmatch 'Pico Neo 3'){throw 'Missing Neo3 format settings'}
if(!$Output){$Output=Join-Path $root 'Saved/Release'}
"Longqi 0.35. UE 5.7.$($ueVersion.PatchVersion). Verified $files distant cells and both XR plugins."
if($CheckOnly){return}
$tools=Join-Path $Engine 'Engine/Build/BatchFiles'
& "$tools/Build.bat" WildCapeEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -NoEngineChanges
if($LASTEXITCODE){throw 'Editor module build failed'}
if(!(Test-Path -LiteralPath "$root/Plugins/PICOOpenXR/Binaries/Win64/UnrealEditor-PICOOpenXRHMD.dll")){throw 'Editor failed to build the PICO shader provider'}
& "$tools/RunUAT.bat" BuildCookRun "-project=$project" -WaitForUATMutex -noP4 -nocompile -installed -nocompileeditor -skipbuildeditor -build -cook -stage -pak -iostore -package -archive -nodebuginfo -unattended -utf8output '-map=/Game/XR/XR_Smoke+/Game/XR/XR_River+/Game/XR/XR_Voyage+/Game/XR/XR_World' "-archivedirectory=$Output" -clientconfig=Development -platform=Android -cookflavor=ASTC '-AdditionalCookerOptions=-ddc=InstalledNoZenLocalFallback'
if($LASTEXITCODE){throw 'Android build failed'}
Get-ChildItem -LiteralPath $Output -Filter '*.apk' -File -Recurse|Get-FileHash -Algorithm SHA256

