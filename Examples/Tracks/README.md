# Overdrive track files

Copy a JSON file into `Saved/Tracks/Imports` in the project. In **Race browser**, press **I** or controller **Y** to reload. Select **Workshop** with A/D and press Enter for race setup. Use E or controller X to edit a copy of a catalog or imported route. Shift+E copies the challenger in a Showdown. Arena geometry stays fixed. Special rules like relays and pursuits become regular races in the copy. The creator saves up to 24 editable JSON files in `Saved/Tracks`. Saved tracks also appear under Workshop. You can send a file directly to a friend or host a track in Private LAN.

Start with [Harbour Mile](CoastTrial.json) for a checkpoint course or [Sunrise Highline](Highline.json) for modular pieces. [Harbor Lanterns](LanternRun.json) shows a circuit with banked curves and interactive objects. Files can hold one object or an array of objects. Use unique titles and vehicle IDs from [Fleet.json](../../Content/Data/Fleet.json).

## Units and axes
By default, distances use metres, angles use degrees, X points east, Y points south and Z points up. The optional `metresPerUnit` is 0.01 for centimetres. Set `yUp` to swap Y and Z, then `flipY` to reverse the resulting Y axis. Angles use the game's pitch, yaw, roll convention, with yaw and roll mirrored by flipY. Set `radians` for input angles in radians. An `origin` triple places the track and uses the same units as positions.

## Road and flight checkpoints
Use `title`, `vehicle` (or `startVehicle`), optional `description`, `closed`, `laps` and `gates` (or `checkpoints`). Each checkpoint is either an array `[x,y,z,radius,"transformId",[horizontalSpeed,verticalSpeed]]` or an object containing `position`, optional `radius`, `rotation` as [pitch,yaw,roll], `vehicle` or `transform` and `launch`. Radius defaults to 13 metres. Omit trailing fields you do not use. An empty change keeps the vehicle and "?" triggers roulette. A launch aims at the next checkpoint using distance units per second. Use the first point for the grid and the last for the finish. Closed courses reconnect to the start.

A helicopter time trial uses `mode` 1 and `touchdown` set to true on the landing checkpoints. Place those at deck height, with a gate above each pad. Use one helicopter throughout the trial.

[Coast Glide](CoastGlide.json) uses an aircraft, a wingsuit, and a launch. Optional `bankTarget` on a fixed-wing gate specifies the requested roll in degrees from -180 to 180. Leave it out for a regular gate. The `airshow` tag restricts the starting vehicle to fixed-wing aircraft. The `rebound` tag turns the driver around at a sharp reversal. The `lift` tag starts the Cedar drawbridge sequence.

## Modular tracks
Use `origin`, `yaw` and `parts` (or `components`). Each object has a `type` or `component`. Dimensions are `length`, `width`, `angle`, `bank`. Optional `offset` is local forward, right, up. Entry `yaw` and `pitch` rotate a socket. A `vehicle` or `transform` selects a new vehicle at that piece.

Supported types include Straight, Curve, Spline, Boost, Loop, Jump, Roll, Wall, Pipe, Tube, Climb, Dive, Float, Slow, Beam, Helix, Tunnel, Spinner, Sweeper, Barrier, Slalom, Windmill, Drop and Gantry, Bezier and Plunge. Road, platform, turn, boostpad, ramp, corkscrew, halfpipe and wallride are accepted aliases.

Give a piece a `surface` of Stunt, Asphalt, Dirt, Gravel, Sand, Snow, Ice or Grass. Set `rails` to Auto, Both sides, Open, High walls, Left only or Right only. The optional `neon` uses the object palette below. `gravity` ranges from 0.1 to 2.0 and `adhesion` from 0 to 1. A value of 1 gives the standard setting. Omitting gravity uses the component preset, including the reduced gravity on Float.

For **Plunge**, set `length` between 650 and 3,000 and `angle` from 22 to 80. Allow enough altitude for the descent. Optional `bank` tilts the descent from side to side.

Optional `mode` values include 0 for racing, 1 for a time trial, 2 for drifting, 3 for a drag race, 5 for roulette, 6 for survival, 7 for lap elimination, 8 for speed, 9 for combat, 10 for teams, 12 for trucks versus karts, 21 for Freestyle, 22 for Drift battle and 23 for Breakaway.

**Bezier** uses three `handles` in the previous socket's local frame. Start with [forward,0,0] for the first tangent, then give the approach and exit positions. The exit direction is the vector from the approach to the exit. The game measures the length. A circuit closes when the last socket meets the first with matching direction and bank. Set `laps` between 1 and 30.

Add up to 32 `objects` per piece, 256 per course. Choose `type` from Arch, Beacon, Flags, Arrow, Hoop, Crate, Divider, Pendulum, Rotor, Crosswind, Boost, Brake, Refill, Repair or Bounce. Set `at` from 0 to 1 along the road. Optional fields include `side` (positive right), `up`, `scale`, `yaw`, `pitch`, `roll`, animation `rate` and starting angle `phase`. Choose `color` from Aqua, Lime, Ember, Gold, Cherry, Purple, Ice or White.

An import file may use up to 750 KB. A layout may have 2–2048 checkpoints or 1–200 modular pieces. Shared LAN layouts must fit in 88 KB. Oversized or malformed courses, duplicate titles and unknown vehicles are skipped. Test close turns and landings before sharing.
