. "$PSScriptRoot\Build.ps1"
& $dotnet "$root\BuildLogs\PrivateRelay\app\AuroraRooms.dll"
exit $LASTEXITCODE
