# Dot-source after initializing $peerFile, $Port and $timer in the calling test.
# This is a read-only host-side sample. No interaction with other devices.
$hostProjectRoot=(Resolve-Path -LiteralPath "$PSScriptRoot\..\..").Path
$ownVM=@(Get-CimInstance Win32_Process -Filter "Name='qemu-system-x86_64.exe'" | Where-Object { $_.ExecutablePath -like "$hostProjectRoot\Kit\*" -and $_.CommandLine -match "(?:^|\s)-port\s+$Port(?:\s|$)" } | ForEach-Object {[int]$_.ProcessId})
"seconds,editor_count,vm_count,editor_cpu_s,vm_cpu_s,own_count,other_vm_count,other_vm_cpu_s"|Set-Content -LiteralPath $peerFile -Encoding ascii
function Save-FlightHostSample {
    $edit=@([Diagnostics.Process]::GetProcessesByName('UnrealEditor-Cmd'))+@([Diagnostics.Process]::GetProcessesByName('UnrealEditor'))
    $vms=@([Diagnostics.Process]::GetProcessesByName('qemu-system-x86_64'))
    $cpu=0.; $qtime=0.; $other=0.; $own=0
    foreach($e in $edit){try{$cpu+=$e.TotalProcessorTime.TotalSeconds}catch{}finally{$e.Dispose()}}
    foreach($q in $vms){try{$seconds=$q.TotalProcessorTime.TotalSeconds; $qtime+=$seconds; if($q.Id -in $ownVM){$own+=1}else{$other+=$seconds}}catch{}finally{$q.Dispose()}}
    $line=[string]::Format([Globalization.CultureInfo]::InvariantCulture,'{0:F3},{1},{2},{3:F3},{4:F3},{5},{6},{7:F3}',[object[]]@($timer.Elapsed.TotalSeconds,$edit.Count,$vms.Count,$cpu,$qtime,$own,($vms.Count-$own),$other))
    [IO.File]::AppendAllText($peerFile,$line+[Environment]::NewLine)
}
