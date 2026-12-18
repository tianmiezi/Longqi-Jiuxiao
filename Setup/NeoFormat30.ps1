[CmdletBinding()]
param([Parameter(Mandatory)][string]$PluginDir)
$ErrorActionPreference='Stop'
# Apply to a project-local SDK copy only. Keep the pinned upstream archive untouched.
$file=Join-Path $PluginDir 'Source/PICOOpenXRHMD/Private/PICO_HMD.cpp'
$src=[IO.File]::ReadAllText($file)
if((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -eq '5A8EDD8D8CCF2E43971A096CFA7CFA5920E6E3AD0D2F4685964C8ACAD3C03980'){return}
if((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne 'A182A5A542E12E94897187F40BCB8DA906B3994B3844E1B1B205BF41722074C4'){
 throw 'Unexpected PICOOpenXRHMD source. Restore the pinned 6.0.0 SDK before building.'
}
$needle='GPICOChainedGetInstanceProcAddr = InOutGetProcAddr;'
if(([regex]::Matches($src,[regex]::Escape($needle))).Count -ne 1){throw 'Unexpected PICO format layer'}
$guard=@'
/* LONGQI_NEO_30_NATIVE_FORMATS
     Keep the formats the runtime advertises on Neo3. The SDK-wide
     exclusion of BGRA8_SRGB otherwise forces the RGBA8 fallback.
     Do not add formats the headset did not enumerate. */
    if (FAndroidMisc::GetDeviceModel().Equals(TEXT("Pico Neo 3"), ESearchCase::IgnoreCase))
    {
        UE_LOG(LogPICOOpenXRHMD, Log, TEXT("XR_BOOT30 Neo3 native format enumeration"));
        return false;
    }

    GPICOChainedGetInstanceProcAddr = InOutGetProcAddr;
'@
[IO.File]::WriteAllText($file,$src.Replace($needle,$guard.Replace("`r`n","`n")),[Text.UTF8Encoding]::new($false))
if((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne '5A8EDD8D8CCF2E43971A096CFA7CFA5920E6E3AD0D2F4685964C8ACAD3C03980'){throw 'Unexpected SDK compatibility patch output'}
