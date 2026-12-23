param([string]$Only='', [switch]$BakeMaps)
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
Set-Location -LiteralPath $root
$ue=if($env:UE57_ROOT){$env:UE57_ROOT}else{"C:\Program Files\UE_5.7"}
$env:OD_SURFACES=$Only
$env:OD_BAKE_MAPS=if($BakeMaps){'1'}else{''}
if($BakeMaps) {
    & python "$root\Tools\SurfaceMaps.py"
    if($LASTEXITCODE -ne 0) {exit $LASTEXITCODE}
}
& "$ue\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$root\Overdrive.uproject" -run=pythonscript "-script=$root\Tools\Island\Surfaces.py" -unattended -nullrhi -nosound -NoSplash -NoP4 -stdout -FullStdOutLogOutput "-abslog=$root\BuildLogs\IslandSurfaces.log"
exit $LASTEXITCODE
