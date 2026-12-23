$ErrorActionPreference = "Stop"
$root = (Get-Item -LiteralPath $PSScriptRoot).Parent.Parent.FullName
$ue = if ($env:UE57_ROOT) { $env:UE57_ROOT } else { "C:\Program Files\UE_5.7" }
$dotnet = Join-Path $ue "Engine\Binaries\ThirdParty\DotNet\8.0.412\win-x64\dotnet.exe"
if (!(Test-Path -LiteralPath $dotnet)) { $dotnet = (Get-Command dotnet).Source }
$env:DOTNET_CLI_HOME = Join-Path $root "BuildLogs\PrivateRelay\CLI"
$env:DOTNET_NOLOGO = "1"
$env:DOTNET_CLI_TELEMETRY_OPTOUT = "1"
$env:DOTNET_GENERATE_ASPNET_CERTIFICATE = "false"
$env:DOTNET_SKIP_FIRST_TIME_EXPERIENCE = "1"
$env:DOTNET_CLI_WORKLOAD_UPDATE_NOTIFY_DISABLE = "1"
& $dotnet build "$PSScriptRoot\PrivateRelay.csproj" -c Release --artifacts-path "$root\BuildLogs\PrivateRelay" -o "$root\BuildLogs\PrivateRelay\app" --nologo --disable-build-servers
if ($LASTEXITCODE -ne 0) { throw "Private relay build failed" }
