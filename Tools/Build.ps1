param([ValidateSet("Editor","Game","Shipping")][string]$Mode="Editor")
$ErrorActionPreference="Stop"
$root=Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $root
$ue=if($env:UE57_ROOT){$env:UE57_ROOT}else{"C:\Program Files\UE_5.7"}
$dotnet="$ue\Engine\Binaries\ThirdParty\DotNet\8.0.412\win-x64\dotnet.exe"
$ubt="$ue\Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.dll"
$target=if($Mode -eq "Editor"){"OverdriveEditor"}else{"Overdrive"}
$config=if($Mode -eq "Shipping"){"Shipping"}else{"Development"}
New-Item -ItemType Directory -Path "$root\BuildLogs" -Force | Out-Null
& $dotnet $ubt $target Win64 $config "-Project=$root\Overdrive.uproject" -NoHotReloadFromIDE -WaitMutex -MaxParallelActions=10 "-Log=$root\BuildLogs\$Mode.log"
exit $LASTEXITCODE
