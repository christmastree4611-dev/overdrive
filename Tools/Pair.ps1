param([string]$Bin="",[int]$Seconds=23,[switch]$Workshop,[switch]$Lobby,[switch]$Armed,[switch]$Arena,[switch]$Relay,[switch]$Hunt,[switch]$Freestyle,[switch]$Bank,[switch]$Haul,[switch]$Find,[int]$Drop=0,[ValidateRange(1,15)][int]$Peers=1,[ValidateRange(0,15)][int]$Bots=1,[switch]$Reverse,[switch]$Tuned,[switch]$Stock,[switch]$Championship,[switch]$Drift,[switch]$Room,[switch]$PublicRoom,[switch]$HostFirst,[switch]$Reconnect,[switch]$Breakaway,[switch]$Pit,[switch]$Pace,[switch]$LongRun,[ValidateRange(-1,65535)][int]$Stunt=-1)
$root=Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $root
$ue=if($env:UE57_ROOT){$env:UE57_ROOT}else{"C:\Program Files\UE_5.7"}
$gameParams=""
if(!$Bin) {
    $Bin="$ue\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
    $gameParams='"'+$root+'\Overdrive.uproject" -game '
}
$mode=if($LongRun){'pairlong'}elseif($Pace){'pairpace'}elseif($Pit){'pairpit'}elseif($Breakaway){'pairgap'}elseif($Drift){'pairdrift'}elseif($Championship){'paircup'}elseif($Haul){'pairhaul'}elseif($Bank){'pairbank'}elseif($Freestyle){'pairstyle'}elseif($Hunt){'pairhunt'}elseif($Relay){'pairrelay'}elseif($Arena){"pairarena"}elseif($Armed){"pairarmed"}elseif($Workshop){"paircustom"}elseif($Lobby){"pairgrid"}else{"pair"}
$expected=if($LongRun){'324'}elseif($Pace){'318'}elseif($Pit){'306'}elseif($Breakaway){'278'}elseif($Drift){'260'}elseif($Haul){'216'}elseif($Bank){'189'}elseif($Freestyle){'176'}elseif($Hunt){'147'}elseif($Relay){'144'}elseif($Arena){"137"}elseif($Workshop){"-2"}else{"8"}
$gameParams+="-ODTest=$mode -ODPair -Unattended -NoSplash -NoP4 -nullrhi -nosound -NoScreenMessages -NoLoadingScreen -NoCrashDialog -ExecCmds=t.MaxFPS=120"
if($Stunt -ge 0){
    if($mode -notin 'pair','pairarmed'){throw 'Use -Stunt by itself or with -Armed'}
    $expected="$Stunt"
    $gameParams+=" -ODStunt=$Stunt"
}
if($Room){
    if($Find){throw "Cannot use discovery with an online room"}
    $runId=[guid]::NewGuid().ToString('N')
    $gameParams+=" -ODCodeTest=$runId"
    if(!$PublicRoom){$gameParams+=" -ODLocalRelay"}
    if($Reconnect){$gameParams+=" -ODRejoinCheck"}
}
if($Find){$gameParams+=" -ODListen"}
if($Reverse){$gameParams+=" -ODReverseBatches"}
if($Stock -or $Tuned){$gameParams+=" -ODGarage"}
if($Tuned){$gameParams+=" -ODTuned"}
$gameParams+=" -ODPeers=$Peers -ODRoomBots=$Bots"
$pairPin=Get-Random -Minimum 1000 -Maximum 10000
$one=Start-Process -FilePath $Bin -WorkingDirectory $root -ArgumentList ($gameParams+' -ODName=Vesper -ODHost='+$pairPin+' -ODDuration='+$Seconds+' -abslog="'+$root+'\BuildLogs\Host.log"') -WindowStyle Hidden -PassThru
$guestTime=if($Drop -gt 0){$Drop}elseif($HostFirst){$Seconds+4}elseif($Room){$Seconds-5}else{$Seconds-1}
$two=Start-Process -FilePath $Bin -WorkingDirectory $root -ArgumentList ($gameParams+' -ODName=Solstice -ODJoin='+$pairPin+' -ODDuration='+$guestTime+' -abslog="'+$root+'\BuildLogs\Client.log"') -WindowStyle Hidden -PassThru
$visitors=@()
$logs=@("Host","Client")
for($i=2;$i -le $Peers;$i++){
    $logs+="Guest$i"
    $visitors+=Start-Process -FilePath $Bin -WorkingDirectory $root -ArgumentList ($gameParams+' -ODName=Driver'+$i+' -ODJoin='+$pairPin+' -ODDuration='+$guestTime+' -abslog="'+$root+'\BuildLogs\Guest'+$i+'.log"') -WindowStyle Hidden -PassThru
}
$one.WaitForExit()
$two.WaitForExit()
foreach($guest in $visitors){$guest.WaitForExit()}
if($Room){
    $base=if($gameParams.Contains('.uproject')){$root}else{(Get-Item -LiteralPath $Bin).Directory.Parent.Parent.FullName}
    $tempCode=Join-Path $base "Saved\Playtest-$runId.txt"
    if(Test-Path -LiteralPath $tempCode){Remove-Item -LiteralPath $tempCode}
}
foreach($log in $logs) {
    Write-Output $log
    Get-Content -LiteralPath "$root\BuildLogs\$log.log"|Select-String 'OD_LAN|OD_TEST_DONE|Fatal error|Unhandled Exception|Assertion failed'
}
if($one.ExitCode -ne 0 -or $two.ExitCode -ne 0){exit 1}
foreach($guest in $visitors){if($guest.ExitCode -ne 0){exit 1}}
if($Room){
    foreach($log in $logs){
        if(!(Select-String -Quiet -LiteralPath "$root\BuildLogs\$log.log" -Pattern 'OD_ROOM ready host=')){Write-Error "Missing relay handshake on $log";exit 19}
    }
    if($HostFirst -and !(Select-String -Quiet -LiteralPath "$root\BuildLogs\Client.log" -Pattern "OD_LAST_RESULTS event=")){throw "Post-disconnect finish missing"}
    if($Reconnect -and !(Select-String -Quiet -LiteralPath "$root\BuildLogs\Client.log" -Pattern "OD_ROOM resumed")){throw "No rejoin"}
    Write-Output "OD_ROOM connected games=$($logs.Count)"
}
if($LongRun) {
    $legs=22
    foreach($log in $logs) {
        $result=Select-String -LiteralPath "$root\BuildLogs\$log.log" -Pattern 'OD_LAN sync .*race=324'|Select-Object -First 1
        $side=if($log -eq 'Host'){0}elseif($Peers -eq 1){1}elseif($result.Line -match 'slot=(\d+)'){[int]$Matches[1] % 2}else{throw 'Missing grid assignment'}
        $direction=if($side){'-1.0'}else{'1.0'}
        if(!(Select-String -Quiet -LiteralPath "$root\BuildLogs\$log.log" -Pattern "OD_CROSS grid=$side legs=$legs field=\d+ next=[2-9]\d* heading=$direction")){throw "$log did not leave its assigned grid"}
    }
}
if($Pace) {
    foreach($log in $logs) {
        $progress=@(Select-String -LiteralPath "$root\BuildLogs\$log.log" -Pattern 'OD_PACE .*'|ForEach-Object {$_.Matches[0].Value})
        $progress
        if($progress.Length -ne $logs.Length){exit 25}
        foreach($row in $progress){
            if($row -notmatch 'roll=1 car=(?:laurel|coronet) .*gate=([0-9]+) penalty=0.0' -or [int]$Matches[1] -lt 4){exit 26}
        }
    }
}
if($Pit) {
    Get-Content -LiteralPath "$root\BuildLogs\Host.log","$root\BuildLogs\Client.log"|Select-String 'OD_PIT|OD_STOP'
    if(!(Select-String -Quiet -LiteralPath "$root\BuildLogs\Host.log" -Pattern "OD_PIT enter seat=1 .*set=1 .*next=2")){exit 22}
    if(!(Select-String -Quiet -LiteralPath "$root\BuildLogs\Client.log" -Pattern "OD_STOP guest slot=1 phase=3 set=2 ")){exit 23}
    foreach($log in $logs) {
        if(!(Select-String -Quiet -LiteralPath "$root\BuildLogs\$log.log" -Pattern 'OD_LAN end slot=1 .*done=1 ')){exit 24}
    }
}
if($Breakaway) {
    $reference=$null
    foreach($log in $logs){
        $results=@(Select-String -LiteralPath "$root\BuildLogs\$log.log" -Pattern 'OD_GAP_SYNC .*'|ForEach-Object {$_.Matches[0].Value.Trim()} | Sort-Object)
        $results
        if($results.Count -ne $logs.Count -or $results[0] -notmatch 'slot=0 side=0 won=1 .*hold=2.00' -or $results[1] -notmatch 'slot=1 side=1 won=0'){exit 20}
        if($reference -and (Compare-Object $reference $results)){exit 21}
        $reference=$results
    }
}
if($Drift) {
    $hostPts=@(Select-String -LiteralPath "$root\BuildLogs\Host.log" -Pattern 'OD_DRIFT_SYNC slot=1 .*'|ForEach-Object {$_.Matches[0].Value})
    $guestPts=@(Select-String -LiteralPath "$root\BuildLogs\Client.log" -Pattern 'OD_DRIFT_SYNC slot=1 .*'|ForEach-Object {$_.Matches[0].Value})
    $hostPts; $guestPts
    if($hostPts.Count -ne 1 -or $guestPts.Count -ne 1 -or $guestPts[0] -ne $hostPts[0]){exit 18}
}
if($Championship) {
    $reference=$null
    foreach($log in $logs) {
        $rounds=@(Select-String -LiteralPath "$root\BuildLogs\$log.log" -Pattern 'OD_CUP_STANDINGS round=.*' | ForEach-Object {$_.Matches[0].Value.Trim()})
        $rounds | Write-Output
        if($rounds.Count -ne 3 -or $rounds[2] -notmatch 'final=1'){Write-Error "Missing round on $log";exit 16}
        if($reference -and (Compare-Object $reference $rounds)){Write-Error "Cup mismatch on $log";exit 17}
        $reference=$rounds
    }
}
if($Stock -or $Tuned) {
    $reference=$null
    foreach($log in $logs) {
        $cards=@(Select-String -LiteralPath "$root\BuildLogs\$log.log" -Pattern 'OD_BUILD seat=\d+ race=[01] .*' | ForEach-Object {$_.Matches[0].Value} | Sort-Object)
        $cards | Write-Output
        if($cards.Count -ne 2*($Peers+1)){Write-Error "Missing setup on $log";exit 13}
        if($reference -and (Compare-Object $reference $cards)){Write-Error "Garage mismatch on $log";exit 14}
        foreach($card in $cards){
            $factory=$Stock -and $card -match 'race=1'
            if($card -notmatch 'number=(87|46) '){throw "Race number lost on $log"}
            $hasStock=$card -match 'motor=0 ride=0 aero=0 bumper=[13] suit=(?:10|3) kw=(\S+) base=\1$'
            if($factory -ne $hasStock -or $card -notmatch 'paint=[36] livery=[14]'){Write-Error "Incorrect rule on $card";exit 15}
        }
        $reference=$cards
    }
}
if($Lobby -and $Peers -gt 1){
    $size=[Math]::Min($Bots+$Peers+1,16)
    $reference=$null
    foreach($log in $logs){
        $entries=Select-String -LiteralPath "$root\BuildLogs\$log.log" -Pattern 'OD_LAN end slot=(-?\d+) race=8 next=\d+ done=(\d).*vehicle=(\w+) time=(\S+)'
        $times=@($entries | ForEach-Object {$s=$_.Matches[0].Groups; "$($s[1].Value) $($s[2].Value) $($s[3].Value) $($s[4].Value)"} |Sort-Object)
        if($times.Length -ne $size){Write-Error "$log roster has $($times.Length) drivers, wanted $size";exit 9}
        if($reference -and (Compare-Object $reference $times)){Write-Error "Result mismatch on $log";exit 10}
        $reference=$times
    }
    Write-Output "OD_COMPARE drivers=$size games=$($logs.Length) all results match"
}
if($Haul) {
    foreach($log in $logs) {
        if(!(Select-String -Quiet -LiteralPath "$root\BuildLogs\$log.log" -Pattern 'OD_CARGO .*type=1 driver=0')){exit 11}
        if(!(Select-String -Quiet -LiteralPath "$root\BuildLogs\$log.log" -Pattern 'OD_LAN end slot=1 race=216 .*done=1')){exit 12}
    }
}
if($Freestyle){Get-Content -LiteralPath "$root\BuildLogs\Host.log","$root\BuildLogs\Client.log" | Select-String 'OD_STYLE_END|OD_STYLE_SYNC'}
if($Arena){Get-Content -LiteralPath "$root\BuildLogs\Host.log","$root\BuildLogs\Client.log" | Select-String 'OD_GOAL|OD_ARENA'}
if($Armed){
    foreach($name in 'Host','Client'){
        $logFile="$root\BuildLogs\$name.log"
        Get-Content -LiteralPath $logFile | Select-String 'OD_COMBAT_PAIR|OD_COMBAT_FX|OD_WEAPON'
        if(!$Drop -and !$Reconnect){
            foreach($check in 'race=0 seat=\d+ slot=13','race=1 seat=\d+ slot=13','race=1 seat=\d+ slot=17','race=1 seat=\d+ slot=22'){
                if(!(Select-String -Quiet -LiteralPath $logFile -Pattern "OD_WEAPON role=$name $check\b")){
                    Write-Error "Missing weapon replication on $name for $check"
                    exit 25
                }
            }
            if($name -eq 'Client' -and !(Select-String -Quiet -LiteralPath $logFile -Pattern 'OD_COMBAT_FX .*count=[1-9]')){
                Write-Error 'Client received no combat effects'
                exit 26
            }
        }
    }
}
if($Find){
    Get-Content -LiteralPath "$root\BuildLogs\Client.log" | Select-String 'OD_LOCAL|OD_ROSTER'
    if(!(Select-String -Quiet -LiteralPath "$root\BuildLogs\Client.log" -Pattern 'OD_LOCAL found=127.0.0.1 room=Vesper')){exit 5}
    if($Peers -eq 1 -and !(Select-String -Quiet -LiteralPath "$root\BuildLogs\Client.log" -Pattern 'OD_ROSTER local=1 host=Vesper guest=Solstice')){exit 6}
}
if($Relay) {
    Get-Content -LiteralPath "$root\BuildLogs\Host.log","$root\BuildLogs\Client.log" | Select-String 'OD_RELAY|OD_LOBBY'
    if(!(Select-String -Quiet -LiteralPath "$root\BuildLogs\Client.log" -Pattern 'OD_RELAY received team=0 leg=1 self=1')){exit 4}
}
if($Workshop) {
    if(!(Select-String -Quiet -LiteralPath "$root\BuildLogs\Client.log" -Pattern 'OD_LOBBY joined event=-2 seat=1 name=Overnight Express')){exit 7}
    foreach($name in 'Host','Client'){
        if(!(Select-String -Quiet -LiteralPath "$root\BuildLogs\$name.log" -Pattern 'OD_LAN end slot=1 .*done=1 .*vehicle=volt time=')){exit 8}
    }
}
if($Lobby) {
    Get-Content -LiteralPath "$root\BuildLogs\Host.log" | Select-String 'OD_LOBBY'
    if(!(Select-String -Quiet -LiteralPath "$root\BuildLogs\Host.log" -Pattern 'OD_LOBBY start slot=1 car=volt ready=1')){exit 3}
}
if(!(Select-String -Quiet -LiteralPath "$root\BuildLogs\Client.log" -Pattern "OD_LAN sync .*race=$expected\b")){exit 2}
