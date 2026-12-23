param([string]$Mode="drive",[int]$Event=-1,[int]$Bots=3,[float]$Seconds=9,[string]$Car="",[int]$Hour=0,[int]$Weather=0,[int]$Camera=0,[switch]$Headless,[switch]$Audio,[int]$Width=1440,[int]$Height=810,[string]$Label="Drive",[string]$Bin="",[string[]]$Extra=@())
if($Mode -eq 'gridcheck' -and !$PSBoundParameters.ContainsKey('Seconds')){$Seconds=0}
$root=Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $root
$ue=if($env:UE57_ROOT){$env:UE57_ROOT}else{"C:\Program Files\UE_5.7"}
$cmd=@()
if(!$Bin) {
    $Bin="$ue\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
    $cmd+=@("$root\Overdrive.uproject","-game")
}
$cmd+=@("-ODTime=$Hour","-ODCamera=$Camera","-ODWeather=$Weather","-ODTest=$Mode","-ODEvent=$Event","-ODBots=$Bots","-ODDuration=$Seconds","-Unattended","-NoSplash","-NoP4","-NoScreenMessages","-NoLoadingScreen","-NoCrashDialog","-NoSoundSubmixEditor","-abslog=$root\BuildLogs\$Label.log")
if(!$Audio){$cmd+="-nosound"}
if($Car){$cmd+="-ODVehicle=$Car"}
if($Headless){$cmd+=@("-nullrhi","-unattended","-nosound","-benchmark","-fps=30","-NoVSync")}
else{$cmd+=@("-RenderOffscreen","-windowed","-ResX=$Width","-ResY=$Height","-ForceRes","-ODShot=$root\BuildLogs\$Label.png")}
$cmd+=$Extra
& $Bin @cmd | Out-Null
$rc=$LASTEXITCODE
Get-Content -LiteralPath "$root\BuildLogs\$Label.log" | Select-String 'OD_READY|OD_TEST_DONE|Fatal error|Unhandled Exception|: Error:|Assertion failed|Port Aurora:' | Select-Object -Last 15
if($Mode -eq 'gridcheck' -and !(Select-String -Quiet -LiteralPath "$root\BuildLogs\$Label.log" -Pattern 'OD_GRID_DONE cases=[1-9][0-9]* failed=0')){exit 2}
exit $rc
