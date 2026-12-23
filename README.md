# Overdrive

A Windows racing sandbox built with Unreal Engine 5.7.4. Explore the Bay Area and central London, build stunt courses, switch vehicles mid-race or race friends in a private room.

## Play with friends

Everyone needs the same Windows build and an internet connection. Extract the entire build folder and launch `Overdrive.exe`.

1. Open **Multiplayer**. One driver selects **Host**.
2. Use **Copy room code** to share the eight-character code privately.
3. Friends select **Join with code**, type or paste the code, then press Enter. A controller keypad is available.
4. Choose **Drive together** or have the host select a race. Join before the race starts. Guests mark themselves ready in the lobby.

Try **Extreme stunts → Sideways Skyline** for a 14-minute wallride course or **Blackout Circuit** for a longer race with vehicle changes. Weapons and vehicle damage are enabled in every race.

The game connects to the room service over secure WebSockets. Rooms accept up to 16 drivers, depending on the race. The first connection after the service sleeps can take about a minute. Closing the room expires its code. Solo play works offline.

[Controls and game modes](CONTROLS.md) · [Map credits](Content/Data/MapCredits.txt) · [Known issues](KNOWN_ISSUES.md)

## Build from source

This repository contains source and game data. On Windows, install Unreal Engine 5.7 and the Visual Studio C++ game development toolchain. Set `UE57_ROOT` if the engine is outside `C:\Program Files\UE_5.7`. Run in PowerShell from the project directory.

```powershell
.\Tools\Build.ps1
.\Tools\Build.ps1 -Mode Game
.\Tools\Package.ps1 -Name RoomCode -Fresh
```

Double-click **Play Overdrive.cmd** or open `Builds\RoomCode\Windows\Overdrive.exe`. The generated builds and personal saves stay out of Git.

## Test the room service

Run `Tools\TestRooms.ps1 -Reconnect -Peers 2 -Bots 5 -Seconds 30` to exercise a local relay with the game clients. The local test uses loopback and ephemeral codes. The normal menu connects to the deployed relay. To operate your own, see the [room service guide](Tools/PrivateRelay/README.md) and set the client endpoint in [PrivateLink.cpp](Source/Overdrive/PrivateLink.cpp) before building.

Contains Ordnance Survey data © Crown copyright and database right 2026.
