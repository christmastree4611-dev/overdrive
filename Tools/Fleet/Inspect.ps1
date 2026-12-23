param(
    [string]$Vehicles='apex,flux,orbit,nova',
    [double]$View=37,
    [double]$Rise=13,
    [int]$Columns=2,
    [int]$Width=576,
    [int]$Kit=0,
    [int]$Livery=0,
    [int]$Rims=0,
    [int]$Finish=0,
    [int]$Tint=0,
    [int]$Lights=0,
    [int]$Glow=0,
    [int]$Addons=0,
    [int]$Tyres=0,
    [int]$Brakes=0,
    [int]$Ride=0,
    [int]$Exhaust=0,
    [int]$Wing=0,
    [int]$Bumper=0,
    [double]$Camber=0,
    [double]$Toe=0,
    [double]$Flight=0,
    [double]$Sea=0,
    [double]$Damage=0,
    [double]$HitX=2.13,
    [double]$HitY=.49,
    [double]$HitZ=.62,
    [switch]$Cockpit,
    [double]$Weather=0,
    [double]$Seconds=.327,
    [double]$Turn=0,
    [double]$Stroke=0,
    [double]$Fov=105,
    [double]$ProbeX=-1,
    [double]$ProbeY=-1,
    [double]$WheelLoad=0,
    [double]$Deflection=0,
    [double]$SpinAngle=0,
    [int]$Compound=-1,
    [double]$Hop=0,
    [double]$Sprint=0,
    [double]$Manual=0,
    [double]$Split=100,
    [int]$Number=0,
    [double]$Disc=20,
    [string]$Engine='C:\Program Files\UE_5.7\Engine'
)
# Preview real vehicle triangles offscreen without starting the editor, recompiling
# the game or affecting a running play session. Requires one editor build.
$ErrorActionPreference='Stop'
$Project=(Resolve-Path "$PSScriptRoot\..\..").Path
$Build="$Project\Intermediate\Build\Win64\x64\UnrealEditor\Development\Overdrive"
if (!(Test-Path "$Build\Overdrive.cpp.obj.rsp")) { throw 'Build OverdriveEditor Development first.' }
$Out="$Project\Local\Fleet"
New-Item -ItemType Directory -Force -Path $Out | Out-Null
$Sources=Get-Item "$PSScriptRoot\Inspect.cpp", "$Project\Source\Overdrive\Vehicle*.cpp","$Project\Source\Overdrive\Vehicle*.h","$Project\Source\Overdrive\DriveTypes.h","$Project\Source\Overdrive\Fleet.cpp"
$Sources+=Get-Item "$Project\Source\Overdrive\PilotLook.*","$Project\Source\Overdrive\PilotRig.*","$PSScriptRoot\Pilots.h","$Project\Source\Overdrive\Foot.h"
$Newest=$Sources | Sort-Object LastWriteTime -Descending | Select-Object -First 1
if (!(Test-Path "$Out\Inspect.exe") -or $Newest.LastWriteTime -gt (Get-Item "$Out\Inspect.exe").LastWriteTime) {
    $Compile=Get-Content "$Build\Overdrive.cpp.obj.rsp" | Where-Object { $_ -match '^[/@]' -and $_ -notmatch 'SharedPCH\.|^/Fo|^/sourceDependencies|^/experimental:' }
    $Shared="$Project\Intermediate\Build\Win64\x64\OverdriveEditor\Development\UnrealEd"
    $Compile+=@("/I""$Shared""","/I""$Project\Source\Overdrive""","""$PSScriptRoot\Inspect.cpp""","/Fo""$Out\Inspect.obj""")
    $Compile | Set-Content -Encoding Ascii "$Out\Inspect.rsp"
    $Link=Get-Content "$Build\UnrealEditor-Overdrive.dll.rsp" | Where-Object { $_ -match '^/LIBPATH:' }
    $Tools=($Link[0].Split('"')[1] -replace '/lib/x64','/bin/Hostx64/x64')
    $UEBuild="$Engine\Intermediate\Build\Win64\x64\UnrealEditor\Development"
    $Link+=@('/NOLOGO','/INCREMENTAL:NO','/SUBSYSTEM:CONSOLE','/OPT:REF','/MACHINE:x64',"/OUT:""$Out\Inspect.exe""","""$Out\Inspect.obj""")
    foreach($Dependency in @('Core','Json','TraceLog')) { $Link+="""$UEBuild\$Dependency\UnrealEditor-$Dependency.lib""" }
    $Link | Set-Content -Encoding Ascii "$Out\Link.rsp"
    Push-Location "$Engine\Source"
    try {
        & "$Tools\cl.exe" "@$Out\Inspect.rsp"
        if ($LASTEXITCODE -ne 0) {throw 'Preview compilation failed'}
        & "$Tools\link.exe" "@$Out\Link.rsp"
        if ($LASTEXITCODE -ne 0) {throw 'Preview linking failed'}
    } finally { Pop-Location }
}
$env:Path="$Engine\Binaries\Win64;$env:Path"
& "$Out\Inspect.exe" "$Project\Content\Data\Fleet.json" "$Out\Sheet.bmp" $Vehicles $View $Rise $Columns $Width $Kit $Livery $Rims $Finish $Tint $Lights $Glow $Addons $Flight $Sea $Damage $HitX $HitY $HitZ ([int]$Cockpit.IsPresent) $Turn $Stroke $Tyres $Brakes $Ride $Exhaust $Wing $Camber $Toe $Bumper $Weather $Seconds $Fov $ProbeX $ProbeY $WheelLoad $Deflection $SpinAngle $Compound $Hop $Sprint $Manual $Split $Number $Disc
if ($LASTEXITCODE -ne 0) { throw "Vehicle inspection failed with exit code $LASTEXITCODE" }
Add-Type -AssemblyName System.Drawing
$Picture=[System.Drawing.Image]::FromFile("$Out\Sheet.bmp")
try { $Picture.Save("$Out\Sheet.png",[System.Drawing.Imaging.ImageFormat]::Png) } finally { $Picture.Dispose() }
Write-Output "$Out\Sheet.png"
