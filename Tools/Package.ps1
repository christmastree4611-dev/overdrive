param([string]$Name="Latest",[switch]$Fresh,[switch]$Shipping,[switch]$NoCook)
$ErrorActionPreference="Stop"
$root=Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $root
$ue=if($env:UE57_ROOT){$env:UE57_ROOT}else{"C:\Program Files\UE_5.7"}
$runtime="$ue\Engine\Binaries\ThirdParty\DotNet\8.0.412\win-x64"
$env:DOTNET_ROOT=$runtime
$env:Path="$runtime;$env:Path"
$tool="$ue\Engine\Binaries\DotNET\AutomationTool\AutomationTool.dll"
$config=if($Shipping){"Shipping"}else{"Development"}
New-Item -ItemType Directory -Path "$root\BuildLogs" -Force | Out-Null
$arg=@("BuildCookRun","-project=$root\Overdrive.uproject","-noP4","-installed","-nocompile","-nocompileuat","-skipbuildeditor","-platform=Win64","-clientconfig=$config","-unattended","-utf8output","-cook","-stage","-pak","-iostore","-package","-archive","-archivedirectory=$root\Builds\$Name","-map=/Engine/Maps/Entry","-nodebuginfo")
if(!$Fresh){$arg+="-iterate"}
if($NoCook){$arg+="-skipcook"}
& "$runtime\dotnet.exe" $tool @arg *> "$root\BuildLogs\Package.log"
$rc=$LASTEXITCODE
if($rc -eq 0) {
    Copy-Item -LiteralPath "$root\Content\Data\MapCredits.txt" -Destination "$root\Builds\$Name\Windows\MapCredits.txt"
}
Get-Content -LiteralPath "$root\BuildLogs\Package.log" -Tail 16
exit $rc
