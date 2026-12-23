param([string]$Engine='C:\Program Files\UE_5.7\Engine', [string]$Mode='brief')
$ErrorActionPreference='Stop'
$Project=(Resolve-Path "$PSScriptRoot\..\..").Path
$Build="$Project\Intermediate\Build\Win64\x64\UnrealEditor\Development\Overdrive"
if(!(Test-Path "$Build\Overdrive.cpp.obj.rsp")){throw 'Build OverdriveEditor Development once first.'}
$Output="$Project\Local\Physics"
New-Item -ItemType Directory -Force -Path $Output | Out-Null
$Compile=Get-Content "$Build\Overdrive.cpp.obj.rsp" | Where-Object { $_ -match '^[/@]' -and $_ -notmatch 'SharedPCH\.|^/Fo|^/sourceDependencies|^/experimental:' }
$Shared="$Project\Intermediate\Build\Win64\x64\OverdriveEditor\Development\UnrealEd"
$Compile+=@("/I""$Shared""","/I""$Project\Source\Overdrive""","""$PSScriptRoot\PhysicsCheck.cpp""","/Fo""$Output\Check.obj""")
$Compile | Set-Content -Encoding Ascii "$Output\Check.rsp"
$Paths=Get-Content "$Build\UnrealEditor-Overdrive.dll.rsp" | Where-Object { $_ -match '^/LIBPATH:' }
$Tools=($Paths[0].Split('"')[1] -replace '/lib/x64','/bin/Hostx64/x64')
$UEBuild="$Engine\Intermediate\Build\Win64\x64\UnrealEditor\Development"
$Paths+=@('/NOLOGO','/INCREMENTAL:NO','/SUBSYSTEM:CONSOLE','/OPT:REF','/MACHINE:x64',"/OUT:""$Output\Check.exe""","""$Output\Check.obj""")
foreach($Dependency in @('Core','Json','TraceLog')){ $Paths+="""$UEBuild\$Dependency\UnrealEditor-$Dependency.lib""" }
$Paths | Set-Content -Encoding Ascii "$Output\Link.rsp"
Push-Location "$Engine\Source"
try {
    & "$Tools\cl.exe" "@$Output\Check.rsp"
    if($LASTEXITCODE -ne 0){throw 'Check compilation failed'}
    & "$Tools\link.exe" "@$Output\Link.rsp"
    if($LASTEXITCODE -ne 0){throw 'Check linking failed'}
} finally { Pop-Location }
$OldPath=$env:Path
try {
    $env:Path="$Engine\Binaries\Win64;$env:Path"
    & "$Output\Check.exe" "$Project\Content\Data\Fleet.json" $Mode
    $Result=$LASTEXITCODE
} finally { $env:Path=$OldPath }
exit $Result
