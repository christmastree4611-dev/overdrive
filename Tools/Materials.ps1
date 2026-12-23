param([string]$Script="Materials")
$root=Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $root
$ue=if($env:UE57_ROOT){$env:UE57_ROOT}else{"C:\Program Files\UE_5.7"}
& "$ue\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$root\Overdrive.uproject" -run=pythonscript "-script=$root\Tools\$Script.py" -unattended -nullrhi -nosound -NoSplash -NoP4 -stdout -FullStdOutLogOutput "-abslog=$root\BuildLogs\$Script.log"
exit $LASTEXITCODE
