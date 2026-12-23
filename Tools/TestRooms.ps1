param([string]$Bin="",[int]$Seconds=29,[ValidateRange(1,15)][int]$Peers=1,[int]$Bots=5,[switch]$Workshop,[switch]$Reverse,[switch]$Tuned,[switch]$HostFirst,[switch]$Reconnect)
$ErrorActionPreference = "Stop"
. "$PSScriptRoot\PrivateRelay\Build.ps1"
$process = New-Object System.Diagnostics.Process
$start = $process.StartInfo
$start.FileName=$dotnet
$start.Arguments='"'+$root+'\BuildLogs\PrivateRelay\app\AuroraRooms.dll"'
$start.WorkingDirectory=$root
$start.WindowStyle = [System.Diagnostics.ProcessWindowStyle]::Hidden
$start.CreateNoWindow=$true
$start.UseShellExecute=$false
$start.RedirectStandardOutput=$true
$start.EnvironmentVariables["OD_RELAY_PUBLIC"]=""
$start.EnvironmentVariables["OD_RELAY_PFX"]=""
$start.EnvironmentVariables["OD_RELAY_PORT"]="35817"
$start.EnvironmentVariables["OD_RELAY_PROXY"]="0"
try {
    if(!$process.Start()){throw "Relay could not start"}
    $read=$process.StandardOutput.ReadLineAsync()
    if(!$read.Wait(10000) -or $read.Result -notmatch 'Overdrive rooms ready'){throw "Room timed out"}
    & "$root\Tools\Pair.ps1" -Room -Bin $Bin -Seconds $Seconds -Peers $Peers -Bots $Bots -Lobby:(!$Workshop) -Workshop:$Workshop -Reverse:$Reverse -Tuned:$Tuned -HostFirst:$HostFirst -Reconnect:$Reconnect
    $status=$LASTEXITCODE
} finally {
    if(!$process.HasExited){$process.Kill();$process.WaitForExit()}
    $process.Dispose()
}
exit $status
